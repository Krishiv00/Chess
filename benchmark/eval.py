# requires python-chess, numpy and rich

import math
import os
import queue
import random
import shlex
import threading
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from dataclasses import dataclass, field
from typing import Literal, Optional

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

NUM_POSITIONS = 1000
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

STOP = threading.Event()

PIECE_INITIAL = {chess.KNIGHT: 2, chess.BISHOP: 2, chess.ROOK: 2, chess.QUEEN: 1}

PIECE_WEIGHTS = {
    chess.KNIGHT: [3, 4, 4, 1],
    chess.BISHOP: [3, 4, 4, 1],
    chess.ROOK: [3, 4, 4, 1],
    chess.QUEEN: [4, 6, 1, 0.3],
}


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


def random_board(rng: random.Random) -> chess.Board:
    while True:
        white = _random_material(rng)
        black = _perturb_material(white, rng) if rng.random() < BALANCED_FRACTION else _random_material(rng)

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


@dataclass
class EngineMetrics:
    mae_wp: float
    rmse_wp: float
    mae_cp: float
    rmse_cp: float
    bias_cp: float
    pearson: float
    spearman: float
    agree: float
    closeness: float


@dataclass
class PairedResult:
    diff: float
    margin: float
    ci_lo: float
    ci_hi: float
    p_a_closer: float


@dataclass
class AccuracyEstimate:
    n: int
    a: Optional[EngineMetrics] = None
    b: Optional[EngineMetrics] = None
    paired: dict = field(default_factory=dict)
    baseline_mae_wp: float = 0.0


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


def _engine_metrics(ref_cp, x_cp, ref_wp, x_wp, baseline_mae_wp) -> EngineMetrics:
    err_wp, err_cp = x_wp - ref_wp, x_cp - ref_cp
    mae_wp = float(np.mean(np.abs(err_wp)))

    if baseline_mae_wp > 1e-9:
        closeness = max(0.0, 1.0 - mae_wp / baseline_mae_wp) * 100.0
    else:
        closeness = 100.0 if mae_wp < 1e-9 else 0.0

    return EngineMetrics(
        mae_wp=mae_wp,
        rmse_wp=float(np.sqrt(np.mean(err_wp ** 2))),
        mae_cp=float(np.mean(np.abs(err_cp))),
        rmse_cp=float(np.sqrt(np.mean(err_cp ** 2))),
        bias_cp=float(np.mean(err_cp)),
        pearson=_safe_corr(ref_cp, x_cp),
        spearman=_safe_corr(_rank(ref_cp), _rank(x_cp)),
        agree=float(np.mean(_category(ref_cp) == _category(x_cp))),
        closeness=closeness,
    )


PAIRED_KINDS = {
    "mae_wp": ("wp", "mean"),
    "rmse_wp": ("wp", "rms"),
    "mae_cp": ("cp", "mean"),
    "rmse_cp": ("cp", "rms"),
}


