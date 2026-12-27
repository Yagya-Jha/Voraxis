#!/usr/bin/env python3
"""Cross-platform UCI paired-match and pentanomial SPRT runner (stdlib only)."""

import argparse
import concurrent.futures
import math
import subprocess
import sys
import time
from collections import Counter
from typing import Dict, List, Optional, Tuple

OPENING_FENS = [
    "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1",
    "rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq - 0 1",
    "rnbqkbnr/pp1ppppp/8/2p5/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
    "rnbqkbnr/pppp1ppp/4p3/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
    "rnbqkbnr/pp1ppppp/2p5/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 2",
    "r1bqkbnr/pppp1ppp/2n5/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 2 3",
    "r1bqkbnr/pppp1ppp/2n5/1B2p3/4P3/5N2/PPPP1PPP/RNBQK2R b KQkq - 3 3",
    "r1bqk1nr/pppp1ppp/2n5/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
    "rnbqkbnr/ppp2ppp/4p3/3p4/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 0 3",
    "rnbqkbnr/pp2pppp/2p5/3p4/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 0 3",
    "rnbqkb1r/pppppp1p/5np1/8/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 1 3",
    "rnbqkb1r/pppp1ppp/4pn2/8/2PP4/2N5/PP2PPPP/R1BQKBNR b KQkq - 1 3",
    "rnbqkb1r/ppp1pp1p/5np1/3p4/2PP4/2N5/PP2PPPP/R1BQKBNR w KQkq - 0 4",
    "rnbqkbnr/pp1ppppp/8/2p5/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2",
    "rnbqkb1r/pp2pppp/3p1n2/2p5/3PP3/5N2/PPP2PPP/RNBQKB1R w KQkq - 1 4",
    "rnbqkbnr/pppp1ppp/8/4p3/2P5/8/PP1PPPPP/RNBQKBNR w KQkq - 0 2",
    "rnbqkb1r/pppppppp/5n2/8/2P5/8/PP1PPPPP/RNBQKBNR w KQkq - 1 2",
    "rnbqkbnr/ppp1pppp/8/3p4/3PP3/8/PPP2PPP/RNBQKBNR b KQkq - 0 2",
    "rnbqkbnr/ppp2ppp/8/3pp3/4P3/5N2/PPPP1PPP/RNBQKB1R w KQkq - 0 3",
    "rnbqkb1r/pppp1ppp/4p3/8/3PP3/8/PPP2PPP/RNBQKBNR w KQkq - 0 3",
    "rnbqkb1r/pppppp1p/5np1/8/3PP3/8/PPP2PPP/RNBQKBNR w KQkq - 0 3",
    "rnbqkbnr/ppp1pppp/8/3p4/2P5/8/PP1PPPPP/RNBQKBNR w KQkq - 0 2",
    "rnbqkb1r/pp1ppppp/5n2/2p5/2PP4/8/PP2PPPP/RNBQKBNR w KQkq - 0 3",
    "rnbqkb1r/pp1p1ppp/4pn2/2p5/2P5/5NP1/PP1PPP1P/RNBQKB1R w KQkq - 0 4",
    "r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQK2R b KQkq - 0 5",
    "r1bqk2r/ppppbppp/2n2n2/4p3/4P3/3P1N2/PPP1BPPP/RNBQK2R w KQkq - 3 5",
    "r2qkb1r/pp2nppp/2n1p3/1B1pP3/3P4/2N2N2/PPP2PPP/R1BQK2R w KQkq - 2 7",
    "r1bq1rk1/ppp2ppp/2np1n2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQ1RK1 w - - 0 7",
    "r2q1rk1/ppp1bppp/2n1bn2/3pp3/4P3/1NNP4/PPP2PPP/R1BQKB1R w KQ - 4 7",
    "r1bq1rk1/pp1nppbp/3p1np1/2p5/2PPP3/2N2N2/PP3PPP/R1BQKB1R w KQ - 0 7",
    "r1bq1rk1/pp2ppbp/2np1np1/8/3NP3/2N1BP2/PPPQ2PP/R3KB1R w KQ - 3 9",
    "r2q1rk1/1b1nbppp/p2ppn2/1p6/3NP3/2N1BP2/PPPQ2PP/R3KB1R w KQ - 0 11",
    "r1b2rk1/2q1bppp/p2p1n2/np2p3/3PP3/2N2N2/PPB1QPPP/R1B2RK1 w - - 0 12",
    "r4rk1/pp1n1ppp/2p1pn2/q7/1bPP4/2N2NP1/PP2PPBP/R2Q1RK1 w - - 0 10",
    "r2q1rk1/1pp2ppp/p1np1n2/2b1p1B1/2B1P3/2NP1N2/PPP2PPP/R2Q1RK1 b - - 1 8",
    "r1bqk2r/ppp2ppp/2n5/3p4/1bBPn3/2N2N2/PPP2PPP/R1BQK2R w KQkq - 0 7",
    "r1b1kb1r/ppqp1ppp/2n1pn2/8/2BPP3/2N2N2/PP3PPP/R1BQK2R b KQkq - 0 7",
    "r2qk2r/pb1nbppp/1pn1p3/2pp4/2PP4/1PN2NP1/P3PPBP/R1BQ1RK1 w kq - 2 9",
    "r1bqk2r/pp2ppbp/2np1np1/2p5/2P5/2NP1NP1/PP2PPBP/R1BQK2R w KQkq - 2 6",
    "rnbq1rk1/ppp1bppp/4pn2/3p4/2PP4/5NP1/PP2PPBP/RNBQ1RK1 w - - 4 6",
]


