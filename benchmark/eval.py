# requires python-chess, numpy and rich

import os
import queue
import random
import shlex
import threading
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from dataclasses import dataclass
from typing import Optional, Literal

import chess
import chess.engine
import numpy as np
from rich.align import Align
from rich.console import Console, Group
from rich.live import Live
from rich.panel import Panel
from rich.table import Table
from rich.text import Text


STOCKFISH_PATH = "stockfish"
STOCKFISH_NAME = "Stockfish"

ENGINE_A_PATH = "new"
ENGINE_A_NAME = "Engine A"

ENGINE_B_PATH = "old"
ENGINE_B_NAME = "Engine B"

NUM_POSITIONS = 6000
CONCURRENCY = None

DEPTH = 5
REF_DEPTH = 10

ENGINE_OPTIONS = {
    "Hash": "64",
    "Threads": "1",
    "OwnBook": "false",
}

# --- Board generation ---
BALANCED_FRACTION = 0.0
SKIP_FORCED_MOVES = True

# --- game phases ---
STRATIFY_PHASES = True
PHASE_WEIGHTS = {chess.KNIGHT: 1, chess.BISHOP: 1, chess.ROOK: 2, chess.QUEEN: 4}
OPENING_MIN = 20
ENDGAME_MAX = 10

# --- score handling ---
CP_CLAMP = 1500
MATE_CP = 10000
WP_SCALE = 400.0
EQUAL_BAND_CP = 50

# --- statistics ---
CONFIDENCE = 0.95
BOOTSTRAP_ITERS = 4000
LIVE_BOOTSTRAP_ITERS = 400
LIVE_STATS_INTERVAL = 1.0
BOOT_SEED = 1234

SHOW_WORKERS = False

STOP = threading.Event()

PHASES = ("opening", "middlegame", "endgame")
GROUPS = ("overall",) + PHASES
LABELS = {"overall": "Overall", "opening": "Opening", "middlegame": "Middlegame", "endgame": "Endgame"}
STYLES = {"overall": "bold white", "opening": "cyan", "middlegame": "yellow", "endgame": "magenta"}


PIECE_INITIAL = {chess.KNIGHT: 2, chess.BISHOP: 2, chess.ROOK: 2, chess.QUEEN: 1}

PIECE_WEIGHTS = {
    chess.KNIGHT: [3, 4, 4, 1],
    chess.BISHOP: [3, 4, 4, 1],
    chess.ROOK: [3, 4, 4, 1],
    chess.QUEEN: [4, 6, 1, 0.3],
}


def _phase_name(value: int) -> str:
    if value >= OPENING_MIN:
        return "opening"
    return "endgame" if value <= ENDGAME_MAX else "middlegame"


def board_phase(board: chess.Board) -> str:
    return _phase_name(sum(PHASE_WEIGHTS.get(p.piece_type, 0) for p in board.piece_map().values()))


def _material_ok(m: dict) -> bool:
    if any(v < 0 for v in m.values()) or m[chess.PAWN] > 8:
        return False
    others = sum(m[p] for p in PIECE_INITIAL)
    promoted = sum(max(0, m[p] - PIECE_INITIAL[p]) for p in PIECE_INITIAL)
    return others <= 15 - m[chess.PAWN] and promoted <= 8 - m[chess.PAWN]


def _random_material(rng: random.Random) -> dict:
    while True:
        m = {chess.PAWN: rng.randint(0, 8)}
        for piece, weights in PIECE_WEIGHTS.items():
            m[piece] = rng.choices(range(len(weights)), weights)[0]
        if _material_ok(m):
            return m


def _perturb_material(m: dict, rng: random.Random) -> dict:
    out = dict(m)
    for _ in range(rng.choice([0, 1, 1, 2])):
        cand = dict(out)
        cand[rng.choice(list(cand))] += rng.choice((-1, 1))
        if _material_ok(cand):
            out = cand
    return out


