#!/usr/bin/env python3
"""Parallel SPSA search & time-management tuner for Voraxis (stdlib only).

Drives a `-DSPSA_TUNE` build of Voraxis via UCI `setoption` commands using
paired color-reversed games from `tests/run_sprt.py`, then emits a zero-overhead
static C++ `src/search_params.h` header.
"""

import argparse
import concurrent.futures
import json
import math
import os
import random
import sys
import time
from pathlib import Path
from typing import Dict, List, Tuple

REPO_ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO_ROOT / "tests"))

from run_sprt import OPENING_FENS, MiniBoard, UCIProcess  # noqa: E402

# (name, default, min, max, c_step, r_step)
SEARCH_PARAMS: List[Tuple[str, float, float, float, float, float]] = [
    ("SP_RFP_MARGIN", 75.0, 45.0, 115.0, 10.0, 0.002),
    ("SP_RFP_IMP", 60.0, 20.0, 110.0, 12.0, 0.002),
    ("SP_RAZOR_BASE", 150.0, 60.0, 280.0, 22.0, 0.002),
    ("SP_RAZOR_SLOPE", 250.0, 150.0, 360.0, 25.0, 0.002),
    ("SP_NMP_BASE", 3.0, 2.0, 4.0, 0.5, 0.002),
    ("SP_NMP_DIV", 3.0, 2.0, 6.0, 0.5, 0.002),
    ("SP_NMP_EVAL_DIV", 200.0, 100.0, 340.0, 25.0, 0.002),
    ("SP_PROBCUT_MARGIN", 180.0, 110.0, 270.0, 18.0, 0.002),
    ("SP_PROBCUT_IMP", 40.0, 0.0, 90.0, 12.0, 0.002),
    ("SP_SE_MARGIN_X10", 20.0, 10.0, 35.0, 3.0, 0.002),
    ("SP_DOUBLE_EXT_MARGIN", 20.0, 5.0, 55.0, 6.0, 0.002),
    ("SP_FUT_BASE", 120.0, 50.0, 220.0, 18.0, 0.002),
    ("SP_FUT_SLOPE", 100.0, 50.0, 160.0, 15.0, 0.002),
    ("SP_LMP_BASE", 3.0, 1.0, 6.0, 0.8, 0.002),
    ("SP_HIST_PRUNE_SLOPE", 2000.0, 800.0, 4200.0, 300.0, 0.002),
    ("SP_SEE_QUIET_COEFF", 25.0, 10.0, 55.0, 5.0, 0.002),
    ("SP_SEE_CAP_SLOPE", 90.0, 40.0, 160.0, 15.0, 0.002),
    ("SP_LMR_BASE_X100", 75.0, 30.0, 130.0, 12.0, 0.002),
    ("SP_LMR_DIV_X100", 225.0, 160.0, 320.0, 20.0, 0.002),
    ("SP_LMR_HIST_DIV", 4096.0, 2048.0, 8192.0, 600.0, 0.002),
    ("SP_LMR_DEEPER_BASE", 40.0, 15.0, 80.0, 8.0, 0.002),
    ("SP_ASP_DELTA", 14.0, 8.0, 32.0, 3.0, 0.002),
    ("SP_HIST_BONUS_MUL", 300.0, 150.0, 500.0, 35.0, 0.002),
    ("SP_HIST_BONUS_CAP", 2000.0, 1000.0, 3200.0, 200.0, 0.002),
]

TM_PARAMS: List[Tuple[str, float, float, float, float, float]] = [
    ("SP_TM_NODE_BASE_X100", 150.0, 115.0, 195.0, 10.0, 0.003),
    ("SP_TM_STAB_BASE_X100", 115.0, 100.0, 140.0, 6.0, 0.003),
    ("SP_TM_STAB_STEP_X100", 10.0, 4.0, 18.0, 2.5, 0.003),
    ("SP_TM_FALL_SLOPE_X1000", 10.0, 3.0, 22.0, 3.0, 0.003),
    ("SP_TM_FAILLOW_X100", 125.0, 100.0, 165.0, 8.0, 0.003),
    ("SP_TM_SUDDEN_DEATH_DIV", 20.0, 14.0, 34.0, 2.5, 0.003),
]

ALL_PARAMS = SEARCH_PARAMS + TM_PARAMS


def set_options(proc: UCIProcess, opts: Dict[str, int]) -> None:
    for k, v in opts.items():
        proc._send(f"setoption name {k} value {v}")
    proc._send("isready")
    proc._wait_for("readyok")


