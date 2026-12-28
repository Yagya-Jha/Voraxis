#include "../src/board.h"
#include "../src/book.h"
#include "../src/evaluate.h"
#include "../src/movegen.h"
#include "../src/search.h"
#include "../src/threadpool.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <streambuf>
#include <string>
#include <vector>

using namespace Voraxis;

struct NullBuf : public std::streambuf {
    int overflow(int c) override { return c; }
};

struct PendingSample {
    std::string fen;
    int whiteCp;
};

static bool isQuietMove(const Move& m) {
    return m.captured == NO_PIECE && !m.isEnPassant && m.promotion == NO_PIECE;
}

static bool isTerminal(Board& board, Movegen::MoveList& legal, int ply, double& result) {
    legal.clear();
    Movegen::generateLegalMoves(board, legal);
    if (legal.empty()) {
        if (Movegen::inCheck(board, board.getSideToMove())) {
            result = (board.getSideToMove() == WHITE) ? 0.0 : 1.0;
        } else {
            result = 0.5;
        }
        return true;
    }
    if (board.isThreefoldRepetition() || board.isFiftyMoveDraw() ||
        board.isInsufficientMaterial() || ply >= 260) {
        result = 0.5;
        return true;
    }
    return false;
}

int main(int argc, char** argv) {
    int targetGames = 2000;
    int64_t nodesPerMove = 4000;
    uint64_t seed = 1;
    int maxPerGame = 50;
    int hashMB = 16;
    std::string outPath = "/tmp/voraxis_texel.epd";
    std::string bookPath = "books/komodo.bin";

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--games" && i + 1 < argc) targetGames = std::atoi(argv[++i]);
        else if (arg == "--nodes" && i + 1 < argc) nodesPerMove = std::atoll(argv[++i]);
        else if (arg == "--seed" && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (arg == "--out" && i + 1 < argc) outPath = argv[++i];
        else if (arg == "--book" && i + 1 < argc) bookPath = argv[++i];
        else if (arg == "--max-per-game" && i + 1 < argc) maxPerGame = std::atoi(argv[++i]);
        else if (arg == "--hash" && i + 1 < argc) hashMB = std::atoi(argv[++i]);
        else if (arg == "--help") {
            std::cerr << "Usage: datagen [--games N] [--nodes N] [--seed S] [--out PATH] "
                         "[--book PATH] [--max-per-game N] [--hash MB]\n";
            return 0;
        }
    }

    Movegen::initAttackTables();
    Board::initZobrist();
    Evaluate::init();
    Search::setTTSize(static_cast<size_t>(std::max(1, hashMB)));
    ThreadPool::init(1);
    bool bookLoaded = Book::init(bookPath);

    std::ofstream out(outPath);
    if (!out.is_open()) {
        std::cerr << "Failed to open output file: " << outPath << "\n";
        ThreadPool::cleanup();
        return 1;
    }

    std::mt19937_64 rng(seed);
    NullBuf nullBuf;
    std::streambuf* origCout = std::cout.rdbuf();

    std::cerr << "[datagen] seed=" << seed << " games=" << targetGames
              << " nodes=" << nodesPerMove << " book=" << (bookLoaded ? bookPath : "none")
              << " out=" << outPath << "\n";

    long long totalPositions = 0;
    int whiteWins = 0, blackWins = 0, draws = 0;
    auto tStart = std::chrono::steady_clock::now();

    std::vector<PendingSample> gameSamples;
    gameSamples.reserve(256);

    int gamesDone = 0;
    while (gamesDone < targetGames) {
        Board board;
        board.reset();
        Search::clearTT();
        ThreadPool::clearHistory();
        gameSamples.clear();

        int ply = 0;
        bool aborted = false;
        Movegen::MoveList legal;

        // Opening diversification: 4-8 book plies + 2 random moves (or 8 random moves if no book)
        int bookPlies = bookLoaded ? static_cast<int>(4 + (rng() % 5)) : 0;
        for (int i = 0; i < bookPlies; ++i) {
            double dummyRes = 0.5;
            if (isTerminal(board, legal, ply, dummyRes)) {
                aborted = true;
                break;
            }
            Move bm = Book::getBookMove(board, 30);
            if (bm.from == SQ_NONE) break;
            bool ok = false;
            for (int k = 0; k < legal.count; ++k) {
                if (legal[k] == bm) {
                    bm = legal[k];
                    ok = true;
                    break;
                }
            }
            if (!ok) break;
            board.applyMove(bm);
            ply++;
        }

        int randPlies = bookLoaded ? 2 : std::max(0, 8 - ply);
        for (int i = 0; i < randPlies && !aborted; ++i) {
            double dummyRes = 0.5;
            if (isTerminal(board, legal, ply, dummyRes)) {
                aborted = true;
                break;
            }
            size_t idx = static_cast<size_t>(rng() % legal.count);
            board.applyMove(legal[static_cast<int>(idx)]);
            ply++;
        }

        if (aborted) continue;

        double result = 0.5;
        int winStreak = 0;
        int winSign = 0;
        int drawStreak = 0;

        while (true) {
            if (isTerminal(board, legal, ply, result)) {
                break;
            }

            Search::SearchLimits limits;
            limits.maxNodes = nodesPerMove;
            limits.startTime = Search::nowMs();

            std::cout.rdbuf(&nullBuf);
            Move bestMove = Search::getBestMove(board, limits);
            std::cout.rdbuf(origCout);

            int stmScore = ThreadPool::getBestScore();
            int whiteScore = (board.getSideToMove() == WHITE) ? stmScore : -stmScore;

            bool validMove = false;
            for (int k = 0; k < legal.count; ++k) {
                if (legal[k] == bestMove) {
                    bestMove = legal[k];
                    validMove = true;
                    break;
                }
            }
            if (!validMove) {
                bestMove = legal[0];
            }

            bool inChk = Movegen::inCheck(board, board.getSideToMove());
            if (ply >= 8 && !inChk && isQuietMove(bestMove) && std::abs(stmScore) < 2000) {
                gameSamples.push_back({board.getFEN(), whiteScore});
            }

            if (std::abs(whiteScore) >= 600) {
                int s = (whiteScore > 0) ? 1 : -1;
                if (s == winSign) {
                    winStreak++;
                } else {
                    winSign = s;
                    winStreak = 1;
                }
                if (winStreak >= 4) {
                    result = (winSign > 0) ? 1.0 : 0.0;
                    break;
                }
            } else {
                winStreak = 0;
                winSign = 0;
            }

            if (ply >= 80 && std::abs(whiteScore) <= 15) {
                drawStreak++;
                if (drawStreak >= 10) {
                    result = 0.5;
                    break;
                }
            } else {
                drawStreak = 0;
            }

            board.applyMove(bestMove);
            ply++;
        }

        if (gameSamples.size() > static_cast<size_t>(maxPerGame)) {
            std::shuffle(gameSamples.begin(), gameSamples.end(), rng);
            gameSamples.resize(static_cast<size_t>(maxPerGame));
        }

        const char* wdlStr = (result > 0.75) ? "1.0" : ((result < 0.25) ? "0.0" : "0.5");
        for (const auto& s : gameSamples) {
            out << s.fen << " | " << s.whiteCp << " | " << wdlStr << "\n";
        }
        totalPositions += static_cast<long long>(gameSamples.size());
        if (result > 0.75) whiteWins++;
        else if (result < 0.25) blackWins++;
        else draws++;
        gamesDone++;

        if (gamesDone % 100 == 0 || gamesDone == targetGames) {
            double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - tStart).count();
            std::cerr << "[datagen] seed=" << seed << " " << gamesDone << "/" << targetGames
                      << " pos=" << totalPositions << " W/D/L=" << whiteWins << "/" << draws << "/" << blackWins
                      << " " << std::fixed << std::setprecision(1) << secs << "s"
                      << " (" << (secs > 0 ? gamesDone / secs : 0.0) << " g/s, "
                      << (secs > 0 ? totalPositions / secs : 0.0) << " pos/s)\n";
            out.flush();
        }
    }

    out.close();
    Book::close();
    ThreadPool::cleanup();
    return 0;
}
