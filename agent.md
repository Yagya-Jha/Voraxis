# AGENT.md — Voraxis Chess Engine Handoff

This file gives any coding agent full, verified context to pick up **Voraxis** exactly where development stopped.

## 1. Current Project State

- **Repository root:** `c:\Users\Suraj\Desktop\PiXeLaTED\Yagya Study\CHESS\Voraxis`
- **Active branch:** `main`
- **Latest commit:** `9b9d83f chore: ignore lichess-bot directory in git`
- **Untracked files:** `project.md` (NNUE v2 blueprint added by user — do not edit unless asked), `agent.md` (this file)
- **Previous task (ON HOLD):** Lichess bot setup in `lichess-bot/` (gitignored). Engine config check passed; user paused it before adding their token.
- **Next task (ACTIVE):** Develop and integrate **NNUE v2** according to `project.md`.

### Recent Git History
- `9b9d83f` — `chore: ignore lichess-bot directory in git`
- `3588ef6` — `feat(platform): add POSIX Linux threading and non-blocking I/O support`
- `7553ad8` — `docs: add note on handmade origins and AI-assisted engineering evolution`
- `e63c256` — `docs: remove tournament performance and Elo references from README`
- `6d86ebe` — `docs: add comprehensive README documenting all engine features and benchmarks`
- `6ebca9c` — `test: add 1-game verification PGN vs Stash v21`
- `1a879bc` — `refactor: clean codebase of all comments across all source files`
- `900874c` — `tune(search): optimize time allocation to increase search depth by +1 ply (+63.6 Elo vs Stash v21)`
- `7ef56b3` — `feat(search): implement Section 14 Continuation History, TT Aging, and Smart Time Management`
- `ada8cbf` — `feat(eval): implement Section 13 Fast Bitboard Evaluation (+269.4 Elo vs S12)`
- `a8f2e8d` — `feat(search): implement Section 12 Modern Search Pruning (+107.5 Elo vs S11)`

---

## 2. User Preferences & Constraints

- **No comments in `src/`:** All comments were explicitly stripped from `src/*` in commit `1a879bc`. Keep source files clean/comment-free unless requested otherwise.
- **No emojis in `README.md`**, and **no tournament performance / Elo numbers in `README.md`** (explicitly removed in `e63c256`).
- **Keep PeSTO fallback toggleable:** When integrating NNUE, add `UseNNUE` and `EvalFile` UCI options so PeSTO remains available for A/B testing.
- **Keep `build/` backups intact:** Do not delete older binaries (`voraxis_s11.exe` .. `voraxis_s14.exe`, etc.).
- **Do not run unrequested simulations/matches** without user approval.
- **Shell environment:** Windows PowerShell 5.1 (use `;` instead of `&&`, no POSIX flags like `rm -rf`).

---

## 3. Repository Layout

