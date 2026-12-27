#ifndef EVALUATE_H
#define EVALUATE_H

#include "board.h"
#include "eval_params.h"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace Voraxis {
namespace Evaluate {

constexpr size_t PAWN_TABLE_SIZE = 16384;
static_assert((PAWN_TABLE_SIZE & (PAWN_TABLE_SIZE - 1)) == 0, "PAWN_TABLE_SIZE must be a power of 2");

struct PawnEntry {
    uint64_t key = 0ULL;
    int16_t mgScore = 0;
    int16_t egScore = 0;
    uint8_t semiOpenMask[2] = {0, 0};
    uint8_t valid = 0;
    uint8_t pad = 0;
    uint64_t passedBB[2] = {0ULL, 0ULL};
    uint64_t candidateBB[2] = {0ULL, 0ULL};
    uint64_t pawnAttacks[2] = {0ULL, 0ULL};
    uint64_t pawnAttacks2[2] = {0ULL, 0ULL};
};
static_assert(sizeof(PawnEntry) == 80, "PawnEntry must be 80 bytes");

struct PawnTable {
    std::unique_ptr<PawnEntry[]> entries;

    PawnTable();
    void clear();
    PawnEntry& probe(uint64_t pawnKey) {
        return entries[pawnKey & (PAWN_TABLE_SIZE - 1)];
    }
};

struct EvalTrace {
    int16_t material[5] = {};
    int16_t pst[6][64] = {};
    int8_t tempo = 0;

    int8_t isolated = 0;
    int8_t isolatedOpen = 0;
    int8_t doubled = 0;
    int8_t backward = 0;
    int8_t phalanx[8] = {};
    int8_t connected[8] = {};
    int8_t passed[8] = {};
    int8_t passedProtected[8] = {};
    int8_t candidatePassed[8] = {};

    int8_t passedFree[8] = {};
    int8_t passedBlockaded[8] = {};
    int16_t passedFriendlyKingDist = 0;
    int16_t passedEnemyKingDist = 0;
    int8_t passedRookBehindFriendly = 0;
    int8_t passedRookBehindEnemy = 0;
    int8_t passedUnstoppable = 0;

    int8_t knightMob[9] = {};
    int8_t bishopMob[14] = {};
    int8_t rookMob[15] = {};
    int8_t queenMob[28] = {};

    int8_t bishopPair = 0;
    int8_t badBishop = 0;
    int8_t knightOutpostSupported = 0;
    int8_t knightOutpostUnsupported = 0;
    int8_t bishopOutpostSupported = 0;
    int8_t rookOpen = 0;
    int8_t rookSemiOpen = 0;
    int8_t rookOn7th = 0;
    int8_t rookConnected = 0;
    int8_t rookTrapped = 0;

    int8_t kingShieldPawn = 0;
    int8_t kingOpenFile = 0;
    int8_t shelterRank[4] = {};
    int8_t stormUnblocked[8] = {};
    int8_t stormBlocked[8] = {};

    // Index 0 = White attacking Black's king, 1 = Black attacking White's king.
    int8_t kingAttackersCount[2] = {};
    int8_t kingAttackPieceCount[2][4] = {};
    int8_t kingWeakRing[2] = {};
    int8_t kingSafeChecks[2][4] = {};
    uint8_t hasAttackerQueen[2] = {};

    int8_t threatPawnMinor = 0;
    int8_t threatPawnRook = 0;
    int8_t threatPawnQueen = 0;
    int8_t threatMinorRook = 0;
    int8_t threatMinorQueen = 0;
    int8_t threatRookQueen = 0;
    int8_t threatHanging = 0;
    int8_t threatPawnPush = 0;

    int16_t space = 0;

    // Exact mop-up feature counts (cmd, kingProx, kbnCornerBonus) for White - Black.
    int16_t mopupCmd = 0;
    int16_t mopupProx = 0;

    int gamePhase = 0;
    int mgPhase = 0;
    int egPhase = 24;
    int scale = 128;

    // Category breakdowns (White-relative).
    int catMatPstMG = 0, catMatPstEG = 0;
    int catPawnsMG = 0, catPawnsEG = 0;
    int catPassedMG = 0, catPassedEG = 0;
    int catMobilityMG = 0, catMobilityEG = 0;
    int catPiecesMG = 0, catPiecesEG = 0;
    int catKingSafetyMG = 0;
    int catThreatsMG = 0, catThreatsEG = 0;
    int catSpaceMG = 0;
    int catTempoMG = 0, catTempoEG = 0;
    int catMopup = 0;
    int totalMG = 0, totalEG = 0;
    int finalScore = 0;
};

void init();
const EvalWeights& getDefaultWeights();

int evaluate(const Board& board);
int evaluate(const Board& board, PawnTable* pawnTable);
int evaluate(const Board& board, const EvalWeights& weights, PawnTable* pawnTable, EvalTrace* trace);
int evaluateFromTrace(const EvalTrace& trace, const EvalWeights& weights);
std::string formatEvalBreakdown(const Board& board);

} // namespace Evaluate
} // namespace Voraxis

#endif
