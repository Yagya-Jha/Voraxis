#ifndef SEARCH_H
#define SEARCH_H

#include "board.h"
#include "movegen.h"
#include "evaluate.h"
#include <chrono>
#include <vector>
#include <cstdint>
#include <atomic>
#include <memory>
#include <algorithm>
#include <cstdlib>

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
    TT_UPPERBOUND = 1,
    TT_LOWERBOUND = 2,
    TT_EXACT = 3
};

constexpr int MAX_PLY = 128;
constexpr int MATE_SCORE = 32000;
constexpr int MATE_THRESHOLD = 31000;
constexpr int TB_WIN_SCORE = 29000;
constexpr int TB_WIN_THRESHOLD = 28000;
constexpr int VALUE_INFINITE = 32001;
constexpr int VALUE_NONE = 32002;
constexpr int MAX_HISTORY = 16384;

struct SearchStack {
    int staticEval = VALUE_NONE;
    Move currentMove;
    Move excludedMove;
    Move killers[2];
    int16_t (*contHistEntry)[64] = nullptr;
    int doubleExts = 0;
    bool inCheck = false;
    bool ttPV = false;
};

struct TTData {
    uint16_t move16 = 0;
    int16_t score = 0;
    int16_t staticEval = VALUE_NONE;
    int8_t depth = 0;
    uint8_t genBound8 = 0;

    TTFlag flag() const { return static_cast<TTFlag>(genBound8 & 0x03); }
    bool isPV() const { return (genBound8 & 0x04) != 0; }
    uint8_t gen() const { return static_cast<uint8_t>(genBound8 & 0xF8); }
};

struct TTEntry {
    std::atomic<uint64_t> keyXorData;
    std::atomic<uint64_t> data;
};
static_assert(sizeof(TTEntry) == 16, "TTEntry must be exactly 16 bytes");
static_assert(std::atomic<uint64_t>::is_always_lock_free, "atomic<uint64_t> must be lock-free");

struct alignas(64) TTCluster {
    TTEntry entries[4];
};
static_assert(sizeof(TTCluster) == 64, "TTCluster must be exactly 64 bytes");

extern std::atomic<bool> stopSearch;
extern std::atomic<bool> quitRequested;
extern std::unique_ptr<TTCluster[]> ttClusters;
extern size_t ttClusterMask;
extern size_t ttClusterCount;
extern std::atomic<uint8_t> ttGen;

long long nowMs();
void checkTime(int threadId, const SearchLimits& limits, long long nodes);

uint16_t packMove(const Move& m);
Move unpackMove(uint16_t m16, const Board& board);

int scoreToTT(int score, int ply);
int scoreFromTT(int score, int ply);
void prefetchTT(uint64_t key);
bool probeTT(uint64_t key, TTData& out);
void storeTT(uint64_t key, int depth, int score, TTFlag flag, Move bestMove, int ply, int staticEval = VALUE_NONE, bool ttPV = false);
void clearTT();
void setTTSize(size_t mbSize);
int getHashFull();
std::vector<Move> extractPV(const Board& rootBoard, int depth);

inline int dampFiftyMove(int eval, int halfmoveClock) {
    if (halfmoveClock >= 20 && std::abs(eval) < TB_WIN_THRESHOLD) {
        return eval * (200 - std::min(100, halfmoveClock)) / 200;
    }
    return eval;
}

constexpr size_t EVAL_TABLE_SIZE = 8192;
constexpr size_t EVAL_TABLE_MASK = EVAL_TABLE_SIZE - 1;

struct EvalHashEntry {
    uint64_t key = 0;
    int16_t score = 0;
    uint8_t valid = 0;
    uint8_t pad[5] = {};
};
static_assert(sizeof(EvalHashEntry) == 16, "EvalHashEntry must be 16 bytes");

struct alignas(64) SearchWorker {
    int threadId = 0;
    Board board;
    SearchLimits limits;
    std::atomic<long long> searchedNodes{0};
    std::atomic<int> seldepth{0};
    int16_t historyTable[12][64];
    int16_t conthist[12][64][12][64];
    int16_t capHist[12][64][6];
    Move counterMoveTable[12][64];
    Evaluate::PawnTable pawnTable;
    EvalHashEntry evalTable[EVAL_TABLE_SIZE];
    SearchStack stack[MAX_PLY + 12];
    int rootDepth = 0;
    int nmpMinPly = 0;
    int completedDepth = 0;
    Move bestMove;
    int bestScore = 0;

    SearchWorker(int id = 0);
    void clearHistory();
    void decayHistory();
    void prepareSearch();
    void reset();
    int evaluateCached(const Board& b);

    int getQuietHistory(const Move& move, int ply) const;
    int getCapHistory(const Move& move) const;
    void updateQuietHistory(const Move& move, int ply, int bonus);
    void updateCapHistory(const Move& move, int bonus);

    Move searchRoot(bool isMainThread);
    int negamax(int depth, int alpha, int beta, int ply, bool allowNull, Move excludedMove, Move prevMove, bool cutNode);
    int quiescence(int alpha, int beta, int ply);
    int scoreMove(const Move& move, int ply, const Move& ttMove, const Move& prevMove);
    void getSortedMoves(Movegen::MoveList& legalMoves, int ply, const Move& prevMove);
};

int getPieceValue(int pType);
bool isPseudoLegal(const Board& b, const Move& m);
bool isLegalMove(Board& b, const Move& m);

Move getBestMove(Board& board, const SearchLimits& limits = SearchLimits());
#ifdef SPSA_TUNE
void rebuildLMRTable();
#endif

}
}

#endif