class MiniBoard:
    """Minimal chess board tracking legality, checks, castling, EP, 50-move, 3-fold, insufficient material."""

    def __init__(self, fen: str):
        parts = fen.split()
        self.sq = [None] * 64
        rank, file = 7, 0
        for ch in parts[0]:
            if ch == "/":
                rank -= 1
                file = 0
            elif ch.isdigit():
                file += int(ch)
            else:
                self.sq[rank * 8 + file] = ch
                file += 1
        self.stm = parts[1] if len(parts) > 1 else "w"
        self.castling = parts[2] if len(parts) > 2 else "-"
        self.ep = -1
        if len(parts) > 3 and parts[3] != "-":
            self.ep = (ord(parts[3][1]) - ord("1")) * 8 + (ord(parts[3][0]) - ord("a"))
        self.halfmove = int(parts[4]) if len(parts) > 4 else 0
        self.rep = Counter()
        self.rep[self.rep_key()] += 1

    def rep_key(self) -> Tuple:
        return (tuple(self.sq), self.stm, self.castling, self.ep)

    def _is_white(self, p: Optional[str]) -> bool:
        return p is not None and p.isupper()

    def _is_attacked(self, target: int, by_white: bool) -> bool:
        tr, tf = divmod(target, 8)
        # Pawns
        pr = tr - 1 if by_white else tr + 1
        pawn = "P" if by_white else "p"
        if 0 <= pr < 8:
            for df in (-1, 1):
                pf = tf + df
                if 0 <= pf < 8 and self.sq[pr * 8 + pf] == pawn:
                    return True
        # Knights
        knight = "N" if by_white else "n"
        for dr, df in ((-2, -1), (-2, 1), (-1, -2), (-1, 2), (1, -2), (1, 2), (2, -1), (2, 1)):
            nr, nf = tr + dr, tf + df
            if 0 <= nr < 8 and 0 <= nf < 8 and self.sq[nr * 8 + nf] == knight:
                return True
        # Kings
        king = "K" if by_white else "k"
        for dr in (-1, 0, 1):
            for df in (-1, 0, 1):
                if dr == 0 and df == 0:
                    continue
                nr, nf = tr + dr, tf + df
                if 0 <= nr < 8 and 0 <= nf < 8 and self.sq[nr * 8 + nf] == king:
                    return True
        # Sliders
        diag = ("B", "Q") if by_white else ("b", "q")
        ortho = ("R", "Q") if by_white else ("r", "q")
        for dr, df in ((-1, -1), (-1, 1), (1, -1), (1, 1)):
            nr, nf = tr + dr, tf + df
            while 0 <= nr < 8 and 0 <= nf < 8:
                p = self.sq[nr * 8 + nf]
                if p is not None:
                    if p in diag:
                        return True
                    break
                nr += dr
                nf += df
        for dr, df in ((-1, 0), (1, 0), (0, -1), (0, 1)):
            nr, nf = tr + dr, tf + df
            while 0 <= nr < 8 and 0 <= nf < 8:
                p = self.sq[nr * 8 + nf]
                if p is not None:
                    if p in ortho:
                        return True
                    break
                nr += dr
                nf += df
        return False

    def in_check(self, white: bool) -> bool:
        king = "K" if white else "k"
        try:
            ksq = self.sq.index(king)
        except ValueError:
            return False
        return self._is_attacked(ksq, not white)

    def push_uci(self, uci: str) -> bool:
        if len(uci) < 4 or uci == "0000":
            return False
        f = (ord(uci[1]) - ord("1")) * 8 + (ord(uci[0]) - ord("a"))
        t = (ord(uci[3]) - ord("1")) * 8 + (ord(uci[2]) - ord("a"))
        if not (0 <= f < 64 and 0 <= t < 64):
            return False
        p = self.sq[f]
        if p is None or (self.stm == "w") != p.isupper():
            return False
        cap = self.sq[t]
        is_pawn = p.upper() == "P"
        is_king = p.upper() == "K"
        is_ep = is_pawn and t == self.ep and (f & 7) != (t & 7) and cap is None
        is_castle = is_king and abs((f & 7) - (t & 7)) == 2

        self.sq[f] = None
        if is_ep:
            cap_sq = t - 8 if self.stm == "w" else t + 8
            self.sq[cap_sq] = None
        if len(uci) >= 5:
            pr = uci[4].upper() if self.stm == "w" else uci[4].lower()
            self.sq[t] = pr
        else:
            self.sq[t] = p

        if is_castle:
            if t == 6:
                self.sq[7], self.sq[5] = None, "R"
            elif t == 2:
                self.sq[0], self.sq[3] = None, "R"
            elif t == 62:
                self.sq[63], self.sq[61] = None, "r"
            elif t == 58:
                self.sq[56], self.sq[59] = None, "r"

        # Update castling rights
        rights = set(self.castling) - {"-"}
        if f == 4 or t == 4:
            rights.discard("K")
            rights.discard("Q")
        if f == 7 or t == 7:
            rights.discard("K")
        if f == 0 or t == 0:
            rights.discard("Q")
        if f == 60 or t == 60:
            rights.discard("k")
            rights.discard("q")
        if f == 63 or t == 63:
            rights.discard("k")
        if f == 56 or t == 56:
            rights.discard("q")
        self.castling = "".join(c for c in "KQkq" if c in rights) or "-"

        if is_pawn and abs((f >> 3) - (t >> 3)) == 2:
            self.ep = (f + t) // 2
        else:
            self.ep = -1

        if is_pawn or cap is not None or is_ep:
            self.halfmove = 0
        else:
            self.halfmove += 1

        self.stm = "b" if self.stm == "w" else "w"
        self.rep[self.rep_key()] += 1
        return True

    def is_insufficient_material(self) -> bool:
        pieces = [p for p in self.sq if p is not None]
        types = [p.upper() for p in pieces]
        if any(t in ("P", "R", "Q") for t in types):
            return False
        minors = [(i, p) for i, p in enumerate(self.sq) if p is not None and p.upper() in ("N", "B")]
        if len(minors) <= 1:
            return True
        if len(minors) == 2:
            (s1, p1), (s2, p2) = minors
            if p1.upper() == "B" and p2.upper() == "B" and p1 != p2:
                c1 = ((s1 >> 3) + (s1 & 7)) & 1
                c2 = ((s2 >> 3) + (s2 & 7)) & 1
                return c1 == c2
        return False

    def draw_reason(self) -> Optional[str]:
        if self.rep[self.rep_key()] >= 3:
            return "threefold repetition"
        if self.halfmove >= 100:
            return "fifty-move rule"
        if self.is_insufficient_material():
            return "insufficient material"
        return None