def _paired_bootstrap(errs: dict, n: int, confidence: float, iters: int) -> dict:
    def stat(e, e2, kind):
        return float(np.mean(e)) if kind == "mean" else float(math.sqrt(np.mean(e2)))

    points = {}
    for key, (space, kind) in PAIRED_KINDS.items():
        ea, eb = errs[space]
        points[key] = stat(ea, ea ** 2, kind) - stat(eb, eb ** 2, kind)

    if n < 2:
        return {k: PairedResult(v, 0.0, v, v, 1.0 if v < 0 else (0.0 if v > 0 else 0.5)) for k, v in points.items()}

    sq = {s: (ea ** 2, eb ** 2) for s, (ea, eb) in errs.items()}
    diffs = {k: np.empty(iters) for k in PAIRED_KINDS}
    rng = np.random.default_rng(BOOT_SEED)
    chunk = max(1, 2_000_000 // n)

    done = 0
    while done < iters:
        m = min(chunk, iters - done)
        idx = rng.integers(0, n, size=(m, n))
        for key, (space, kind) in PAIRED_KINDS.items():
            ea, eb = errs[space]
            sa, sb = sq[space]
            if kind == "mean":
                d = ea[idx].mean(axis=1) - eb[idx].mean(axis=1)
            else:
                d = np.sqrt(sa[idx].mean(axis=1)) - np.sqrt(sb[idx].mean(axis=1))
            diffs[key][done:done + m] = d
        done += m

    alpha = 1.0 - confidence
    out = {}
    for key, d in diffs.items():
        lo, hi = np.quantile(d, [alpha / 2, 1 - alpha / 2])
        point = points[key]
        p_a = float(np.mean(d < 0) + 0.5 * np.mean(d == 0))
        out[key] = PairedResult(point, float(max(hi - point, point - lo)), float(lo), float(hi), p_a)
    return out


def compute_accuracy(ref_cp, a_cp, b_cp, confidence: float, iters: int) -> AccuracyEstimate:
    ref_cp, a_cp, b_cp = (np.asarray(v, dtype=float) for v in (ref_cp, a_cp, b_cp))
    n = len(ref_cp)
    if n == 0:
        return AccuracyEstimate(0)

    ref_wp, a_wp, b_wp = cp_to_wp(ref_cp), cp_to_wp(a_cp), cp_to_wp(b_cp)
    baseline = float(np.mean(np.abs(0.5 - ref_wp)))

    errs = {
        "wp": (np.abs(a_wp - ref_wp), np.abs(b_wp - ref_wp)),
        "cp": (np.abs(a_cp - ref_cp), np.abs(b_cp - ref_cp)),
    }
    return AccuracyEstimate(
        n=n,
        a=_engine_metrics(ref_cp, a_cp, ref_wp, a_wp, baseline),
        b=_engine_metrics(ref_cp, b_cp, ref_wp, b_wp, baseline),
        paired=_paired_bootstrap(errs, n, confidence, iters),
        baseline_mae_wp=baseline,
    )


@dataclass
class PositionEval:
    index: int
    ref: int
    a: int
    b: int


class AccuracyStats:
    def __init__(self) -> None:
        self.lock = threading.Lock()
        self.evals: dict = {}
        self.skip_reasons: dict = {}
        self.processed = 0
        self._cache: Optional[AccuracyEstimate] = None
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

    def _arrays(self):
        evs = list(self.evals.values())
        return ([e.ref for e in evs], [e.a for e in evs], [e.b for e in evs])

    def snapshot(self, final: bool = False) -> AccuracyEstimate:
        with self.lock:
            n = len(self.evals)
            now = time.time()
            if not final and self._cache is not None and (
                n == self._cache_n or now - self._cache_time < LIVE_STATS_INTERVAL
            ):
                return self._cache
            ref, a, b = self._arrays()

        est = compute_accuracy(ref, a, b, CONFIDENCE, BOOTSTRAP_ITERS if final else LIVE_BOOTSTRAP_ITERS)

        if not final:
            with self.lock:
                self._cache, self._cache_n, self._cache_time = est, n, time.time()
        return est


def start_engine(path: str) -> chess.engine.SimpleEngine:
    cmd = shlex.split(path, posix=(os.name != "nt")) if " " in path else path
    engine = chess.engine.SimpleEngine.popen_uci(cmd)

    for name, value in ENGINE_OPTIONS.items():
        if name in engine.options:
            engine.configure({name: value})

    return engine


def eval_cp(engine: chess.engine.SimpleEngine, board: chess.Board, limit: chess.engine.Limit, game_id: int) -> Optional[int]:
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
    board: chess.Board
    stage: Literal["ref", "a", "b", "done"] = "ref"
    ref_cp: Optional[int] = None
    a_cp: Optional[int] = None
    b_cp: Optional[int] = None
    status: Literal["starting", "evaluating", "finished"] = "starting"
    updated_at: float = field(default_factory=time.time)


@dataclass
class MetricRow:
    label: str
    attr: str
    fmt: str = ".2f"
    scale: float = 1.0
    unit: str = ""
    paired: Optional[str] = None
    lower_better: bool = True
    use_abs: bool = False


METRIC_ROWS = [
    MetricRow("★ MAE  win-prob", "mae_wp", ".2f", 100, " pp", paired="mae_wp"),
    MetricRow("RMSE  win-prob", "rmse_wp", ".2f", 100, " pp", paired="rmse_wp"),
    MetricRow("MAE   centipawn", "mae_cp", ".1f", 1, " cp", paired="mae_cp"),
    MetricRow("RMSE  centipawn", "rmse_cp", ".1f", 1, " cp", paired="rmse_cp"),
    MetricRow("Bias (+ = favours White)", "bias_cp", "+.1f", 1, " cp", use_abs=True),
    MetricRow("Pearson r", "pearson", ".3f", lower_better=False),
    MetricRow("Spearman ρ", "spearman", ".3f", lower_better=False),
    MetricRow("Verdict agreement", "agree", ".1f", 100, " %", lower_better=False),
    MetricRow("Closeness to Stockfish", "closeness", ".1f", 1, " %", lower_better=False),
]


def metrics_table(est: AccuracyEstimate, name_a: str, name_b: str) -> Table:
    table = Table(expand=True, box=None)
    table.add_column("Metric", style="bold")
    table.add_column(name_a, justify="right")
    table.add_column(name_b, justify="right")
    table.add_column(f"{name_a} − {name_b}", justify="right")
    table.add_column("Closer to Stockfish")

    for row in METRIC_ROWS:
        va, vb = getattr(est.a, row.attr), getattr(est.b, row.attr)
        cell_a = f"{va * row.scale:{row.fmt}}{row.unit}"
        cell_b = f"{vb * row.scale:{row.fmt}}{row.unit}"

        if row.paired:
            pr = est.paired[row.paired]
            significant = not (pr.ci_lo < 0 < pr.ci_hi)
            diff_color = "dim" if not significant else ("green" if pr.diff < 0 else "red")
            diff = Text(f"{pr.diff * row.scale:+.{2 if row.scale == 100 else 1}f} ±{pr.margin * row.scale:.{2 if row.scale == 100 else 1}f}", style=diff_color)
            if not significant:
                closer = Text("inconclusive", style="dim")
            else:
                a_wins = pr.diff < 0
                conf = pr.p_a_closer if a_wins else 1 - pr.p_a_closer
                closer = Text(f"{name_a if a_wins else name_b}  ({conf * 100:.1f}%)", style="bold " + ("green" if a_wins else "red"))
        else:
            ka, kb = (abs(va), abs(vb)) if row.use_abs else (va, vb)
            if ka == kb:
                diff, closer = Text("-", style="dim"), Text("tie", style="dim")
            else:
                a_wins = (ka < kb) if row.lower_better else (ka > kb)
                d = (ka - kb) * row.scale
                diff = Text(f"{d:+{row.fmt.lstrip('+')}}", style="green" if a_wins else "red")
                closer = Text(name_a if a_wins else name_b, style="green" if a_wins else "red")

        table.add_row(row.label, cell_a, cell_b, diff, closer)
    return table


def metrics_panel(est: AccuracyEstimate, name_a: str, name_b: str) -> Panel:
    if est.n == 0:
        return Panel(Align.center(Text("waiting for first result...", style="dim")), title="Accuracy vs Stockfish", border_style="yellow")

    note = Text(
        f"★ headline metric (decides the winner) · ± = {CONFIDENCE * 100:.0f}% margin, paired bootstrap · "
        f"% = confidence that the named engine is closer · green = {name_a} closer, red = {name_b} closer",
        style="dim",
    )
    return Panel(Group(metrics_table(est, name_a, name_b), Text(""), note), title=f"Accuracy vs {STOCKFISH_NAME} ({est.n} positions)", border_style="cyan")


def verdict_panel(est: AccuracyEstimate, name_a: str, name_b: str) -> Panel:
    if est.n == 0:
        return Panel(Align.center(Text("waiting for first result...", style="dim")), title="Evaluation Accuracy", border_style="yellow")

    hp = est.paired["mae_wp"]
    color = "green" if hp.diff < 0 else ("red" if hp.diff > 0 else "yellow")
    leader = name_a if hp.diff <= 0 else name_b
    conf = hp.p_a_closer if hp.diff <= 0 else 1 - hp.p_a_closer
    inconclusive = hp.ci_lo < 0 < hp.ci_hi

    big = Text(f"{abs(hp.diff) * 100:.2f} pp", style=f"bold {color}", justify="center")
    big.append(f"  ± {hp.margin * 100:.2f}", style="dim")

    sub = Text(justify="center")
    sub.append(f"\nmean win-probability error vs {STOCKFISH_NAME} (lower = closer)\n", style="dim")
    sub.append(f"{name_a}: {est.a.mae_wp * 100:.2f} pp   vs   {name_b}: {est.b.mae_wp * 100:.2f} pp\n", style="white")
    sub.append(f"{CONFIDENCE * 100:.0f}% CI of ({name_a} − {name_b}): [{hp.ci_lo * 100:+.2f}, {hp.ci_hi * 100:+.2f}] pp\n", style="dim")
    if inconclusive:
        sub.append("not yet statistically distinguishable (CI includes 0) - evaluate more positions\n", style="bold yellow")
    else:
        sub.append(f"{leader} is closer to {STOCKFISH_NAME} - confidence ", style="white")
        sub.append(f"{conf * 100:.1f}%\n", style="bold " + ("green" if conf > 0.95 else "yellow"))

    score = Text(justify="center")
    score.append(f"\n{name_a}: ", style="bold")
    score.append(f"{est.a.closeness:.1f}% close", style="green" if est.a.closeness >= est.b.closeness else "red")
    score.append(f"   {name_b}: ", style="bold")
    score.append(f"{est.b.closeness:.1f}% close", style="green" if est.b.closeness >= est.a.closeness else "red")
    score.append(f"  ({est.n} positions)", style="dim")

    return Panel(
        Group(Align.center(big), Align.center(sub), Align.center(score)),
        title="[bold]Evaluation Accuracy[/bold]", border_style="yellow" if inconclusive else color, padding=(1, 2),
    )


def describe_skips(reasons: dict, name_a: str, name_b: str) -> str:
    names = {"ref": STOCKFISH_NAME, "a": name_a, "b": name_b}
    parts = [f"no score from {names[k[7:]]}: {v}" for k, v in sorted(reasons.items()) if k.startswith("noinfo_")]
    if reasons.get("error"):
        parts.append(f"engine errors: {reasons['error']}")
    return ", ".join(parts)


def progress_panel(processed: int, total: int, reasons: dict, elapsed: float) -> Panel:
    pct = processed / total if total else 0
    width = 40
    filled = int(width * pct)
    bar = Text()
    bar.append("█" * filled, style="cyan")
    bar.append("░" * (width - filled), style="dim")
    rate = processed / elapsed if elapsed > 0 else 0
    eta = (total - processed) / rate if rate > 0 else 0

    txt = Text()
    txt.append(f"{processed}/{total} positions  ")
    txt.append(bar)
    txt.append(f"  {pct * 100:.0f}%\n", style="bold")
    txt.append(f"rate: {rate:.1f} pos/s   elapsed: {elapsed:.0f}s   eta: {eta:.0f}s", style="dim")
    if reasons:
        txt.append(f"\nskipped {sum(reasons.values())} ({describe_skips(reasons, ENGINE_A_NAME, ENGINE_B_NAME)})", style="yellow")
    return Panel(txt, title="Progress", border_style="blue")


def workers_table(states: dict, name_a: str, name_b: str) -> Panel:
    def cp(v: Optional[int]) -> str:
        return "…" if v is None else f"{v:+d}"

    stage_names = {"ref": STOCKFISH_NAME, "a": name_a, "b": name_b, "done": "-"}

    table = Table(expand=True, box=None)
    table.add_column("Worker", style="dim", width=7)
    table.add_column("Pos#", width=6)
    table.add_column("Searching", width=14)
    table.add_column(STOCKFISH_NAME, width=11, justify="right")
    table.add_column(name_a, width=11, justify="right")
    table.add_column(name_b, width=11, justify="right")
    table.add_column("Side", width=5)
    table.add_column("FEN", ratio=1, no_wrap=True, overflow="ellipsis", style="dim")

    for wid in sorted(states.keys()):
        st = states[wid]
        searching = stage_names[st.stage] if st.status == "evaluating" else st.status
        table.add_row(
            f"#{wid}", str(st.index), Text(searching, style="green" if st.status == "evaluating" else "dim"),
            cp(st.ref_cp), cp(st.a_cp), cp(st.b_cp),
            "W" if st.board.turn == chess.WHITE else "B", st.board.fen(),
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
        state.updated_at = time.time()
        with self.lock:
            self.states[state.worker_id] = state

    def render(self) -> Group:
        with self.lock:
            states = dict(self.states)

        est = self.stats.snapshot()
        elapsed = time.time() - self.start

        header = Panel(
            Align.center(Group(
                Text(f"{ENGINE_A_NAME}  vs  {ENGINE_B_NAME}   →   closer to {STOCKFISH_NAME}?", style="bold white", justify="center"),
                Text(f"engines depth {DEPTH} · reference depth {REF_DEPTH} · {NUM_POSITIONS} random positions", style="dim", justify="center"),
            )),
            border_style="white",
        )

        parts = [
            header,
            verdict_panel(est, ENGINE_A_NAME, ENGINE_B_NAME),
            metrics_panel(est, ENGINE_A_NAME, ENGINE_B_NAME),
            progress_panel(self.stats.processed, self.total, self.stats.skip_summary(), elapsed),
        ]

        parts.append(workers_table(states, ENGINE_A_NAME, ENGINE_B_NAME))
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
                idx, board = work_q.get_nowait()
            except queue.Empty:
                break

            state = LiveState(worker_id, idx, board.copy(), status="evaluating")
            dashboard.on_update(state)

            values: dict = {}
            skip_reason = None
            for key in ("ref", "a", "b"):
                state.stage = key
                dashboard.on_update(state)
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
            dashboard.on_update(state)

            if len(values) == 3:
                stats.record(PositionEval(idx, values["ref"], values["a"], values["b"]))
            else:
                stats.skip(skip_reason or "error")
    finally:
        for eng in engines.values():
            close(eng)


def print_final(console: Console, est: AccuracyEstimate) -> None:
    console.print()
    if est.n == 0:
        console.print("[yellow]No positions evaluated.[/yellow]")
        return

    console.print(metrics_panel(est, ENGINE_A_NAME, ENGINE_B_NAME))

    hp = est.paired["mae_wp"]
    ci_lo, ci_hi = hp.ci_lo, hp.ci_hi
    console.print(
        f"[bold]Result:[/bold] mean win-prob error vs {STOCKFISH_NAME}: "
        f"{ENGINE_A_NAME} {est.a.mae_wp * 100:.2f} pp, {ENGINE_B_NAME} {est.b.mae_wp * 100:.2f} pp  "
        f"(A−B = {hp.diff * 100:+.2f} ± {hp.margin * 100:.2f} pp over {est.n} positions)"
    )
    if ci_lo < 0 < ci_hi:
        console.print(
            "[bold yellow]Not enough positions yet to say which is closer "
            f"({CONFIDENCE * 100:.0f}% CI [{ci_lo * 100:+.2f}, {ci_hi * 100:+.2f}] pp includes 0). Run more positions.[/bold yellow]"
        )
    else:
        winner = ENGINE_A_NAME if hp.diff < 0 else ENGINE_B_NAME
        conf = hp.p_a_closer if hp.diff < 0 else 1 - hp.p_a_closer
        console.print(f"[bold]{winner}[/bold] evaluates closer to {STOCKFISH_NAME} (confidence: {conf * 100:.1f}%)")

    cp = est.paired["mae_cp"]
    cp_sig = not (cp.ci_lo < 0 < cp.ci_hi)
    if cp_sig and (cp.diff < 0) != (hp.diff < 0):
        console.print(
            "[yellow]Note: raw-centipawn error favours the other engine. That usually means the engines use "
            "different cp scales, not that one judges positions worse - win-probability is the headline for that reason.[/yellow]"
        )


def main() -> None:
    STOP.clear()
    console = Console()

    concurrency = CONCURRENCY or max(1, (os.cpu_count() or 0) - 2)

    rng = random.Random()
    positions = [random_board(rng) for _ in range(NUM_POSITIONS)]

    stats = AccuracyStats()
    dashboard = Dashboard(stats, NUM_POSITIONS)

    work_q: "queue.Queue" = queue.Queue()
    for i, board in enumerate(positions):
        work_q.put((i, board))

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
            f"[yellow]Skipped {sum(reasons.values())} position(s) ({describe_skips(reasons, ENGINE_A_NAME, ENGINE_B_NAME)}). "
            "Skipped positions are dropped for all engines so the comparison stays paired.[/yellow]"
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
