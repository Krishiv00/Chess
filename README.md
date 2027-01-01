# ♟ Chess++ (~3200 Elo Blitz)

A high-performance chess engine written from scratch in **C++**, featuring a bitboard-based move generator, advanced search techniques, and multiple interfaces:

* an interactive **SFML GUI**
* a **UCI (Universal Chess Interface)** engine

The project demonstrates systems programming, algorithm design, and performance-oriented architecture, with all core engine logic implemented without external libraries.

---

# Download

Get the latest version for Windows, Linux, macOS or Android from the [releases page](https://github.com/Krishiv00/Chess/releases/latest).

---

# Overview

This project implements a complete chess engine with both graphical and command-line interfaces. All core systems - move generation, search, evaluation, and hashing - are written from first principles.

The engine follows the full rules of chess and incorporates modern search optimizations used in competitive engines.

The repository is structured to emphasize **clarity, performance, and modular design**, serving both as a functional engine and a demonstration of engine architecture.

---

# Architecture

The project is organized into three primary components:

* **Engine**
  Core chess logic including move generation, search, evaluation, and hashing.

* **GUI**
  An SFML-based graphical interface for interactive play.

* **UCI Interface**
  A command-line interface implementing the Universal Chess Interface protocol, enabling integration with external chess GUIs such as Arena or Cute Chess.

Both GUI and UCI layers are built on top of the same engine, ensuring consistent behavior across all interfaces.

---

# Board Representation

The engine uses a **hybrid representation** combining:

* **Bitboards** for efficient piece set operations
* **Mailbox array** for fast piece lookup on individual squares

This design balances performance in move generation with simplicity in move execution and evaluation.

---

# Search

The engine uses a **negamax alpha-beta search** with iterative deepening, and supports **multithreaded search (Lazy SMP)**.

Enhancements include:

* aspiration windows
* null-move pruning
* probcut
* reverse futility pruning, razoring and futility pruning
* late move reductions (LMR) with history-based reduction adjustments
* late move pruning, history pruning and SEE pruning
* internal iterative reduction
* singular extensions (with multicut) and safe-check extensions
* quiescence search with SEE and delta pruning
* move ordering using transposition table entries, SEE, killer moves, history and continuation history
* correction history to adjust the static evaluation
* lock-free transposition table, shared across search threads
* repetition detection
* pondering (background thinking)

These techniques significantly reduce the search space and improve playing strength.

---

# Evaluation

Positions are scored using a **tapered evaluation model** that smoothly interpolates between midgame and endgame.

Key factors include:

* material balance with piece-square tables
* king safety (pawn shield, open files, king danger from attacking pieces, safe checks)
* pawn structure (passed, doubled, isolated, backward, supported, and connected passed pawns)
* passed pawn evaluation (king proximity, rule of the square)
* piece mobility (knights, bishops, rooks, queens), restricted to safe squares
* threat detection (attacked and undefended pieces, forks) and outposts
* space and pawn storms
* endgame-specific evaluation (king centralization, forcing opponent king to corners)
* endgame scaling for drawish material imbalances (e.g. opposite-colored bishops)
* rook placement (open and semi-open files)
* bishop pair bonus
* tempo bonus

Evaluation is symmetric and always calculated relative to the side to move.

---

# Move Generation

The engine implements **fully legal move generation** with proper handling of:

* pinned pieces
* discovered checks
* en passant captures
* castling legality
* check detection integrated during move generation

All special moves are correctly flagged for search and evaluation purposes.

---

# Graphical Interface

The GUI is built using **SFML 3** and plays against the engine, between two people on one screen, or between two people online. It is built separately from the UCI implementation (`make gui`) and only uses `src/Chess` and `src/GUI`.

`src/GUI` is split in three, so neither frontend carries the other's code:

* `Shared` - game flow, clocks, saving, review, online play, the board and the widgets
* `Desktop` - the window, side panel, dialogs, mouse and keyboard
* `Android` - the phone screens, bottom sheets, touch and the bridge to the system

## Playing

* **game modes:** play against the engine (as White or Black), local play on one screen, or online play with a friend (see [Online play](#online-play)).
* **custom starting positions:** type or paste a FEN when starting a game
* **time controls:** unlimited, 1, 3, 5 or 10 minutes (no increment)
* **continue later:** an unfinished game is saved and can be picked up from the home screen, turned to face you. Resting the pointer on **Continue** previews it
* **back home** at any time with `Esc` (on Android, tap the name at the top). Engine and local games pause, online games carry on
* **PGN import and review:** paste a game, or press **Analyse** after one, to step through it with an evaluation graph
* drag-and-drop and click-based piece movement
* legal move highlighting with capture indicators
* smooth piece animations
* arrow drawing and square markers
* move list in standard algebraic notation, with check and mate marks, and the name of the opening
* **Best Move** plays the engine's best move for the side to move (turning into **Skip** while it thinks), **Hint** only draws it as an arrow
* **takebacks:** the Undo button or `Ctrl+Z`. Online, the opponent has to accept
* **browsing earlier moves** with the arrow keys, `Home` and `End`
* **Share** shows the FEN and PGN of the current game
* **Offer Draw** and **Resign**. The engine only accepts a draw when the position is about equal. In local and online play the offer appears as an Accept / Decline banner, and online games can offer a rematch afterwards
* game over detection (checkmate, stalemate, fifty-move rule, repetition, insufficient material, agreement, resignation) with a result card and particle effects
* evaluation bar with live updating
* inspection mode for trying out moves, leaving it restores the game
* board flipping
* FEN copy and paste
* sound effects for moves, captures, checks, promotions, castling, illegal moves, low time, notifications, game start and game end

## Android

The same game in one column: the board stays in the middle, game actions are under **Options**, settings behind the menu button, and text is typed into the phone's own text box. Right-click arrows and markers, autoplay, and the first and last move buttons are desktop only.

## Menu

Everything that isn't needed during a game lives in the menu (scrollable, tabbed):

* **Engine:** three editable profiles (Quick Draw, Light Work, Hard Knight), each with its own search limit (time or depth), think time, search depth, opening book and hash size. Pondering and its limit, catch-all mode, thread count and evaluation depth are shared by all profiles. Steppers repeat while held, and the think time step grows with the value. In timed games the engine manages its own clock instead of using the think time
* **Online:** your player name
* **Display:** board theme, piece set, evaluation bar, move list, opening name, coordinate labels and smooth animations
* **Sound:** sound effects and volume

Settings are saved to `Settings.cfg` and restored on the next launch. **Restore defaults**, at the bottom of the menu sidebar, resets the current tab (on the Engine tab, all profiles included).

## Themes and pieces

The engine features a **runtime-switchable theme system** that replicates the look and feel of popular chess platforms like `Lichess` and `Chesscom`.

Themes control both visual appearance (colors, rendering styles) and behavioral differences (hover feedback, drag indicators), allowing faithful recreation of different platform experiences. The interface follows the theme as well: neutral greys stay fixed, while buttons, toggles and highlights take the accent of the theme's dark squares. A new theme is a class that inherits from `Theme`, sets its own name in its constructor and is added to the list in `Themes.hpp`.

Piece sets are discovered at startup: drop a `.png` with the six pieces of both colors (one row per color) into `Resources/Textures/Pieces/` and it shows up in the menu, named after the file.

**Custom piece sets**

A Python utility (`scripts/generate-piece-set.py`) is provided to generate compatible sprite sheets from individual piece images.

- Supports **PNG** and **SVG** (SVG requires `resvg-py`).
- Expects 12 files named `wP`, `wB`, ..., `bK`, all using the same format.
- Automatically handles sizing, centering and sprite sheet generation.

**Usage:**

```bash
pip install pillow resvg-py
python scripts/generate-piece-set.py set1 set2
```

The script generates `set1.png` and `set2.png` alongside the input folder. Place it in `Resources/Textures/Pieces/` and it will be automatically detected at startup.

---

# Online play

Pick **Online** in New Game. The host gets a short game code, the guest types it, and that's it.

* the game first looks for the host on the **local network**, so nothing else is needed to play at home (it works even with no internet)
* otherwise it falls back to a small **relay** (`scripts/relay.py`, plain Python, no packages) that passes moves between the two players
* the host chooses the color (or random), the time control, a custom starting FEN, whether the evaluation bar is shown and whether both players may use the engine (**Hint** and **Best Move**)
* a dropped connection is given time to come back depending on the time control, after that the player who stayed wins

Nothing from the other player is trusted blindly: every move is checked against the local legal moves, and a starting position is validated before the engine sees it.

---

# UCI Interface

The project includes a standalone **UCI-compatible executable**.

Features:

* the standard UCI commands for playing games and engine matches (`go mate`, `searchmoves` and MultiPV are not supported, and `info` lines report only the first move of the PV)
* compatibility with external GUIs (Arena, Cute Chess, etc.)
* efficient command parsing and move handling
* configurable hash table size
* opening book support
* pondering support
* time control management with move overhead compensation
* shared search and evaluation logic with the GUI

This enables engine testing, benchmarking, and engine-vs-engine play.

### Supported Commands

The engine supports these commands and options:

* `uci` - initialize UCI mode
* `isready` - synchronization check
* `ucinewgame` - reset internal state
* `position` - set up board state (FEN / move list)
* `go` - start search (supports time controls, depth, movetime, nodes, perft, infinite, ponder). `go nodes <x>` cannot be combined with other parameters
* `ponderhit` - the pondered move was played
* `stop` - halt search
* `quit` - terminate engine
* `setoption` - configure engine parameters (Hash, Threads, Ponder, Ponder Factor, OwnBook, Move Overhead, Minimum Thinking Time, Clear Hash, CatchAll)
* `d` - print the current board (non-standard)
* `flip` - switch the side to move (non-standard)

---

# Playing Strength

Rating is measured with a gauntlet at 60+0.6 against reference engines, including Stockfish at limited strength, using `cutechess-cli`, rated with `Ordo`. The gauntlet setup is not part of this repository.

---

# Technical Highlights

* **Magic bitboards** for constant-time sliding piece attack generation
* **Incremental Zobrist hashing** for fast position hashing during search
* **Check detection integration** - moves are flagged with check status during generation
* **Separate pawn hash table** for cached pawn structure evaluation
* **Static exchange evaluation (SEE)** for accurate capture analysis
* **Layered pruning techniques** to reduce explored nodes
* **Lazy SMP multithreading** with a lock-free shared transposition table
* **Opening book** with 5,500+ positions from major opening lines
* **Opening names** for 3,800+ positions, shown in the GUI
* **Runtime-switchable theme system** with behavioral polymorphism for theme-specific UX
* **Modular architecture** separating engine logic from interface layers

---

# Requirements

* **C++23** (GCC 13 or later is known to work)
* **SFML 3.0 or later** (for GUI only)
* for Android: the SDK, NDK, CMake and Gradle 8.13. GitHub builds the APK, so none of this is needed for desktop work

---

# Building

The project includes separate executables for GUI and UCI interfaces.

**GUI**: Requires SFML 3 linked with the Chess engine source files.

**UCI**: Requires only standard C++ (no external dependencies).

The repo ships a `Makefile` that builds everything with one command, on Windows (MinGW), Linux and macOS.

* `make` / `make dev` - builds both executables as quick dev builds (dynamic SFML) in the project root
* `make release` - builds both executables as optimized release builds in `dist/`, with assets copied alongside (statically linked on Windows)
* `make gui` / `make uci` - build a single executable (dev)
* `make release-gui` / `make release-uci` - build a single executable (release)
* `make preview` - runs the Android screens in a desktop window, with the mouse as a finger
* `make test` - builds and runs the test suite
* `make clean` - removes `build/` and `dist/`

On Windows, set `SFML_INCLUDE` and `SFML_LIB` near the top of the Makefile to point at your local SFML install. On Linux, a system-wide SFML is found automatically.

On Windows the GUI icon needs `Resources/icon.ico`, or `ffmpeg` in PATH to make it from `Resources/icon.png`.

## Android

`android/` holds the Gradle and CMake build, which compiles `src/Chess`, `src/GUI/Shared` and `src/GUI/Android`. Name, version, icon, colors and SDK versions are all set in `android/app.properties`.

---

# Testing

`make test` runs the suite in `tests/tests.cpp`. It covers:

* Perft validation across many standard test positions
* Check detection accuracy
* Pin handling
* En passant edge cases
* Castling legality
* Draw detection (50-move rule, threefold repetition, insufficient material)
* Engine behaviour (mates, stopping, book moves)

Run it after any change.

## Sanity checks

Two scripts in `benchmark/` catch regressions quickly. They are not how the rating above is measured.

* `strength.py` plays two builds against each other and reports an Elo difference with a confidence interval (needs `python-chess` and `rich`)
* `eval.py` compares the evaluation of two builds against Stockfish on random positions (needs `python-chess`, `numpy` and `rich`)

---

## AI-Usage Note

I only used AI to make the code platform independent, I don't have a unix system, so I implemented the windows part and asked claude to implement the unix counterpart with the same functionality.