class UCIProcess:
    def __init__(self, path: str, hash_mb: int, threads: int):
        self.proc = subprocess.Popen(
            [path],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL,
            text=True,
            bufsize=1,
        )
        self._send("uci")
        self._wait_for("uciok")
        self._send(f"setoption name Hash value {hash_mb}")
        self._send(f"setoption name Threads value {threads}")
        self._send("setoption name OwnBook value false")
        self._send("isready")
        self._wait_for("readyok")

    def _send(self, cmd: str) -> None:
        assert self.proc.stdin is not None
        self.proc.stdin.write(cmd + "\n")
        self.proc.stdin.flush()

    def _wait_for(self, token: str) -> List[str]:
        assert self.proc.stdout is not None
        lines = []
        while True:
            line = self.proc.stdout.readline()
            if not line:
                raise RuntimeError(f"Engine exited unexpectedly waiting for {token}")
            line = line.strip()
            lines.append(line)
            if line == token or line.startswith(token + " "):
                return lines

    def new_game(self) -> None:
        self._send("ucinewgame")
        self._send("isready")
        self._wait_for("readyok")

    def go(self, fen: str, moves: List[str], go_cmd: str) -> Tuple[str, Optional[int], bool, float]:
        if moves:
            self._send(f"position fen {fen} moves {' '.join(moves)}")
        else:
            self._send(f"position fen {fen}")
        t0 = time.perf_counter()
        self._send(go_cmd)
        last_cp = None
        is_mate = False
        assert self.proc.stdout is not None
        while True:
            line = self.proc.stdout.readline()
            if not line:
                raise RuntimeError("Engine exited during search")
            line = line.strip()
            if line.startswith("info ") and " score " in line:
                parts = line.split()
                idx = parts.index("score")
                if idx + 2 < len(parts):
                    if parts[idx + 1] == "cp":
                        try:
                            last_cp = int(parts[idx + 2])
                            is_mate = False
                        except ValueError:
                            pass
                    elif parts[idx + 1] == "mate":
                        try:
                            last_cp = int(parts[idx + 2])
                            is_mate = True
                        except ValueError:
                            pass
            elif line.startswith("bestmove "):
                best = line.split()[1]
                elapsed_ms = (time.perf_counter() - t0) * 1000.0
                return best, last_cp, (is_mate if best != "0000" else False), elapsed_ms

    def close(self) -> None:
        try:
            self._send("quit")
            self.proc.wait(timeout=3)
        except Exception:
            self.proc.kill()