def play_game_nodes(
    white_proc: UCIProcess,
    black_proc: UCIProcess,
    fen: str,
    nodes: int,
    max_plies: int,
    tc_base_ms: int = 0,
    tc_inc_ms: int = 0,
) -> float:
    board = MiniBoard(fen)
    moves: List[str] = []
    clocks = {"w": tc_base_ms, "b": tc_base_ms}
    win_adj = 0
    win_adj_side = None
    draw_adj = 0

    for _ in range(max_plies):
        stm = board.stm
        eng = white_proc if stm == "w" else black_proc
        if nodes > 0:
            go_cmd = f"go nodes {nodes}"
        else:
            go_cmd = f"go wtime {max(1, clocks['w'])} btime {max(1, clocks['b'])} winc {tc_inc_ms} binc {tc_inc_ms}"

        best, score, is_mate, elapsed_ms = eng.go(fen, moves, go_cmd)
        if nodes <= 0:
            clocks[stm] -= int(elapsed_ms)
            if clocks[stm] < -200:
                return 0.0 if stm == "w" else 1.0
            clocks[stm] = max(1, clocks[stm] + tc_inc_ms)

        if best == "0000":
            if board.in_check(stm == "w"):
                return 0.0 if stm == "w" else 1.0
            return 0.5
        if not board.push_uci(best):
            return 0.0 if stm == "w" else 1.0
        moves.append(best)
        if board.halfmove >= 100 or board.draw_reason() is not None:
            return 0.5

        if score is not None:
            if not is_mate and abs(score) >= 750:
                winner = stm if score > 0 else ("b" if stm == "w" else "w")
                if win_adj_side == winner:
                    win_adj += 1
                else:
                    win_adj_side = winner
                    win_adj = 1
                if win_adj >= 5:
                    return 1.0 if winner == "w" else 0.0
            else:
                win_adj = 0
                win_adj_side = None

            if not is_mate and len(moves) >= 70 and abs(score) <= 12:
                draw_adj += 1
                if draw_adj >= 8:
                    return 0.5
            else:
                draw_adj = 0

    return 0.5


def run_pair_task(args_tuple):
    eng_path, fen, plus_opts, minus_opts, hash_mb, nodes, max_plies, tc_base_ms, tc_inc_ms = args_tuple
    p_plus = UCIProcess(eng_path, hash_mb, 1)
    p_minus = UCIProcess(eng_path, hash_mb, 1)
    try:
        set_options(p_plus, plus_opts)
        set_options(p_minus, minus_opts)
        p_plus.new_game()
        p_minus.new_game()
        ws1 = play_game_nodes(p_plus, p_minus, fen, nodes, max_plies, tc_base_ms, tc_inc_ms)
        p_plus.new_game()
        p_minus.new_game()
        ws2 = play_game_nodes(p_minus, p_plus, fen, nodes, max_plies, tc_base_ms, tc_inc_ms)
        return ws1 + (1.0 - ws2)  # plus score out of 2.0
    finally:
        p_plus.close()
        p_minus.close()


def emit_header(path: Path, values: Dict[str, float]) -> None:
    lines = [
        "#ifndef SEARCH_PARAMS_H",
        "#define SEARCH_PARAMS_H",
        "",
        "namespace Voraxis {",
        "namespace SearchParams {",
        "",
        "#ifdef SPSA_TUNE",
        "#define SP_DECL inline int",
        "#else",
        "#define SP_DECL constexpr int",
        "#endif",
        "",
    ]
    for name, default, lo, hi, _, _ in ALL_PARAMS:
        val = int(round(max(lo, min(hi, values.get(name, default)))))
        lines.append(f"SP_DECL {name} = {val};")
    lines += [
        "",
        "#undef SP_DECL",
        "",
        "} // namespace SearchParams",
        "} // namespace Voraxis",
        "",
        "#endif",
        "",
    ]
    path.write_text("\n".join(lines), encoding="utf-8")


def parse_tc(tc: str) -> Tuple[int, int]:
    b, inc = tc.split("+", 1) if "+" in tc else (tc, "0")
    return int(round(float(b) * 1000)), int(round(float(inc) * 1000))


