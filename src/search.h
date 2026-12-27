#ifndef SEARCH_H
#define SEARCH_H

#include "board.h"
#include "movegen.h"
#include <chrono>
#include <vector>
#include <cstdint>
#include <atomic>
#include <memory>

namespace Voraxis {
namespace Search {

struct SearchLimits {
    int64_t time = -1;
    int64_t optimumTime = -1;
    int depth = -1;
    int64_t maxNodes = -1;
    int64_t startTime = 0;
    bool infinite = false;
    bool fixedMoveTime = false;
};

enum TTFlag : uint8_t {
    TT_NONE = 0,
    TT_EXACT,
    TT_LOWERBOUND,
    TT_UPPERBOUND
};

constexpr int MAX_PLY = 128;
constexpr int MATE_SCORE = 32000;
constexpr int MATE_THRESHOLD = 31000;
constexpr int TB_WIN_SCORE = 29000;
constexpr int TB_WIN_THRESHOLD = 28000;
constexpr int VALUE_INFINITE = 32001;
constexpr int VALUE_NONE = 32002;
constexpr size_t TT_ENTRIES = 1048576;

struct TTEntry {
    uint64_t key = 0;
    int16_t score = 0;
    int16_t staticEval = VALUE_NONE;
    int8_t depth = 0;
    uint8_t flag = TT_NONE;
    uint8_t gen = 0;
    Move bestMove;
};

extern std::atomic<bool> stopSearch;
extern std::atomic<bool> quitRequested;
extern size_t ttMask;
extern std::vector<TTEntry> ttTable;
extern std::atomic<uint8_t> ttGen;

long long nowMs();
void checkTime(int threadId, const SearchLimits& limits, long long nodes);

int scoreToTT(int score, int ply);
int scoreFromTT(int score, int ply);
bool probeTT(uint64_t key, TTEntry& out);
void storeTT(uint64_t key, int depth, int score, TTFlag flag, Move bestMove, int ply, int staticEval = VALUE_NONE);
void clearTT();
void setTTSize(size_t mbSize);
int getHashFull();
std::vector<Move> extractPV(Board board, int depth);

struct SearchWorker {
    int threadId = 0;
    Board board;
    SearchLimits limits;
    std::atomic<long long> searchedNodes{0};
    std::atomic<int> seldepth{0};
    int historyTable[12][64];
    int conthist[12][64][12][64];
    Move killerMoves[MAX_PLY + 2][2];
    Move counterMoveTable[64][64];
    int staticEvalStack[MAX_PLY + 8];
    Move bestMove;
    int bestScore = 0;

    SearchWorker(int id = 0);
    void reset();

    Move searchRoot(bool isMainThread);
    int negamax(int depth, int alpha, int beta, int ply, bool allowNull, Move excludedMove, Move prevMove);
    int quiescence(int alpha, int beta, int ply);
    int scoreMove(const Move& move, int ply, const Move& ttMove, const Move& prevMove);
    std::vector<Move> returnSortedMoves(int ply, const Move& prevMove);
};

int getPieceValue(int pType);
bool isPseudoLegal(const Board& b, const Move& m);
bool isLegalMove(Board& b, const Move& m);

Move getBestMove(Board& board, const SearchLimits& limits = SearchLimits());

}
}

#endif