def play_game(
    white_proc: UCIProcess,
    black_proc: UCIProcess,
    fen: str,
    tc_base_ms: Optional[int],
    tc_inc_ms: int,
    movetime_ms: Optional[int],
    max_plies: int,
) -> Tuple[float, str, List[str]]:
    """Returns (white_score, reason, moves_list)."""
    board = MiniBoard(fen)
    moves: List[str] = []
    clocks = {"w": tc_base_ms or 0, "b": tc_base_ms or 0}
    win_adj = 0
    win_adj_side = None
    draw_adj = 0

    for _ in range(max_plies):
        stm = board.stm
        eng = white_proc if stm == "w" else black_proc
        if movetime_ms is not None:
            go_cmd = f"go movetime {movetime_ms}"
        else:
            go_cmd = f"go wtime {max(1, clocks['w'])} btime {max(1, clocks['b'])} winc {tc_inc_ms} binc {tc_inc_ms}"

        best, score, is_mate, elapsed_ms = eng.go(fen, moves, go_cmd)

        if movetime_ms is None:
            clocks[stm] -= int(elapsed_ms)
            if clocks[stm] < -200:
                return (0.0 if stm == "w" else 1.0), "time forfeit", moves
            clocks[stm] = max(1, clocks[stm] + tc_inc_ms)

        if best == "0000":
            if board.in_check(stm == "w"):
                return (0.0 if stm == "w" else 1.0), "checkmate", moves
            return 0.5, "stalemate", moves

        if not board.push_uci(best):
            return (0.0 if stm == "w" else 1.0), f"illegal move {best}", moves
        moves.append(best)

        if board.halfmove >= 100:
            return 0.5, "fifty-move rule", moves
        dr = board.draw_reason()
        if dr is not None:
            return 0.5, dr, moves

        if score is not None:
            if not is_mate and abs(score) >= 800:
                winner = stm if score > 0 else ("b" if stm == "w" else "w")
                if win_adj_side == winner:
                    win_adj += 1
                else:
                    win_adj_side = winner
                    win_adj = 1
                if win_adj >= 6:
                    return (1.0 if winner == "w" else 0.0), "adjudication", moves
            else:
                win_adj = 0
                win_adj_side = None

            if not is_mate and len(moves) >= 80 and abs(score) <= 10:
                draw_adj += 1
                if draw_adj >= 10:
                    return 0.5, "draw adjudication", moves
            else:
                draw_adj = 0

    return 0.5, "max plies", moves