def random_board(rng: random.Random, phase: Optional[str] = None) -> chess.Board:
    while True:
        white = _random_material(rng)
        black = _perturb_material(white, rng) if rng.random() < BALANCED_FRACTION else _random_material(rng)

        if phase is not None:
            value = sum(PHASE_WEIGHTS[p] * (white[p] + black[p]) for p in PHASE_WEIGHTS)
            if _phase_name(value) != phase:
                continue

        board = chess.Board.empty()
        wk = rng.randrange(64)
        bk = rng.choice([s for s in range(64) if chess.square_distance(wk, s) > 1])
        board.set_piece_at(wk, chess.Piece(chess.KING, chess.WHITE))
        board.set_piece_at(bk, chess.Piece(chess.KING, chess.BLACK))

        free = [s for s in range(64) if s not in (wk, bk)]
        rng.shuffle(free)

        pawn_sq = [s for s in free if 1 <= chess.square_rank(s) <= 6]
        n_w, n_b = white[chess.PAWN], black[chess.PAWN]
        pawn_sq = pawn_sq[: n_w + n_b]
        for s in pawn_sq[:n_w]:
            board.set_piece_at(s, chess.Piece(chess.PAWN, chess.WHITE))
        for s in pawn_sq[n_w:]:
            board.set_piece_at(s, chess.Piece(chess.PAWN, chess.BLACK))

        taken = set(pawn_sq)
        rest = [s for s in free if s not in taken]
        for color, mat in ((chess.WHITE, white), (chess.BLACK, black)):
            for piece in PIECE_INITIAL:
                for _ in range(mat[piece]):
                    board.set_piece_at(rest.pop(), chess.Piece(piece, color))

        board.turn = rng.choice([chess.WHITE, chess.BLACK])

        if not board.is_valid() or board.is_game_over():
            continue
        if SKIP_FORCED_MOVES and board.legal_moves.count() == 1:
            continue
        return board


def generate_positions(rng: random.Random, n: int) -> list:
    targets = [PHASES[i % len(PHASES)] if STRATIFY_PHASES else None for i in range(n)]
    out = []
    for target in targets:
        board = random_board(rng, target)
        out.append((board, target or board_phase(board)))
    rng.shuffle(out)
    return out


@dataclass
class EngineMetrics:
    mae_wp: float
    mae_cp: float
    spearman: float
    agree: float


@dataclass
class PairedResult:
    diff: float
    margin: float
    ci_lo: float
    ci_hi: float
    p_a_closer: float


@dataclass
class GroupResult:
    n: int
    a: Optional[EngineMetrics] = None
    b: Optional[EngineMetrics] = None
    diff: Optional[PairedResult] = None


@dataclass
class PositionEval:
    index: int
    fen: str
    phase: str
    ref: int
    a: int
    b: int


def cp_to_wp(cp: np.ndarray) -> np.ndarray:
    return 1.0 / (1.0 + np.power(10.0, -np.asarray(cp, dtype=float) / WP_SCALE))


def _category(cp: np.ndarray) -> np.ndarray:
    return np.where(cp > EQUAL_BAND_CP, 1, np.where(cp < -EQUAL_BAND_CP, -1, 0))


def _safe_corr(x: np.ndarray, y: np.ndarray) -> float:
    if len(x) < 2 or np.std(x) == 0 or np.std(y) == 0:
        return 0.0
    return float(np.corrcoef(x, y)[0, 1])


def _rank(x: np.ndarray) -> np.ndarray:
    _, inv, counts = np.unique(x, return_inverse=True, return_counts=True)
    avg = np.cumsum(counts) - (counts - 1) / 2.0
    return avg[inv]