def main() -> int:
    ap = argparse.ArgumentParser(description="Parallel SPSA tuner for Voraxis search/TM params")
    ap.add_argument("--engine", default="build/voraxis_spsa")
    ap.add_argument("--mode", choices=["search", "tm", "all"], default="search")
    ap.add_argument("--iters", type=int, default=60)
    ap.add_argument("--pairs-per-iter", type=int, default=4)
    ap.add_argument("--nodes", type=int, default=12000)
    ap.add_argument("--tc", default="0.5+0.01")
    ap.add_argument("--hash", type=int, default=16)
    ap.add_argument("--concurrency", type=int, default=4)
    ap.add_argument("--max-plies", type=int, default=200)
    ap.add_argument("--seed", type=int, default=2026)
    ap.add_argument("--r-scale", type=float, default=40.0, help="Multiplier on Fishtest r_end for shorter runs")
    ap.add_argument("--in-json", default=None)
    ap.add_argument("--out-json", default="/tmp/spsa_state.json")
    ap.add_argument("--out-header", default=None)
    args = ap.parse_args()

    rng = random.Random(args.seed)
    active = SEARCH_PARAMS if args.mode == "search" else (TM_PARAMS if args.mode == "tm" else ALL_PARAMS)

    values: Dict[str, float] = {n: d for n, d, _, _, _, _ in ALL_PARAMS}
    if args.in_json and os.path.exists(args.in_json):
        loaded = json.loads(Path(args.in_json).read_text(encoding="utf-8"))
        for k, v in loaded.get("values", {}).items():
            if k in values:
                values[k] = float(v)

    tc_base_ms, tc_inc_ms = parse_tc(args.tc)
    use_nodes = args.nodes if args.mode == "search" else 0

    A = max(1.0, args.iters * 0.1)
    alpha = 0.602
    gamma = 0.101

    print(
        f"SPSA mode={args.mode} iters={args.iters} pairs/iter={args.pairs_per_iter} "
        f"({'nodes=' + str(use_nodes) if use_nodes > 0 else 'tc=' + args.tc}) "
        f"active_params={len(active)} concurrency={args.concurrency} r_scale={args.r_scale}",
        flush=True,
    )

    t0 = time.perf_counter()
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.concurrency) as ex:
        for k in range(1, args.iters + 1):
            delta: Dict[str, int] = {}
            c_k: Dict[str, float] = {}
            plus_opts: Dict[str, int] = {}
            minus_opts: Dict[str, int] = {}

            for name, _, lo, hi, c_end, _ in active:
                d = 1 if rng.random() < 0.5 else -1
                delta[name] = d
                ck = max(0.5, c_end * ((args.iters / k) ** gamma))
                c_k[name] = ck
                plus_opts[name] = int(round(max(lo, min(hi, values[name] + ck * d))))
                minus_opts[name] = int(round(max(lo, min(hi, values[name] - ck * d))))

            # Also pass frozen params from the other group at current values
            for name, _, lo, hi, _, _ in ALL_PARAMS:
                if name not in plus_opts:
                    iv = int(round(max(lo, min(hi, values[name]))))
                    plus_opts[name] = iv
                    minus_opts[name] = iv

            tasks = []
            for _ in range(args.pairs_per_iter):
                fen = OPENING_FENS[rng.randrange(len(OPENING_FENS))]
                tasks.append(
                    (args.engine, fen, plus_opts, minus_opts, args.hash, use_nodes, args.max_plies, tc_base_ms, tc_inc_ms)
                )

            results = list(ex.map(run_pair_task, tasks))
            plus_total = sum(results)
            games_total = 2.0 * args.pairs_per_iter
            diff = plus_total - (games_total - plus_total)  # in [-games_total, +games_total]

            if diff != 0.0:
                for name, _, lo, hi, c_end, r_base in active:
                    ck = c_k[name]
                    r_end = r_base * args.r_scale
                    a_end = r_end * (c_end ** 2)
                    a_k = a_end * (((A + args.iters) / (A + k)) ** alpha)
                    step = (a_k / ck) * diff * delta[name]
                    max_step = max(0.5, c_end * 0.4)
                    step = max(-max_step, min(max_step, step))
                    values[name] = max(lo, min(hi, values[name] + step))

            if k % 5 == 0 or k == 1 or k == args.iters:
                elapsed = time.perf_counter() - t0
                snap = ", ".join(f"{n.replace('SP_', '')}={int(round(values[n]))}" for n, *_ in active[:8])
                print(
                    f"[{k:3d}/{args.iters}] plus={plus_total:.1f}/{games_total:.0f} "
                    f"elapsed={elapsed:.1f}s | {snap}...",
                    flush=True,
                )

    Path(args.out_json).write_text(json.dumps({"values": values}, indent=2), encoding="utf-8")
    print(f"Saved SPSA state to {args.out_json}", flush=True)
    if args.out_header:
        emit_header(Path(args.out_header), values)
        print(f"Wrote tuned header to {args.out_header}", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