def play_pair(args_tuple):
    pair_idx, fen, eng1_path, eng2_path, hash_mb, threads, tc_base_ms, tc_inc_ms, movetime_ms, max_plies = args_tuple
    p1 = UCIProcess(eng1_path, hash_mb, threads)
    p2 = UCIProcess(eng2_path, hash_mb, threads)
    try:
        p1.new_game()
        p2.new_game()
        ws1, r1, m1 = play_game(p1, p2, fen, tc_base_ms, tc_inc_ms, movetime_ms, max_plies)
        p1.new_game()
        p2.new_game()
        ws2, r2, m2 = play_game(p2, p1, fen, tc_base_ms, tc_inc_ms, movetime_ms, max_plies)
        s1_game1 = ws1
        s1_game2 = 1.0 - ws2
        return pair_idx, fen, s1_game1, r1, m1, s1_game2, r2, m2
    finally:
        p1.close()
        p2.close()


def pentanomial_stats(penta: List[int], elo0: float, elo1: float) -> Dict[str, float]:
    n = sum(penta)
    if n == 0:
        return {"mean": 0.5, "var": 0.0, "elo": 0.0, "ci": 0.0, "los": 0.5, "llr": 0.0}
    scores = [0.0, 0.25, 0.5, 0.75, 1.0]
    mean = sum(penta[i] * scores[i] for i in range(5)) / n
    var = sum(penta[i] * (scores[i] - mean) ** 2 for i in range(5)) / n
    eps = 1e-9
    mean_c = max(eps, min(1.0 - eps, mean))
    elo = -400.0 * math.log10(1.0 / mean_c - 1.0)
    se = math.sqrt(var / n) if var > 0 else 0.0
    if se > 0:
        d_elo_d_p = 400.0 / (math.log(10.0) * mean_c * (1.0 - mean_c))
        ci = 1.96 * se * d_elo_d_p
        z = (mean - 0.5) / se
        los = 0.5 * (1.0 + math.erf(z / math.sqrt(2.0)))
    else:
        ci = 0.0
        los = 1.0 if mean > 0.5 else (0.0 if mean < 0.5 else 0.5)

    p0 = 1.0 / (1.0 + 10.0 ** (-elo0 / 400.0))
    p1 = 1.0 / (1.0 + 10.0 ** (-elo1 / 400.0))
    llr = 0.0
    if var > eps:
        # Pentanomial normal-approximation LLR matching Fishtest/BayesElo logistic model
        llr = n * ((p1 - p0) * (2.0 * mean - p0 - p1)) / (2.0 * max(var, 1e-6))
    return {"mean": mean, "var": var, "elo": elo, "ci": ci, "los": los, "llr": llr}


def parse_tc(tc: str) -> Tuple[int, int]:
    if "+" in tc:
        base_s, inc_s = tc.split("+", 1)
    else:
        base_s, inc_s = tc, "0"
    return int(round(float(base_s) * 1000)), int(round(float(inc_s) * 1000))