def _paired_bootstrap(ea: np.ndarray, eb: np.ndarray, confidence: float, iters: int) -> PairedResult:
    d = ea - eb
    n = len(d)
    point = float(d.mean())
    if n < 2:
        return PairedResult(point, 0.0, point, point, 1.0 if point < 0 else (0.0 if point > 0 else 0.5))

    rng = np.random.default_rng(BOOT_SEED)
    chunk = max(1, 2_000_000 // n)
    means = np.empty(iters)
    done = 0
    while done < iters:
        m = min(chunk, iters - done)
        means[done:done + m] = d[rng.integers(0, n, size=(m, n))].mean(axis=1)
        done += m

    alpha = 1.0 - confidence
    lo, hi = np.quantile(means, [alpha / 2, 1 - alpha / 2])
    p_a = float(np.mean(means < 0) + 0.5 * np.mean(means == 0))
    return PairedResult(point, float(max(hi - point, point - lo)), float(lo), float(hi), p_a)


def compute_group(evs: list, confidence: float, iters: int) -> GroupResult:
    n = len(evs)
    if n == 0:
        return GroupResult(0)

    ref, a, b = (np.array([getattr(e, k) for e in evs], dtype=float) for k in ("ref", "a", "b"))
    ref_wp = cp_to_wp(ref)
    err = {k: np.abs(cp_to_wp(x) - ref_wp) for k, x in (("a", a), ("b", b))}

    def metrics(x: np.ndarray, e: np.ndarray) -> EngineMetrics:
        return EngineMetrics(
            mae_wp=float(e.mean()),
            mae_cp=float(np.mean(np.abs(x - ref))),
            spearman=_safe_corr(_rank(ref), _rank(x)),
            agree=float(np.mean(_category(ref) == _category(x))),
        )

    return GroupResult(
        n,
        metrics(a, err["a"]),
        metrics(b, err["b"]),
        _paired_bootstrap(err["a"], err["b"], confidence, iters),
    )


def compute_report(evals: list, confidence: float, iters: int) -> dict:
    groups = {"overall": evals}
    for ph in PHASES:
        groups[ph] = [e for e in evals if e.phase == ph]
    return {name: compute_group(evs, confidence, iters) for name, evs in groups.items()}


class AccuracyStats:
    def __init__(self) -> None:
        self.lock = threading.Lock()
        self.evals: dict = {}
        self.skip_reasons: dict = {}
        self.processed = 0
        self._cache: Optional[dict] = None
        self._cache_n = -1
        self._cache_time = 0.0

    def record(self, ev: PositionEval) -> None:
        with self.lock:
            self.evals[ev.index] = ev
            self.processed += 1

    def skip(self, reason: str) -> None:
        with self.lock:
            self.skip_reasons[reason] = self.skip_reasons.get(reason, 0) + 1
            self.processed += 1

    def skip_summary(self) -> dict:
        with self.lock:
            return dict(self.skip_reasons)

    def snapshot(self, final: bool = False) -> dict:
        with self.lock:
            n = len(self.evals)
            now = time.time()
            if not final and self._cache is not None and (
                n == self._cache_n or now - self._cache_time < LIVE_STATS_INTERVAL
            ):
                return self._cache
            evs = list(self.evals.values())

        report = compute_report(evs, CONFIDENCE, BOOTSTRAP_ITERS if final else LIVE_BOOTSTRAP_ITERS)

        if not final:
            with self.lock:
                self._cache, self._cache_n, self._cache_time = report, n, time.time()
        return report


def start_engine(path: str) -> chess.engine.SimpleEngine:
    cmd = shlex.split(path, posix=(os.name != "nt")) if " " in path else path
    engine = chess.engine.SimpleEngine.popen_uci(cmd)

    for name, value in ENGINE_OPTIONS.items():
        if name in engine.options:
            engine.configure({name: value})

    return engine


def eval_cp(
    engine: chess.engine.SimpleEngine, board: chess.Board, limit: chess.engine.Limit, game_id: int
) -> Optional[int]:
    info = engine.analyse(board, limit, game=game_id)
    score = info.get("score")
    if score is None:
        return None
    cp = score.white().score(mate_score=MATE_CP)
    return max(-CP_CLAMP, min(CP_CLAMP, cp))


@dataclass
class LiveState:
    worker_id: int
    index: int
    phase: str
    stage: Literal["ref", "a", "b", "done"] = "ref"
    ref_cp: Optional[int] = None
    a_cp: Optional[int] = None
    b_cp: Optional[int] = None
    status: Literal["starting", "evaluating", "finished"] = "starting"


def verdict(r: GroupResult, name_a: str, name_b: str):
    d = r.diff
    if r.n < 2 or d.ci_lo < 0 < d.ci_hi:
        return None, max(d.p_a_closer, 1 - d.p_a_closer)
    a_wins = d.diff < 0
    return (name_a if a_wins else name_b), (d.p_a_closer if a_wins else 1 - d.p_a_closer)


def accuracy_table(report: dict, name_a: str, name_b: str) -> Table:
    table = Table(expand=True, box=None)
    table.add_column("Phase", style="bold")
    table.add_column("Positions", justify="right", style="dim")
    table.add_column(name_a, justify="right")
    table.add_column(name_b, justify="right")
    table.add_column("A − B", justify="right")
    table.add_column(f"Closer to {STOCKFISH_NAME}")

    for g in GROUPS:
        r = report[g]
        label = Text(LABELS[g], style=STYLES[g])
        if r.n == 0:
            table.add_row(label, "0", "-", "-", "-", Text("-", style="dim"))
            continue

        a_better, b_better = r.a.mae_wp < r.b.mae_wp, r.b.mae_wp < r.a.mae_wp
        leader, conf = verdict(r, name_a, name_b)
        if leader is None:
            diff_style, closer = "dim", Text("inconclusive", style="dim")
        else:
            color = "green" if leader == name_a else "red"
            diff_style, closer = color, Text(f"{leader}  ({conf * 100:.1f}%)", style=f"bold {color}")

        table.add_row(
            label, str(r.n),
            Text(f"{r.a.mae_wp * 100:.2f} pp", style="bold green" if a_better else ""),
            Text(f"{r.b.mae_wp * 100:.2f} pp", style="bold green" if b_better else ""),
            Text(f"{r.diff.diff * 100:+.2f} ±{r.diff.margin * 100:.2f}", style=diff_style),
            closer,
        )
    return table


def verdict_line(r: GroupResult, name_a: str, name_b: str) -> Text:
    if r.n == 0:
        return Text("waiting for first result...", style="dim")
    leader, conf = verdict(r, name_a, name_b)
    if leader is None:
        return Text(
            f"Overall: too close to call yet ({CONFIDENCE * 100:.0f}% CI includes 0) - needs more positions",
            style="bold yellow",
        )
    color = "green" if leader == name_a else "red"
    t = Text("Overall: ", style="bold")
    t.append(f"{leader} is closer to {STOCKFISH_NAME}", style=f"bold {color}")
    t.append(f" - confidence {conf * 100:.1f}%", style=color)
    return t


def accuracy_panel(report: dict, name_a: str, name_b: str) -> Panel:
    overall = report["overall"]
    leader, _ = verdict(overall, name_a, name_b) if overall.n else (None, 0)
    border = "yellow" if leader is None else ("green" if leader == name_a else "red")

    note = Text(
        f"phases by material (start = 24): opening ≥ {OPENING_MIN}, endgame ≤ {ENDGAME_MAX} · "
        f"± = {CONFIDENCE * 100:.0f}% margin · % = confidence in the named engine",
        style="dim",
    )
    return Panel(
        Group(accuracy_table(report, name_a, name_b), Text(""), verdict_line(overall, name_a, name_b), note),
        title=f"Mean win-probability error vs {STOCKFISH_NAME} (lower = closer)", border_style=border,
    )


def _pair_cell(va: float, vb: float, fmt: str, lower_better: bool) -> Text:
    a_better = (va < vb) if lower_better else (va > vb)
    b_better = (vb < va) if lower_better else (vb > va)
    t = Text()
    t.append(f"{va:{fmt}}", style="bold green" if a_better else "")
    t.append(" / ", style="dim")
    t.append(f"{vb:{fmt}}", style="bold green" if b_better else "")
    return t


def details_table(report: dict, name_a: str, name_b: str) -> Table:
    table = Table(title=f"Other metrics - {name_a} / {name_b} (better in green)", title_justify="left", box=None)
    table.add_column("Phase", style="bold")
    table.add_column("Centipawn error", justify="right")
    table.add_column("Spearman ρ", justify="right")
    table.add_column("Verdict agreement %", justify="right")
    for g in GROUPS:
        r = report[g]
        label = Text(LABELS[g], style=STYLES[g])
        if r.n == 0:
            table.add_row(label, "-", "-", "-")
            continue
        table.add_row(
            label,
            _pair_cell(r.a.mae_cp, r.b.mae_cp, ".1f", True),
            _pair_cell(r.a.spearman, r.b.spearman, ".3f", False),
            _pair_cell(r.a.agree * 100, r.b.agree * 100, ".1f", False),
        )
    return table


def describe_skips(reasons: dict, name_a: str, name_b: str) -> str:
    names = {"ref": STOCKFISH_NAME, "a": name_a, "b": name_b}
    parts = [f"no score from {names[k[7:]]}: {v}" for k, v in sorted(reasons.items()) if k.startswith("noinfo_")]
    if reasons.get("error"):
        parts.append(f"engine errors: {reasons['error']}")
    return ", ".join(parts)


def progress_panel(processed: int, total: int, reasons: dict, elapsed: float) -> Panel:
    pct = processed / total if total else 0
    width = 30
    filled = int(width * pct)
    rate = processed / elapsed if elapsed > 0 else 0
    eta = (total - processed) / rate if rate > 0 else 0

    txt = Text()
    txt.append("█" * filled, style="cyan")
    txt.append("░" * (width - filled), style="dim")
    txt.append(f"  {processed}/{total} ({pct * 100:.0f}%)  {rate:.1f} pos/s  eta {eta:.0f}s", style="dim")
    if reasons:
        txt.append(
            f"   skipped {sum(reasons.values())} ({describe_skips(reasons, ENGINE_A_NAME, ENGINE_B_NAME)})",
            style="yellow",
        )
    return Panel(txt, border_style="blue")


def workers_panel(states: dict, name_a: str, name_b: str) -> Panel:
    def cp(v: Optional[int]) -> str:
        return "…" if v is None else f"{v:+d}"

    stage_names = {"ref": STOCKFISH_NAME, "a": name_a, "b": name_b, "done": "-"}

    table = Table(expand=True, box=None)
    table.add_column("Worker", style="dim")
    table.add_column("Pos#")
    table.add_column("Phase")
    table.add_column("Searching")
    table.add_column(STOCKFISH_NAME, justify="right")
    table.add_column(name_a, justify="right")
    table.add_column(name_b, justify="right")

    for wid in sorted(states):
        st = states[wid]
        searching = stage_names[st.stage] if st.status == "evaluating" else st.status
        table.add_row(
            f"#{wid}", str(st.index), Text(st.phase, style=STYLES[st.phase]),
            Text(searching, style="green" if st.status == "evaluating" else "dim"),
            cp(st.ref_cp), cp(st.a_cp), cp(st.b_cp),
        )
    return Panel(table, title="Workers (cp from White's view)", border_style="magenta")


class Dashboard:
    def __init__(self, stats: AccuracyStats, total: int) -> None:
        self.stats = stats
        self.total = total
        self.states: dict = {}
        self.lock = threading.Lock()
        self.start = time.time()
        self.live: Optional[Live] = None
        self.console = Console()

    def on_update(self, state: LiveState) -> None:
        with self.lock:
            self.states[state.worker_id] = state

    def render(self) -> Group:
        with self.lock:
            states = dict(self.states)

        report = self.stats.snapshot()
        elapsed = time.time() - self.start

        header = Panel(
            Align.center(Text(
                f"{ENGINE_A_NAME} vs {ENGINE_B_NAME} → closer to {STOCKFISH_NAME}?  "
                f"depth {DEPTH} (ref {REF_DEPTH}) · {self.total} positions",
                style="bold white",
            )),
            border_style="white",
        )
        parts = [
            header,
            accuracy_panel(report, ENGINE_A_NAME, ENGINE_B_NAME),
            progress_panel(self.stats.processed, self.total, self.stats.skip_summary(), elapsed),
        ]
        if SHOW_WORKERS and states:
            parts.append(workers_panel(states, ENGINE_A_NAME, ENGINE_B_NAME))
        return Group(*parts)

    def __enter__(self):
        self.live = Live(self.render(), console=self.console, refresh_per_second=6)
        self.live.__enter__()
        return self

    def __exit__(self, *exc) -> None:
        self.refresh()
        return self.live.__exit__(*exc)

    def refresh(self) -> None:
        if self.live:
            self.live.update(self.render())


def run_worker(worker_id: int, work_q: "queue.Queue", stats: AccuracyStats, dashboard: Dashboard):
    paths = {"ref": STOCKFISH_PATH, "a": ENGINE_A_PATH, "b": ENGINE_B_PATH}
    limits = {
        "ref": chess.engine.Limit(depth=REF_DEPTH),
        "a": chess.engine.Limit(depth=DEPTH),
        "b": chess.engine.Limit(depth=DEPTH),
    }
    engines: dict = {}

    def close(engine) -> None:
        try:
            engine.quit()
        except Exception:
            try:
                engine.close()
            except Exception:
                pass

    try:
        for key, path in paths.items():
            engines[key] = start_engine(path)

        while not STOP.is_set():
            try:
                idx, board, phase = work_q.get_nowait()
            except queue.Empty:
                break

            state = LiveState(worker_id, idx, phase, status="evaluating")
            dashboard.on_update(state)

            values: dict = {}
            skip_reason = None
            for key in ("ref", "a", "b"):
                state.stage = key
                try:
                    cp = eval_cp(engines[key], board, limits[key], idx)
                except (chess.engine.EngineError, TimeoutError, OSError):
                    close(engines[key])
                    engines[key] = start_engine(paths[key])
                    skip_reason = "error"
                    break
                if cp is None:
                    skip_reason = f"noinfo_{key}"
                    break
                values[key] = cp
                setattr(state, f"{key}_cp", cp)

            state.stage = "done"
            state.status = "finished"

            if len(values) == 3:
                stats.record(PositionEval(idx, board.fen(), phase, values["ref"], values["a"], values["b"]))
            else:
                stats.skip(skip_reason or "error")
    finally:
        for eng in engines.values():
            close(eng)


def print_final(console: Console, report: dict) -> None:
    console.print()
    overall = report["overall"]
    if overall.n == 0:
        console.print("[yellow]No positions evaluated.[/yellow]")
        return

    console.print(accuracy_panel(report, ENGINE_A_NAME, ENGINE_B_NAME))
    console.print(details_table(report, ENGINE_A_NAME, ENGINE_B_NAME))

    leader, _ = verdict(overall, ENGINE_A_NAME, ENGINE_B_NAME)
    cp_leader = ENGINE_A_NAME if overall.a.mae_cp < overall.b.mae_cp else ENGINE_B_NAME
    if leader is not None and cp_leader != leader:
        console.print(
            "[yellow]Note: raw centipawn error favours the other engine - usually a cp-scale difference, "
            "not worse judgement (win-probability decides the winner).[/yellow]"
        )


def main() -> None:
    STOP.clear()
    console = Console()

    concurrency = CONCURRENCY or max(1, (os.cpu_count() or 0) - 2)

    console.print(f"[dim]Generating {NUM_POSITIONS} random positions...[/dim]")
    rng = random.Random()
    positions = generate_positions(rng, NUM_POSITIONS)
    counts = {ph: sum(1 for _, p in positions if p == ph) for ph in PHASES}
    console.print("[dim]" + " · ".join(f"{counts[ph]} {ph}" for ph in PHASES) + "[/dim]\n")

    stats = AccuracyStats()
    dashboard = Dashboard(stats, NUM_POSITIONS)

    work_q: "queue.Queue" = queue.Queue()
    for i, (board, phase) in enumerate(positions):
        work_q.put((i, board, phase))

    workers = max(1, min(concurrency, NUM_POSITIONS))

    stop_refresh = threading.Event()

    def refresh_loop() -> None:
        while not stop_refresh.is_set():
            dashboard.refresh()
            time.sleep(1 / 6)

    with dashboard:
        rt = threading.Thread(target=refresh_loop, daemon=True)
        rt.start()
        try:
            with ThreadPoolExecutor(max_workers=workers) as pool:
                futures = [pool.submit(run_worker, wid, work_q, stats, dashboard) for wid in range(workers)]
                try:
                    for f in as_completed(futures):
                        f.result()
                except KeyboardInterrupt:
                    STOP.set()
                    dashboard.console.print("\n[yellow]Interrupted - finishing current positions...[/yellow]")
        finally:
            stop_refresh.set()
            rt.join(timeout=1)

    print_final(console, stats.snapshot(final=True))
    reasons = stats.skip_summary()
    if reasons:
        console.print(
            f"[yellow]Skipped {sum(reasons.values())} position(s) "
            f"({describe_skips(reasons, ENGINE_A_NAME, ENGINE_B_NAME)}) "
            "- dropped for all engines so the comparison stays paired.[/yellow]"
        )


if __name__ == "__main__":
    ENGINE_A_PATH = input("Engine A: ") or "new"
    ENGINE_B_PATH = input("Engine B: ") or "old"

    while True:
        usr_inpt = input().lower().strip()

        if not usr_inpt or usr_inpt == "start":
            break

        try:
            if usr_inpt.startswith("depth "):
                DEPTH = int(usr_inpt.removeprefix("depth "))
                print(f"set engine depth to {DEPTH}")
            elif usr_inpt.startswith("ref "):
                REF_DEPTH = int(usr_inpt.removeprefix("ref "))
                print(f"set Stockfish reference depth to {REF_DEPTH}")
            elif usr_inpt.startswith("positions "):
                NUM_POSITIONS = int(usr_inpt.removeprefix("positions "))
                print(f"set positions to {NUM_POSITIONS}")
            else:
                print("unknown command")
        except ValueError:
            print("expected a number")

    if REF_DEPTH <= DEPTH:
        print(f"warning: reference depth ({REF_DEPTH}) should be deeper than engine depth ({DEPTH})")

    main()
