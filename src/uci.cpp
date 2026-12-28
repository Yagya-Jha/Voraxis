#include "uci.h"
#include "movegen.h"
#include "search.h"
#include "search_params.h"
#include "threadpool.h"
#include "book.h"
#include "syzygy_bridge.h"
#include "evaluate.h"
#include <iostream>
#include <sstream>
#include <chrono>
#include <algorithm>

namespace Voraxis {
namespace UCI {

UCIOptions options;

static void parsePosition(std::istringstream& iss, Board& board) {
    std::string token;
    if (!(iss >> token)) return;

    if (token == "startpos") {
        board.reset();
        iss >> token;
    } else if (token == "fen") {
        std::string fen;
        while (iss >> token && token != "moves") {
            if (!fen.empty()) fen += " ";
            fen += token;
        }
        board.loadFEN(fen);
    }

    if (token == "moves") {
        std::string moveStr;
        while (iss >> moveStr) {
            Movegen::MoveList legalMoves;
            Movegen::generateLegalMoves(board, legalMoves);
            bool found = false;
            for (const auto& m : legalMoves) {
                if (m.toUCI() == moveStr) {
                    board.applyMove(m);
                    found = true;
                    break;
                }
            }
            if (!found) {
                Move m = Move::fromUCI(moveStr, board);
                if (m.from != SQ_NONE) {
                    board.applyMove(m);
                }
            }
        }
    }
}

void runBench(int depth) {
    if (depth < 1) depth = 1;
    static const char* const benchFENs[] = {
        "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
        "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
        "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        "r1bq1rk1/pp2ppbp/2np1np1/8/3NP3/2N1BP2/PPPQ2PP/R3KB1R w KQ - 3 9",
        "2rr3k/pp3pp1/1nnqbN1p/3pN3/2pP4/2P3Q1/PPB4P/R4RK1 w - - 0 1",
        "8/k7/3p4/p2P1p2/P2P1P2/8/8/K7 w - - 0 1",
        "r2q1rk1/ppp2ppp/2n1bn2/2b1p3/2B1P3/2NP1N2/PPP2PPP/R1BQ1RK1 w - - 4 8",
        "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        "r1bqk2r/pppp1ppp/2n2n2/2b1p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4",
        "r1b2rk1/2q1bppp/p2p1n2/np2p3/3PP3/2N2N2/PPB1QPPP/R1B2RK1 w - - 0 12",
        "3r2k1/pp3ppp/2n1pn2/q7/3P4/P1PB1N2/2Q2PPP/R3R1K1 w - - 0 16",
        "r2qkb1r/pp2nppp/2n1p3/1B1pP3/3P4/2N2N2/PPP2PPP/R1BQK2R w KQkq - 2 7",
        "2r2rk1/1b2qppp/p2ppn2/1p6/3NPP2/2N1BQ2/PPP3PP/3R1RK1 w - - 0 15",
        "r1bq1rk1/pppp1ppp/2n2n2/4p3/1b2P3/2N2N2/PPPP1PPP/R1BQKB1R w KQ - 4 5",
        "4r1k1/p4ppp/1p6/8/2R5/1P3P2/P5PP/6K1 w - - 0 25",
        "8/5pk1/R5p1/7p/4P3/2r2P2/6PK/8 w - - 0 36",
        "8/8/4kpp1/3p1b2/p6P/2B5/6P1/6K1 b - - 0 47",
        "1k1r4/pp1b1R2/3q2pp/4p3/2B5/4Q3/PPP2B2/2K5 b - - 0 1",
        "r3r1k1/ppqb1ppp/8/4p1NQ/8/2N5/PP3PPP/R3R1K1 w - - 0 18",
        "r1b1kb1r/pppp1ppp/5q2/4n3/3KP3/2N3PN/PPP4P/R1BQ1B1R b kq - 0 1",
        "5rk1/pp4pp/4p3/2R3Q1/3n4/2q4r/P1P2PPP/5RK1 b - - 0 22",
        "3rr1k1/1p3pp1/p1nbpn1p/q7/3PP3/2N2N2/PPB2PPP/R2QR1K1 w - - 0 15",
        "8/1p3pkp/p1b3p1/3p4/3P4/1P2P3/P3BPPP/6K1 w - - 0 30",
        "r4rk1/pp1n1ppp/2p1pn2/q7/1bPP4/2N2NP1/PP2PPBP/R2Q1RK1 w - - 0 10",
        "2r3k1/5ppp/p3p3/1p1n4/3P4/P3PN2/1P3PPP/2R3K1 w - - 0 22",
        "6k1/5p1p/4p1p1/3pP3/3P4/4K1P1/5P1P/8 w - - 0 40"
    };
    constexpr int numFens = sizeof(benchFENs) / sizeof(benchFENs[0]);

    int prevThreads = ThreadPool::getThreadCount();
    int prevHash = options.hashMB;
    bool prevBook = options.ownBook;

    ThreadPool::setThreadCount(1);
    Search::setTTSize(64);
    Search::clearTT();
    ThreadPool::clearHistory();
    options.ownBook = false;

    Board board;
    long long totalNodes = 0;
    long long t0 = Search::nowMs();

    for (int i = 0; i < numFens; ++i) {
        board.loadFEN(benchFENs[i]);
        Search::SearchLimits limits;
        limits.depth = depth;
        limits.startTime = Search::nowMs();
        Search::getBestMove(board, limits);
        totalNodes += ThreadPool::getTotalNodes();
    }

    long long elapsed = Search::nowMs() - t0;
    long long nps = elapsed > 0 ? (totalNodes * 1000 / elapsed) : (totalNodes * 1000);
    std::cout << "info string bench depth " << depth << " positions " << numFens
              << " time " << elapsed << " ms\n";
    std::cout << totalNodes << " nodes " << nps << " nps\n";
    std::cout.flush();

    options.ownBook = prevBook;
    if (prevHash != 64) Search::setTTSize(prevHash);
    if (prevThreads != 1) ThreadPool::setThreadCount(prevThreads);
}

void handleCommand(const std::string& line, Board& board, bool& running) {
    std::istringstream iss(line);
    std::string command;
    if (!(iss >> command)) return;

    if (command == "uci") {
        std::cout << "id name Voraxis 1.0\n";
        std::cout << "id author Voraxis Team\n";
        std::cout << "option name Hash type spin default 64 min 1 max 2048\n";
        std::cout << "option name Clear Hash type button\n";
        std::cout << "option name Threads type spin default 1 min 1 max 128\n";
        std::cout << "option name Move Overhead type spin default 10 min 0 max 5000\n";
        std::cout << "option name OwnBook type check default true\n";
        std::cout << "option name BookPath type string default books/komodo.bin\n";
        std::cout << "option name SyzygyPath type string default books/syzygy\n";
        std::cout << "uciok\n";
        std::cout.flush();
    } else if (command == "setoption") {
        std::string token, optName, optValue;
        while (iss >> token) {
            if (token == "name") {
                optName = "";
                while (iss >> token && token != "value") {
                    if (!optName.empty()) optName += " ";
                    optName += token;
                }
            }
            if (token == "value") {
                std::getline(iss, optValue);
                size_t first = optValue.find_first_not_of(" \t\r\n");
                if (first != std::string::npos) {
                    optValue = optValue.substr(first);
                    size_t last = optValue.find_last_not_of(" \t\r\n");
                    optValue = optValue.substr(0, last + 1);
                } else {
                    optValue = "";
                }
                break;
            }
        }

        std::string lowerName = optName;
        std::transform(lowerName.begin(), lowerName.end(), lowerName.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

        if (lowerName == "hash") {
            try {
                int mb = std::stoi(optValue);
                options.hashMB = mb;
                Search::setTTSize(mb);
            } catch (...) {}
        } else if (lowerName == "clear hash") {
            Search::clearTT();
            ThreadPool::clearHistory();
        } else if (lowerName == "threads") {
            try {
                options.threads = std::max(1, std::min(128, std::stoi(optValue)));
                ThreadPool::setThreadCount(options.threads);
            } catch (...) {}
        } else if (lowerName == "move overhead") {
            try {
                options.moveOverhead = std::max(0, std::min(5000, std::stoi(optValue)));
            } catch (...) {}
        } else if (lowerName == "ownbook") {
            std::string lowerVal = optValue;
            std::transform(lowerVal.begin(), lowerVal.end(), lowerVal.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            options.ownBook = (lowerVal == "true" || lowerVal == "1");
        } else if (lowerName == "bookpath") {
            options.bookPath = optValue;
            Book::init(optValue);
        } else if (lowerName == "syzygypath") {
            options.syzygyPath = optValue;
            Syzygy::init(optValue);
#ifdef SPSA_TUNE
        } else {
            try {
                int v = std::stoi(optValue);
                using namespace SearchParams;
                if (lowerName == "sp_rfp_margin") SP_RFP_MARGIN = v;
                else if (lowerName == "sp_rfp_imp") SP_RFP_IMP = v;
                else if (lowerName == "sp_razor_base") SP_RAZOR_BASE = v;
                else if (lowerName == "sp_razor_slope") SP_RAZOR_SLOPE = v;
                else if (lowerName == "sp_nmp_base") SP_NMP_BASE = v;
                else if (lowerName == "sp_nmp_div") SP_NMP_DIV = std::max(1, v);
                else if (lowerName == "sp_nmp_eval_div") SP_NMP_EVAL_DIV = std::max(1, v);
                else if (lowerName == "sp_probcut_margin") SP_PROBCUT_MARGIN = v;
                else if (lowerName == "sp_probcut_imp") SP_PROBCUT_IMP = v;
                else if (lowerName == "sp_se_margin_x10") SP_SE_MARGIN_X10 = v;
                else if (lowerName == "sp_double_ext_margin") SP_DOUBLE_EXT_MARGIN = v;
                else if (lowerName == "sp_fut_base") SP_FUT_BASE = v;
                else if (lowerName == "sp_fut_slope") SP_FUT_SLOPE = v;
                else if (lowerName == "sp_lmp_base") SP_LMP_BASE = v;
                else if (lowerName == "sp_hist_prune_slope") SP_HIST_PRUNE_SLOPE = v;
                else if (lowerName == "sp_see_quiet_coeff") SP_SEE_QUIET_COEFF = v;
                else if (lowerName == "sp_see_cap_slope") SP_SEE_CAP_SLOPE = v;
                else if (lowerName == "sp_lmr_base_x100") { SP_LMR_BASE_X100 = v; Search::rebuildLMRTable(); }
                else if (lowerName == "sp_lmr_div_x100") { SP_LMR_DIV_X100 = std::max(50, v); Search::rebuildLMRTable(); }
                else if (lowerName == "sp_lmr_hist_div") SP_LMR_HIST_DIV = std::max(256, v);
                else if (lowerName == "sp_lmr_deeper_base") SP_LMR_DEEPER_BASE = v;
                else if (lowerName == "sp_asp_delta") SP_ASP_DELTA = std::max(1, v);
                else if (lowerName == "sp_hist_bonus_mul") SP_HIST_BONUS_MUL = v;
                else if (lowerName == "sp_hist_bonus_cap") SP_HIST_BONUS_CAP = v;
                else if (lowerName == "sp_tm_node_base_x100") SP_TM_NODE_BASE_X100 = v;
                else if (lowerName == "sp_tm_stab_base_x100") SP_TM_STAB_BASE_X100 = v;
                else if (lowerName == "sp_tm_stab_step_x100") SP_TM_STAB_STEP_X100 = v;
                else if (lowerName == "sp_tm_fall_slope_x1000") SP_TM_FALL_SLOPE_X1000 = v;
                else if (lowerName == "sp_tm_faillow_x100") SP_TM_FAILLOW_X100 = v;
                else if (lowerName == "sp_tm_sudden_death_div") SP_TM_SUDDEN_DEATH_DIV = std::max(5, v);
            } catch (...) {}
#endif
        }
    } else if (command == "isready") {
        std::cout << "readyok\n";
        std::cout.flush();
    } else if (command == "ucinewgame") {
        board.reset();
        Search::clearTT();
        ThreadPool::clearHistory();
    } else if (command == "position") {
        parsePosition(iss, board);
    } else if (command == "stop") {
        ThreadPool::stop();
    } else if (command == "go") {
        Search::SearchLimits limits;
        int64_t wtime = -1, btime = -1, winc = 0, binc = 0, movetime = -1, nodesLimit = -1;
        int movestogo = -1, depth = -1;
        bool infinite = false;
        std::string token;
        while (iss >> token) {
            if (token == "wtime") iss >> wtime;
            else if (token == "btime") iss >> btime;
            else if (token == "winc") iss >> winc;
            else if (token == "binc") iss >> binc;
            else if (token == "movestogo") iss >> movestogo;
            else if (token == "movetime") iss >> movetime;
            else if (token == "depth") iss >> depth;
            else if (token == "nodes") iss >> nodesLimit;
            else if (token == "infinite") infinite = true;
        }

        if (infinite) {
            limits.infinite = true;
        } else if (movetime > 0) {
            limits.time = std::max<int64_t>(1, movetime - options.moveOverhead);
            limits.optimumTime = limits.time;
            limits.fixedMoveTime = true;
        } else if (wtime >= 0 || btime >= 0) {
            int64_t myTime = (board.getSideToMove() == WHITE) ? wtime : btime;
            int64_t myInc = (board.getSideToMove() == WHITE) ? winc : binc;
            myTime = std::max<int64_t>(1, myTime - options.moveOverhead);
            if (myTime > 0) {
                if (movestogo > 0) {
                    limits.optimumTime = (myTime / (movestogo + 1)) + (myInc * 3 / 4);
                } else {
                    limits.optimumTime = (myTime / SearchParams::SP_TM_SUDDEN_DEATH_DIV) + (myInc * 4 / 5);
                }
                limits.optimumTime = std::min(limits.optimumTime, myTime / 2);
                limits.optimumTime = std::max<int64_t>(1, limits.optimumTime);
                limits.time = std::min(myTime / 2, limits.optimumTime * 5 / 2);
                limits.time = std::max(limits.time, limits.optimumTime);
            }
        }

        if (depth > 0) {
            limits.depth = depth;
        }
        if (nodesLimit > 0) {
            limits.maxNodes = nodesLimit;
        }

        if (options.ownBook && !limits.infinite && limits.depth <= 0 && limits.maxNodes <= 0) {
            Move bookMove = Book::getBookMove(board, 25);
            if (bookMove.from != SQ_NONE) {
                std::cout << "bestmove " << bookMove.toUCI() << "\n";
                std::cout.flush();
                return;
            }
        }

        limits.startTime = Search::nowMs();

        Move bestMove = Search::getBestMove(board, limits);
        if (bestMove.from != SQ_NONE) {
            std::cout << "bestmove " << bestMove.toUCI() << "\n";
        } else {
            std::cout << "bestmove 0000\n";
        }
        std::cout.flush();
    } else if (command == "bench") {
        int depth = 10;
        iss >> depth;
        runBench(depth);
    } else if (command == "perft") {
        int depth = 1;
        iss >> depth;
        auto start = std::chrono::high_resolution_clock::now();
        uint64_t nodes = Movegen::perft(board, depth);
        auto end = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(end - start).count();
        std::cout << "Depth " << depth << ": " << nodes << " nodes in " << ms << " ms\n";
        std::cout.flush();
    } else if (command == "test") {
        Movegen::runPerftSuite();
    } else if (command == "d" || command == "print") {
        board.print();
    } else if (command == "eval") {
        std::cout << Evaluate::formatEvalBreakdown(board);
        std::cout.flush();
    } else if (command == "quit") {
        running = false;
    }
}

void loop() {
    Board board;
    bool running = true;
    std::string line;

    while (running && std::getline(std::cin, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        handleCommand(line, board, running);
        if (Search::quitRequested.load(std::memory_order_relaxed)) {
            running = false;
        }
    }
}

}
}