def main() -> int:
    parser = argparse.ArgumentParser(description="Paired pentanomial UCI SPRT runner")
    parser.add_argument("--engine1", required=True)
    parser.add_argument("--engine2", required=True)
    parser.add_argument("--name1", default="Engine1")
    parser.add_argument("--name2", default="Engine2")
    parser.add_argument("--pairs", type=int, default=40)
    parser.add_argument("--tc", default="1+0.02")
    parser.add_argument("--movetime", type=int, default=None, help="Fixed ms per move (overrides --tc)")
    parser.add_argument("--hash", type=int, default=16)
    parser.add_argument("--threads", type=int, default=1)
    parser.add_argument("--concurrency", type=int, default=2)
    parser.add_argument("--max-plies", type=int, default=240)
    parser.add_argument("--elo0", type=float, default=0.0)
    parser.add_argument("--elo1", type=float, default=10.0)
    parser.add_argument("--alpha", type=float, default=0.05)
    parser.add_argument("--beta", type=float, default=0.05)
    parser.add_argument("--pgn", default=None)
    args = parser.parse_args()

    tc_base_ms, tc_inc_ms = (None, 0) if args.movetime is not None else parse_tc(args.tc)
    lower_bound = math.log(args.beta / (1.0 - args.alpha))
    upper_bound = math.log((1.0 - args.beta) / args.alpha)

    print(f"Match: {args.name1} vs {args.name2} | {args.pairs} pairs ({args.pairs * 2} games)")
    print(f"Control: {'movetime ' + str(args.movetime) + 'ms' if args.movetime else args.tc} | Hash={args.hash} Threads={args.threads} Concurrency={args.concurrency}")
    print(f"SPRT: elo0={args.elo0} elo1={args.elo1} bounds=[{lower_bound:.2f}, {upper_bound:.2f}]")
    print(
        "Equivalent fastchess command:\n  fastchess "
        f"-engine cmd={args.engine1} name={args.name1} option.OwnBook=false "
        f"-engine cmd={args.engine2} name={args.name2} option.OwnBook=false "
        f"-each tc={args.tc} option.Hash={args.hash} option.Threads={args.threads} "
        f"-rounds {args.pairs} -repeat -concurrency {args.concurrency} "
        f"-sprt elo0={args.elo0} elo1={args.elo1} alpha={args.alpha} beta={args.beta}"
    )

    jobs = [
        (
            i,
            OPENING_FENS[i % len(OPENING_FENS)],
            args.engine1,
            args.engine2,
            args.hash,
            args.threads,
            tc_base_ms,
            tc_inc_ms,
            args.movetime,
            args.max_plies,
        )
        for i in range(args.pairs)
    ]

    penta = [0, 0, 0, 0, 0]
    w = d = l = 0
    pgn_file = open(args.pgn, "w", encoding="utf-8") if args.pgn else None

    t0 = time.perf_counter()
    try:
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.concurrency) as ex:
            futures = [ex.submit(play_pair, job) for job in jobs]
            for done, fut in enumerate(concurrent.futures.as_completed(futures), 1):
                pair_idx, fen, s1, r1, m1, s2, r2, m2 = fut.result()
                pair_score = s1 + s2
                bucket = int(round(pair_score * 2.0))
                penta[bucket] += 1
                for s in (s1, s2):
                    if s == 1.0:
                        w += 1
                    elif s == 0.5:
                        d += 1
                    else:
                        l += 1

                if pgn_file:
                    for gi, (white, black, res, reason, mv) in enumerate([
                        (args.name1, args.name2, "1-0" if s1 == 1.0 else ("0-1" if s1 == 0.0 else "1/2-1/2"), r1, m1),
                        (args.name2, args.name1, "1-0" if s2 == 0.0 else ("0-1" if s2 == 1.0 else "1/2-1/2"), r2, m2),
                    ]):
                        pgn_file.write(f'[Event "Voraxis Paired Match"]\n[Round "{pair_idx + 1}.{gi + 1}"]\n')
                        pgn_file.write(f'[White "{white}"]\n[Black "{black}"]\n[FEN "{fen}"]\n')
                        pgn_file.write(f'[Result "{res}"]\n[Termination "{reason}"]\n\n')
                        pgn_file.write(f"{' '.join(mv)} {res}\n\n")
                    pgn_file.flush()

                if done % 5 == 0 or done == args.pairs:
                    st = pentanomial_stats(penta, args.elo0, args.elo1)
                    print(
                        f"[{done:3d}/{args.pairs}] W-D-L: {w}-{d}-{l} ({st['mean']*100:.1f}%) "
                        f"Penta: {penta} Elo: {st['elo']:+.1f} +/- {st['ci']:.1f} "
                        f"LOS: {st['los']*100:.1f}% LLR: {st['llr']:.2f}"
                    )
                    sys.stdout.flush()
    finally:
        if pgn_file:
            pgn_file.close()

    elapsed = time.perf_counter() - t0
    st = pentanomial_stats(penta, args.elo0, args.elo1)
    print(f"\nFinished {args.pairs * 2} games in {elapsed:.1f}s")
    print(f"Final W-D-L ({args.name1}): {w}-{d}-{l} ({st['mean']*100:.1f}%)")
    print(f"Pentanomial [0,0.5,1,1.5,2]: {penta}")
    print(f"Elo: {st['elo']:+.1f} +/- {st['ci']:.1f} (95% CI) | LOS: {st['los']*100:.1f}% | LLR: {st['llr']:.2f}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