```text
Voraxis/
├── src/
│   ├── main.cpp              # Init tables, Zobrist, Evaluate, Book, ThreadPool, Syzygy, UCI loop
│   ├── board.h / board.cpp   # Bitboards, mailbox, Zobrist, move apply/undo, FEN, draw detection
│   ├── movegen.h / .cpp      # Magic bitboard legal move gen, check/pin handling, Perft suite
│   ├── magic.h / .cpp        # Magic bitboard initialization + magic_numbers.inc
│   ├── search.h / .cpp       # PVS, iterative deepening, TT (lockless XOR + gen aging + staticEval),
│   │                         # MovePicker, LMR, LMP, RFP, NMP, IIR, SEE pruning, singular extensions,
│   │                         # history + 1-ply continuation history, smart soft/hard time management
│   ├── threadpool.h / .cpp   # Lazy SMP pool (Win32 Events on Windows, std::thread/cv on POSIX)
│   ├── evaluate.h / .cpp     # PeSTO tapered eval + pawn structure + mobility + king safety (White-relative)
│   ├── see.h / .cpp          # Static Exchange Evaluation
│   ├── uci.h / .cpp          # UCI protocol loop, options, time allocation
│   ├── book.h / .cpp         # Polyglot .bin opening book + polyglot_keys.h
│   ├── syzygy_bridge.h/.cpp  # Fathom 3-4-5 piece Syzygy bridge (WDL + root DTZ)
│   └── syzygy/               # Embedded Fathom C sources + Windows COFF tbprobe.o
├── books/
│   ├── komodo.bin            # Polyglot opening book
│   └── syzygy/               # Local 3-4-5 piece Syzygy tablebases (gitignored)
├── build/                    # Compiled binaries (gitignored)
│   ├── voraxis.exe           # Latest Windows build (Section 14 + +1 ply tuning)
│   ├── voraxis-linux-x86_64  # Latest stripped 64-bit Linux ELF build
│   └── voraxis_{baseline,no_see,with_see,s11,s12,s13,s14}.exe
├── lichess-bot/              # Lichess bot setup (gitignored, ON HOLD pending user token)
├── tests/                    # Python match runners, benchmarks, and PGN logs
├── tools/                    # Utility scripts (gen_magics.cpp, download_syzygy.py)
├── project.md                # NNUE v2 blueprint (source of truth for next phase)
├── voraxis_features.txt      # Detailed feature checklist & roadmap
└── README.md                 # Public docs (no emojis, no Elo/tournament numbers)
```

---

## 4. Build & Verification Commands

### Windows Build (MinGW GCC 6.3.0, 32-bit `mingw32`)
```powershell
g++ -O3 -std=c++17 -Isrc/syzygy src/main.cpp src/board.cpp src/movegen.cpp src/magic.cpp src/search.cpp src/threadpool.cpp src/evaluate.cpp src/uci.cpp src/see.cpp src/book.cpp src/syzygy_bridge.cpp src/syzygy/tbprobe.o -o build/voraxis.exe
```

### Linux Cross-Compile Build (Zig 0.17.1 installed via winget)
```powershell
$zig = (Get-ChildItem -Recurse "C:\Users\Suraj\AppData\Local\Microsoft\WinGet\Packages" -Filter "zig.exe").FullName
& $zig cc -target x86_64-linux-gnu -O3 -Isrc/syzygy -c src/syzygy/tbprobe.c -o build/tbprobe_linux.o
& $zig c++ -target x86_64-linux-gnu -O3 -s -std=c++17 -Isrc/syzygy src/main.cpp src/board.cpp src/movegen.cpp src/magic.cpp src/search.cpp src/threadpool.cpp src/evaluate.cpp src/uci.cpp src/see.cpp src/book.cpp src/syzygy_bridge.cpp build/tbprobe_linux.o -lpthread -o build/voraxis-linux-x86_64
Remove-Item build/tbprobe_linux.o -Force
```

### Verify Build
```powershell
.\build\voraxis.exe test
```
Expected: All 22 Perft positions pass (`12,578,109` total nodes).

### Quick UCI Smoke Test
```powershell
"uci`nsetoption name OwnBook value false`nposition startpos`ngo movetime 1000`nquit" | .\build\voraxis.exe
```

---

## 5. Key Verified Engine Internals (for NNUE Work)

- **Eval entry point:** `int Voraxis::Evaluate::evaluate(const Board& board)` (`src/evaluate.h:11`).
- **Eval init:** `Voraxis::Evaluate::init()` is called once in `src/main.cpp:15` *before* `UCI::loop()`.
- **Eval perspective:** Returns **White-relative** centipawns (`src/evaluate.cpp:497`).
  - Note: Every call site in `src/search.cpp` (lines 460, 520, 578, 852) multiplies by `(board.getSideToMove() == WHITE ? 1 : -1)` to convert to STM-relative.
- **Board representation (`src/board.h`):**
  - `board.pieceBB[12]`: `W_PAWN..W_KING = 0..5`, `B_PAWN..B_KING = 6..11`
  - `board.occBB[3]`: `WHITE = 0`, `BLACK = 1`, `BOTH = 2`
  - `board.pieceOnSq[64]`: mailbox array (`NO_PIECE = 12`)
  - `board.sideToMove`: `WHITE = 0`, `BLACK = 1`
  - Squares: `A1 = 0 .. H8 = 63` (`SQ_NONE = -1`)
- **UCI options (`src/uci.h`, `src/uci.cpp`):**
  - Existing: `Hash` (default 64, 1–2048), `Clear Hash`, `Threads` (default 1, 1–128), `Move Overhead` (default 10, 0–5000), `OwnBook` (default true), `BookPath` (default `books/komodo.bin`), `SyzygyPath` (default `books/syzygy`).
  - Note: `setoption` lowercases the option name and immediately calls `Book::init()` / `Syzygy::init()`. Follow the same pattern for `EvalFile` and `UseNNUE` (and clear TT when toggling `UseNNUE` or loading a new eval file so stale `staticEval` values aren't reused).
- **TT `staticEval` sentinel:** `src/search.cpp:575` treats `entry->staticEval != 0` as "cached". Exact `0 cp` evaluations simply trigger a re-evaluation.
- **Thread safety:** Lazy SMP workers call `Evaluate::evaluate()` concurrently. NNUE weights must be read-only after load, and accumulators must be stack-local or per-thread (`SearchWorker`).

---

## 6. External Assets & Paths

- **Dataset (`Ravager_5ksn_data`):** `C:\Users\Suraj\Desktop\PiXeLaTED\Yagya Study\CHESS\chess_bot\NNUE\Ravager_5ksn_data` (verified: **45 `.vf` files**).
- **External test engines (outside repo root):**
  - `C:\Users\Suraj\Desktop\PiXeLaTED\Yagya Study\CHESS\stash-14.0-windows-x86_64.exe`
  - `C:\Users\Suraj\Desktop\PiXeLaTED\Yagya Study\CHESS\stash-21.0-windows-x86_64.exe`
- **Cutechess CLI:** `C:\Users\Suraj\AppData\Local\Programs\Cute Chess\cutechess-cli.exe`
- **Python match runners:** `tests/run_s14_suite.py`, `tests/run_stash21_match_d12.py`, `tests/run_s13_tournaments.py`, `tests/run_stockfish_levels.py`, `tests/run_eval_benchmark.py`.

---

## 7. Next Steps (from `project.md`)

1. **Phase 1 — Train NNUE v2** on Kaggle GPU (`(768 -> 256) x 2 -> 1`, `SCReLU`, STM-relative, `EVAL_SCALE = 400.0`, WDL-blended loss `lambda = 0.5`). Export `voraxis_nnue.bin` with the 24-byte header specified in `project.md`.
2. **Phase 2 — Native C++ integration:**
   - Add `src/nnue.h` and `src/nnue.cpp` (comment-free, thread-safe, read-only weights, stack-local accumulators).
   - Load weights in `Evaluate::init()` with fallback to PeSTO if missing.
   - Add `UseNNUE` (bool) and `EvalFile` (string) UCI options in `src/uci.h` / `src/uci.cpp`. Reload on `EvalFile` change; call `Search::clearTT()` on `UseNNUE`/`EvalFile` change.
   - Verify exact numerical match between C++ NNUE and trainer outputs on test FENs.
   - Update both Windows and Linux build commands to include `src/nnue.cpp`.
3. **Phase 3 — Validation:** Benchmark NPS and run A/B matches (`UseNNUE = true` vs `false`) using `tests/`.
4. **Phase 4 — Performance (optional):** `int16`/`int32` quantization (`QA = 255`, `QB = 64`), incremental accumulator updates via per-thread `EvalState` stack in `SearchWorker`, scale to `H = 512`.
