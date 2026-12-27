#ifndef EVAL_PARAMS_H
#define EVAL_PARAMS_H

#include <cstring>

namespace Voraxis {
namespace Evaluate {

namespace Defaults {

constexpr int MATERIAL_MG[5] = { 82, 337, 365, 477, 1025 };
constexpr int MATERIAL_EG[5] = { 94, 281, 297, 512,  936 };

constexpr int PST_MG[6][64] = {
    {
          0,   0,   0,   0,   0,   0,   0,   0,
         98, 134,  61,  95,  68, 126,  34, -11,
         -6,   7,  26,  31,  65,  56,  25, -20,
        -14,  13,   6,  21,  23,  12,  17, -23,
        -27,  -2,  -5,  12,  17,   6,  10, -25,
        -26,  -4,  -4, -10,   3,   3,  33, -12,
        -35,  -1, -20, -23, -15,  24,  38, -22,
          0,   0,   0,   0,   0,   0,   0,   0,
    },
    {
        -167, -89, -34, -49,  61, -97, -15, -107,
         -73, -41,  72,  36,  23,  62,   7,  -17,
         -47,  60,  37,  65,  84, 129,  73,   44,
          -9,  17,  19,  53,  37,  69,  18,   22,
         -13,   4,  16,  13,  28,  19,  21,   -8,
         -23,  -9,  12,  10,  19,  17,  25,  -16,
         -29, -53, -12,  -3,  -1,  18, -14,  -19,
        -105, -21, -58, -33, -17, -28, -19,  -23,
    },
    {
        -29,   4, -82, -37, -25, -42,   7,  -8,
        -26,  16, -18, -13,  30,  59,  18, -47,
        -16,  37,  43,  40,  35,  50,  37,  -2,
         -4,   5,  19,  50,  37,  37,   7,  -2,
         -6,  13,  13,  26,  34,  12,  10,   4,
          0,  15,  15,  15,  14,  27,  18,  10,
          4,  15,  16,   0,   7,  21,  33,   1,
        -33,  -3, -14, -21, -13, -12, -39, -21,
    },
    {
         32,  42,  32,  51,  63,   9,  31,  43,
         27,  32,  58,  62,  80,  67,  26,  44,
         -5,  19,  26,  36,  17,  45,  61,  16,
        -24, -11,   7,  26,  24,  35,  -8, -20,
        -36, -26, -12,  -1,   9,  -7,   6, -23,
        -45, -25, -16, -17,   3,   0,  -5, -33,
        -44, -16, -20,  -9,  -1,  11,  -6, -71,
        -19, -13,   1,  17,  16,   7, -37, -26,
    },
    {
        -28,   0,  29,  12,  59,  44,  43,  45,
        -24, -39,  -5,   1, -16,  57,  28,  54,
        -13, -17,   7,   8,  29,  56,  47,  57,
        -27, -27, -16, -16,  -1,  17,  -2,   1,
         -9, -26,  -9, -10,  -2,  -4,   3,  -3,
        -14,   2, -11,  -2,  -5,   2,  14,   5,
        -35,  -8,  11,   2,   8,  15,  -3,   1,
         -1, -18,  -9,  10, -15, -25, -48, -18,
    },
    {
        -65,  23,  16, -15, -56, -34,   2,  13,
         29,  -1, -20,  -7,  -8,  -4, -38, -29,
         -9,  24,   2, -16, -20,   6,  22, -22,
        -17, -20, -12, -27, -30, -25, -14, -36,
        -49,  -1, -27, -39, -46, -44, -33, -51,
        -14, -14, -22, -46, -44, -30, -15, -27,
          1,   7,  -8, -64, -43, -16,   9,   8,
        -15,  36,  12, -54,   8, -28,  24,  14,
    },
};

constexpr int PST_EG[6][64] = {
    {
          0,   0,   0,   0,   0,   0,   0,   0,
        178, 173, 158, 134, 147, 132, 165, 187,
         94, 100,  85,  67,  56,  53,  82,  84,
         32,  24,  13,   5,  -2,   4,  17,  17,
         13,   9,  -3,  -7,  -7,  -8,   3,  -1,
          4,   7,  -6,   1,   0,  -5,  -1,  -8,
         13,   8,   8,  10,  13,   0,   2,  -7,
          0,   0,   0,   0,   0,   0,   0,   0,
    },
    {
        -58, -38, -13, -28, -31, -27, -63, -99,
        -25,  -8, -25,  -2,  -9, -25, -24, -52,
        -24, -20,  10,   9,  -1,  -9, -19, -41,
        -17,   3,  22,  22,  22,  11,   8, -18,
        -18,  -6,  16,  25,  16,  17,   4, -18,
        -23,  -3,  -1,  15,  10,  -3, -20, -22,
        -42, -20, -10,  -5,  -2, -20, -23, -44,
        -29, -51, -23, -15, -22, -18, -50, -64,
    },
    {
        -14, -21, -11,  -8,  -7,  -9, -17, -24,
         -8,  -4,   7, -12,  -3, -13,  -4, -14,
          2,  -8,   0,  -1,  -2,   6,   0,   4,
         -3,   9,  12,   9,  14,  10,   3,   2,
         -6,   3,  13,  19,   7,  10,  -3,  -9,
        -12,  -3,   8,  10,  13,   3,  -7, -15,
        -14, -18,  -7,  -1,   4,  -9, -15, -27,
        -23,  -9, -23,  -5,  -9, -16,  -5, -17,
    },
    {
         13,  10,  18,  15,  12,  12,   8,   5,
         11,  13,  13,  11,  -3,   3,   8,   3,
          7,   7,   7,   5,   4,  -3,  -5,  -3,
          4,   3,  13,   1,   2,   1,  -1,   2,
          3,   5,   8,   4,  -5,  -6,  -8, -11,
         -4,   0,  -5,  -1,  -7, -12,  -8, -16,
         -6,  -6,   0,   2,  -9,  -9, -11,  -3,
         -9,   2,   3,  -1,  -5, -13,   4, -20,
    },
    {
         -9,  22,  22,  27,  27,  19,  10,  20,
        -17,  20,  32,  41,  58,  25,  30,   0,
        -20,   6,   9,  49,  47,  35,  19,   9,
          3,  22,  24,  45,  57,  40,  57,  36,
        -18,  28,  19,  47,  31,  34,  39,  18,
        -16, -27,  15,   6,   9,  17,  10,   5,
        -22, -23, -30, -16, -16, -23, -36, -32,
        -33, -28, -22, -43,  -5, -32, -20, -41,
    },
    {
        -74, -35, -18, -18, -11,  15,   4, -17,
        -12,  17,  14,  17,  17,  38,  23,  11,
         10,  17,  23,  15,  20,  45,  44,  13,
         -8,  22,  24,  27,  26,  33,  26,   3,
        -18,  -4,  21,  24,  27,  23,   9, -11,
        -19,  -3,  11,  21,  23,  16,   7,  -9,
        -27, -11,   4,  13,  14,   4,  -5, -17,
        -53, -34, -21, -11, -28, -14, -24, -43,
    },
};

constexpr int TEMPO_MG = 0;
constexpr int TEMPO_EG = 0;

constexpr int ISOLATED_MG = -12;
constexpr int ISOLATED_EG = -18;
constexpr int ISOLATED_OPEN_MG = 0;
constexpr int ISOLATED_OPEN_EG = 0;
constexpr int DOUBLED_MG = -10;
constexpr int DOUBLED_EG = -15;
constexpr int BACKWARD_MG = 0;
constexpr int BACKWARD_EG = 0;

constexpr int PHALANX_MG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int PHALANX_EG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int CONNECTED_MG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int CONNECTED_EG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

constexpr int PASSED_MG[8] = { 0, 5, 10, 20, 35, 60, 100, 0 };
constexpr int PASSED_EG[8] = { 0, 10, 20, 35, 60, 100, 160, 0 };
constexpr int PASSED_PROTECTED_MG[8] = { 0, 15, 15, 15, 15, 15, 15, 0 };
constexpr int PASSED_PROTECTED_EG[8] = { 0, 25, 25, 25, 25, 25, 25, 0 };
constexpr int CANDIDATE_PASSED_MG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int CANDIDATE_PASSED_EG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

constexpr int PASSED_FREE_MG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int PASSED_FREE_EG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int PASSED_BLOCKADED_MG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int PASSED_BLOCKADED_EG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int PASSED_FRIENDLY_KING_DIST_EG = 0;
constexpr int PASSED_ENEMY_KING_DIST_EG = 0;
constexpr int PASSED_ROOK_BEHIND_FRIENDLY_MG = 0;
constexpr int PASSED_ROOK_BEHIND_FRIENDLY_EG = 0;
constexpr int PASSED_ROOK_BEHIND_ENEMY_MG = 0;
constexpr int PASSED_ROOK_BEHIND_ENEMY_EG = 0;
constexpr int PASSED_UNSTOPPABLE_EG = 0;

constexpr int KNIGHT_MOB_MG[9]  = { -16, -12, -8, -4, 0, 4, 8, 12, 16 };
constexpr int KNIGHT_MOB_EG[9]  = { -16, -12, -8, -4, 0, 4, 8, 12, 16 };
constexpr int BISHOP_MOB_MG[14] = { -21, -18, -15, -12, -9, -6, -3, 0, 3, 6, 9, 12, 15, 18 };
constexpr int BISHOP_MOB_EG[14] = { -21, -18, -15, -12, -9, -6, -3, 0, 3, 6, 9, 12, 15, 18 };
constexpr int ROOK_MOB_MG[15]   = { -14, -12, -10, -8, -6, -4, -2, 0, 2, 4, 6, 8, 10, 12, 14 };
constexpr int ROOK_MOB_EG[15]   = { -21, -18, -15, -12, -9, -6, -3, 0, 3, 6, 9, 12, 15, 18, 21 };
constexpr int QUEEN_MOB_MG[28]  = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
constexpr int QUEEN_MOB_EG[28]  = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

constexpr int BISHOP_PAIR_MG = 30;
constexpr int BISHOP_PAIR_EG = 40;
constexpr int BAD_BISHOP_MG = 0;
constexpr int BAD_BISHOP_EG = 0;
constexpr int KNIGHT_OUTPOST_SUPP_MG = 20;
constexpr int KNIGHT_OUTPOST_SUPP_EG = 15;
constexpr int KNIGHT_OUTPOST_UNSUPP_MG = 0;
constexpr int KNIGHT_OUTPOST_UNSUPP_EG = 0;
constexpr int BISHOP_OUTPOST_SUPP_MG = 0;
constexpr int BISHOP_OUTPOST_SUPP_EG = 0;
constexpr int ROOK_OPEN_MG = 20;
constexpr int ROOK_OPEN_EG = 25;
constexpr int ROOK_SEMI_OPEN_MG = 10;
constexpr int ROOK_SEMI_OPEN_EG = 15;
constexpr int ROOK_ON_7TH_MG = 25;
constexpr int ROOK_ON_7TH_EG = 35;
constexpr int ROOK_CONNECTED_MG = 0;
constexpr int ROOK_CONNECTED_EG = 0;
constexpr int ROOK_TRAPPED_MG = 0;
constexpr int ROOK_TRAPPED_EG = 0;

constexpr int KING_SHIELD_PAWN_MG = 15;
constexpr int KING_OPEN_FILE_MG = -15;
constexpr int SHELTER_RANK_MG[4] = { 0, 0, 0, 0 };
constexpr int STORM_UNBLOCKED_MG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
constexpr int STORM_BLOCKED_MG[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

constexpr int KING_ATTACK_WEIGHT[4] = { 2, 2, 3, 5 };
constexpr int KING_WEAK_RING_WEIGHT = 1;
constexpr int KING_SAFE_CHECK_WEIGHT[4] = { 1, 1, 2, 3 };
constexpr int KING_QUEENLESS_DISCOUNT = 50;
constexpr int KING_DANGER_DIV = 100;
constexpr int KING_MAX_DANGER = 0;

constexpr int THREAT_PAWN_MINOR_MG = 0;
constexpr int THREAT_PAWN_MINOR_EG = 0;
constexpr int THREAT_PAWN_ROOK_MG = 0;
constexpr int THREAT_PAWN_ROOK_EG = 0;
constexpr int THREAT_PAWN_QUEEN_MG = 0;
constexpr int THREAT_PAWN_QUEEN_EG = 0;
constexpr int THREAT_MINOR_ROOK_MG = 0;
constexpr int THREAT_MINOR_ROOK_EG = 0;
constexpr int THREAT_MINOR_QUEEN_MG = 0;
constexpr int THREAT_MINOR_QUEEN_EG = 0;
constexpr int THREAT_ROOK_QUEEN_MG = 0;
constexpr int THREAT_ROOK_QUEEN_EG = 0;
constexpr int THREAT_HANGING_MG = 0;
constexpr int THREAT_HANGING_EG = 0;
constexpr int THREAT_PAWN_PUSH_MG = 0;
constexpr int THREAT_PAWN_PUSH_EG = 0;

constexpr int SPACE_MG = 0;

constexpr int SCALE_OCB_PURE = 64;
constexpr int SCALE_OCB_ROOKS = 96;
constexpr int SCALE_KR_VS_KMINOR = 96;
constexpr int MOPUP_CMD_WEIGHT = 10;
constexpr int MOPUP_PROX_WEIGHT = 4;

} // namespace Defaults

struct EvalWeights {
    int materialMG[5];
    int materialEG[5];
    int pstMG[6][64];
    int pstEG[6][64];

    int tempoMG;
    int tempoEG;

    int isolatedMG;
    int isolatedEG;
    int isolatedOpenMG;
    int isolatedOpenEG;
    int doubledMG;
    int doubledEG;
    int backwardMG;
    int backwardEG;
    int phalanxMG[8];
    int phalanxEG[8];
    int connectedMG[8];
    int connectedEG[8];
    int passedMG[8];
    int passedEG[8];
    int passedProtectedMG[8];
    int passedProtectedEG[8];
    int candidatePassedMG[8];
    int candidatePassedEG[8];

    int passedFreeMG[8];
    int passedFreeEG[8];
    int passedBlockadedMG[8];
    int passedBlockadedEG[8];
    int passedFriendlyKingDistEG;
    int passedEnemyKingDistEG;
    int passedRookBehindFriendlyMG;
    int passedRookBehindFriendlyEG;
    int passedRookBehindEnemyMG;
    int passedRookBehindEnemyEG;
    int passedUnstoppableEG;

    int knightMobMG[9];
    int knightMobEG[9];
    int bishopMobMG[14];
    int bishopMobEG[14];
    int rookMobMG[15];
    int rookMobEG[15];
    int queenMobMG[28];
    int queenMobEG[28];

    int bishopPairMG;
    int bishopPairEG;
    int badBishopMG;
    int badBishopEG;
    int knightOutpostSupportedMG;
    int knightOutpostSupportedEG;
    int knightOutpostUnsupportedMG;
    int knightOutpostUnsupportedEG;
    int bishopOutpostSupportedMG;
    int bishopOutpostSupportedEG;
    int rookOpenMG;
    int rookOpenEG;
    int rookSemiOpenMG;
    int rookSemiOpenEG;
    int rookOn7thMG;
    int rookOn7thEG;
    int rookConnectedMG;
    int rookConnectedEG;
    int rookTrappedMG;
    int rookTrappedEG;

    int kingShieldPawnMG;
    int kingOpenFileMG;
    int shelterRankMG[4];
    int stormUnblockedMG[8];
    int stormBlockedMG[8];

    int kingAttackWeight[4];
    int kingWeakRingWeight;
    int kingSafeCheckWeight[4];
    int kingQueenlessDiscount;
    int kingDangerDiv;
    int kingMaxDanger;

    int threatPawnMinorMG;
    int threatPawnMinorEG;
    int threatPawnRookMG;
    int threatPawnRookEG;
    int threatPawnQueenMG;
    int threatPawnQueenEG;
    int threatMinorRookMG;
    int threatMinorRookEG;
    int threatMinorQueenMG;
    int threatMinorQueenEG;
    int threatRookQueenMG;
    int threatRookQueenEG;
    int threatHangingMG;
    int threatHangingEG;
    int threatPawnPushMG;
    int threatPawnPushEG;

    int spaceMG;

    int scaleOCBPure;
    int scaleOCBRooks;
    int scaleKRvKMinor;
    int mopupCmdWeight;
    int mopupProxWeight;

    void loadDefaults() {
        std::memcpy(materialMG, Defaults::MATERIAL_MG, sizeof(materialMG));
        std::memcpy(materialEG, Defaults::MATERIAL_EG, sizeof(materialEG));
        std::memcpy(pstMG, Defaults::PST_MG, sizeof(pstMG));
        std::memcpy(pstEG, Defaults::PST_EG, sizeof(pstEG));

        tempoMG = Defaults::TEMPO_MG;
        tempoEG = Defaults::TEMPO_EG;

        isolatedMG = Defaults::ISOLATED_MG;
        isolatedEG = Defaults::ISOLATED_EG;
        isolatedOpenMG = Defaults::ISOLATED_OPEN_MG;
        isolatedOpenEG = Defaults::ISOLATED_OPEN_EG;
        doubledMG = Defaults::DOUBLED_MG;
        doubledEG = Defaults::DOUBLED_EG;
        backwardMG = Defaults::BACKWARD_MG;
        backwardEG = Defaults::BACKWARD_EG;
        std::memcpy(phalanxMG, Defaults::PHALANX_MG, sizeof(phalanxMG));
        std::memcpy(phalanxEG, Defaults::PHALANX_EG, sizeof(phalanxEG));
        std::memcpy(connectedMG, Defaults::CONNECTED_MG, sizeof(connectedMG));
        std::memcpy(connectedEG, Defaults::CONNECTED_EG, sizeof(connectedEG));
        std::memcpy(passedMG, Defaults::PASSED_MG, sizeof(passedMG));
        std::memcpy(passedEG, Defaults::PASSED_EG, sizeof(passedEG));
        std::memcpy(passedProtectedMG, Defaults::PASSED_PROTECTED_MG, sizeof(passedProtectedMG));
        std::memcpy(passedProtectedEG, Defaults::PASSED_PROTECTED_EG, sizeof(passedProtectedEG));
        std::memcpy(candidatePassedMG, Defaults::CANDIDATE_PASSED_MG, sizeof(candidatePassedMG));
        std::memcpy(candidatePassedEG, Defaults::CANDIDATE_PASSED_EG, sizeof(candidatePassedEG));

        std::memcpy(passedFreeMG, Defaults::PASSED_FREE_MG, sizeof(passedFreeMG));
        std::memcpy(passedFreeEG, Defaults::PASSED_FREE_EG, sizeof(passedFreeEG));
        std::memcpy(passedBlockadedMG, Defaults::PASSED_BLOCKADED_MG, sizeof(passedBlockadedMG));
        std::memcpy(passedBlockadedEG, Defaults::PASSED_BLOCKADED_EG, sizeof(passedBlockadedEG));
        passedFriendlyKingDistEG = Defaults::PASSED_FRIENDLY_KING_DIST_EG;
        passedEnemyKingDistEG = Defaults::PASSED_ENEMY_KING_DIST_EG;
        passedRookBehindFriendlyMG = Defaults::PASSED_ROOK_BEHIND_FRIENDLY_MG;
        passedRookBehindFriendlyEG = Defaults::PASSED_ROOK_BEHIND_FRIENDLY_EG;
        passedRookBehindEnemyMG = Defaults::PASSED_ROOK_BEHIND_ENEMY_MG;
        passedRookBehindEnemyEG = Defaults::PASSED_ROOK_BEHIND_ENEMY_EG;
        passedUnstoppableEG = Defaults::PASSED_UNSTOPPABLE_EG;

        std::memcpy(knightMobMG, Defaults::KNIGHT_MOB_MG, sizeof(knightMobMG));
        std::memcpy(knightMobEG, Defaults::KNIGHT_MOB_EG, sizeof(knightMobEG));
        std::memcpy(bishopMobMG, Defaults::BISHOP_MOB_MG, sizeof(bishopMobMG));
        std::memcpy(bishopMobEG, Defaults::BISHOP_MOB_EG, sizeof(bishopMobEG));
        std::memcpy(rookMobMG, Defaults::ROOK_MOB_MG, sizeof(rookMobMG));
        std::memcpy(rookMobEG, Defaults::ROOK_MOB_EG, sizeof(rookMobEG));
        std::memcpy(queenMobMG, Defaults::QUEEN_MOB_MG, sizeof(queenMobMG));
        std::memcpy(queenMobEG, Defaults::QUEEN_MOB_EG, sizeof(queenMobEG));

        bishopPairMG = Defaults::BISHOP_PAIR_MG;
        bishopPairEG = Defaults::BISHOP_PAIR_EG;
        badBishopMG = Defaults::BAD_BISHOP_MG;
        badBishopEG = Defaults::BAD_BISHOP_EG;
        knightOutpostSupportedMG = Defaults::KNIGHT_OUTPOST_SUPP_MG;
        knightOutpostSupportedEG = Defaults::KNIGHT_OUTPOST_SUPP_EG;
        knightOutpostUnsupportedMG = Defaults::KNIGHT_OUTPOST_UNSUPP_MG;
        knightOutpostUnsupportedEG = Defaults::KNIGHT_OUTPOST_UNSUPP_EG;
        bishopOutpostSupportedMG = Defaults::BISHOP_OUTPOST_SUPP_MG;
        bishopOutpostSupportedEG = Defaults::BISHOP_OUTPOST_SUPP_EG;
        rookOpenMG = Defaults::ROOK_OPEN_MG;
        rookOpenEG = Defaults::ROOK_OPEN_EG;
        rookSemiOpenMG = Defaults::ROOK_SEMI_OPEN_MG;
        rookSemiOpenEG = Defaults::ROOK_SEMI_OPEN_EG;
        rookOn7thMG = Defaults::ROOK_ON_7TH_MG;
        rookOn7thEG = Defaults::ROOK_ON_7TH_EG;
        rookConnectedMG = Defaults::ROOK_CONNECTED_MG;
        rookConnectedEG = Defaults::ROOK_CONNECTED_EG;
        rookTrappedMG = Defaults::ROOK_TRAPPED_MG;
        rookTrappedEG = Defaults::ROOK_TRAPPED_EG;

        kingShieldPawnMG = Defaults::KING_SHIELD_PAWN_MG;
        kingOpenFileMG = Defaults::KING_OPEN_FILE_MG;
        std::memcpy(shelterRankMG, Defaults::SHELTER_RANK_MG, sizeof(shelterRankMG));
        std::memcpy(stormUnblockedMG, Defaults::STORM_UNBLOCKED_MG, sizeof(stormUnblockedMG));
        std::memcpy(stormBlockedMG, Defaults::STORM_BLOCKED_MG, sizeof(stormBlockedMG));

        std::memcpy(kingAttackWeight, Defaults::KING_ATTACK_WEIGHT, sizeof(kingAttackWeight));
        kingWeakRingWeight = Defaults::KING_WEAK_RING_WEIGHT;
        std::memcpy(kingSafeCheckWeight, Defaults::KING_SAFE_CHECK_WEIGHT, sizeof(kingSafeCheckWeight));
        kingQueenlessDiscount = Defaults::KING_QUEENLESS_DISCOUNT;
        kingDangerDiv = Defaults::KING_DANGER_DIV;
        kingMaxDanger = Defaults::KING_MAX_DANGER;

        threatPawnMinorMG = Defaults::THREAT_PAWN_MINOR_MG;
        threatPawnMinorEG = Defaults::THREAT_PAWN_MINOR_EG;
        threatPawnRookMG = Defaults::THREAT_PAWN_ROOK_MG;
        threatPawnRookEG = Defaults::THREAT_PAWN_ROOK_EG;
        threatPawnQueenMG = Defaults::THREAT_PAWN_QUEEN_MG;
        threatPawnQueenEG = Defaults::THREAT_PAWN_QUEEN_EG;
        threatMinorRookMG = Defaults::THREAT_MINOR_ROOK_MG;
        threatMinorRookEG = Defaults::THREAT_MINOR_ROOK_EG;
        threatMinorQueenMG = Defaults::THREAT_MINOR_QUEEN_MG;
        threatMinorQueenEG = Defaults::THREAT_MINOR_QUEEN_EG;
        threatRookQueenMG = Defaults::THREAT_ROOK_QUEEN_MG;
        threatRookQueenEG = Defaults::THREAT_ROOK_QUEEN_EG;
        threatHangingMG = Defaults::THREAT_HANGING_MG;
        threatHangingEG = Defaults::THREAT_HANGING_EG;
        threatPawnPushMG = Defaults::THREAT_PAWN_PUSH_MG;
        threatPawnPushEG = Defaults::THREAT_PAWN_PUSH_EG;

        spaceMG = Defaults::SPACE_MG;

        scaleOCBPure = Defaults::SCALE_OCB_PURE;
        scaleOCBRooks = Defaults::SCALE_OCB_ROOKS;
        scaleKRvKMinor = Defaults::SCALE_KR_VS_KMINOR;
        mopupCmdWeight = Defaults::MOPUP_CMD_WEIGHT;
        mopupProxWeight = Defaults::MOPUP_PROX_WEIGHT;
    }
};

// Flat linear parameter indexing for offline Texel tuning (tools/tuner.cpp).
enum LinearParamOffset : int {
    LP_MATERIAL_MG = 0,
    LP_MATERIAL_EG = LP_MATERIAL_MG + 5,
    LP_PST_MG = LP_MATERIAL_EG + 5,
    LP_PST_EG = LP_PST_MG + 6 * 64,
    LP_TEMPO_MG = LP_PST_EG + 6 * 64,
    LP_TEMPO_EG,
    LP_ISOLATED_MG,
    LP_ISOLATED_EG,
    LP_ISOLATED_OPEN_MG,
    LP_ISOLATED_OPEN_EG,
    LP_DOUBLED_MG,
    LP_DOUBLED_EG,
    LP_BACKWARD_MG,
    LP_BACKWARD_EG,
    LP_PHALANX_MG,
    LP_PHALANX_EG = LP_PHALANX_MG + 8,
    LP_CONNECTED_MG = LP_PHALANX_EG + 8,
    LP_CONNECTED_EG = LP_CONNECTED_MG + 8,
    LP_PASSED_MG = LP_CONNECTED_EG + 8,
    LP_PASSED_EG = LP_PASSED_MG + 8,
    LP_PASSED_PROTECTED_MG = LP_PASSED_EG + 8,
    LP_PASSED_PROTECTED_EG = LP_PASSED_PROTECTED_MG + 8,
    LP_CANDIDATE_PASSED_MG = LP_PASSED_PROTECTED_EG + 8,
    LP_CANDIDATE_PASSED_EG = LP_CANDIDATE_PASSED_MG + 8,
    LP_PASSED_FREE_MG = LP_CANDIDATE_PASSED_EG + 8,
    LP_PASSED_FREE_EG = LP_PASSED_FREE_MG + 8,
    LP_PASSED_BLOCKADED_MG = LP_PASSED_FREE_EG + 8,
    LP_PASSED_BLOCKADED_EG = LP_PASSED_BLOCKADED_MG + 8,
    LP_PASSED_FRIENDLY_KING_DIST_EG = LP_PASSED_BLOCKADED_EG + 8,
    LP_PASSED_ENEMY_KING_DIST_EG,
    LP_PASSED_ROOK_BEHIND_FRIENDLY_MG,
    LP_PASSED_ROOK_BEHIND_FRIENDLY_EG,
    LP_PASSED_ROOK_BEHIND_ENEMY_MG,
    LP_PASSED_ROOK_BEHIND_ENEMY_EG,
    LP_PASSED_UNSTOPPABLE_EG,
    LP_KNIGHT_MOB_MG,
    LP_KNIGHT_MOB_EG = LP_KNIGHT_MOB_MG + 9,
    LP_BISHOP_MOB_MG = LP_KNIGHT_MOB_EG + 9,
    LP_BISHOP_MOB_EG = LP_BISHOP_MOB_MG + 14,
    LP_ROOK_MOB_MG = LP_BISHOP_MOB_EG + 14,
    LP_ROOK_MOB_EG = LP_ROOK_MOB_MG + 15,
    LP_QUEEN_MOB_MG = LP_ROOK_MOB_EG + 15,
    LP_QUEEN_MOB_EG = LP_QUEEN_MOB_MG + 28,
    LP_BISHOP_PAIR_MG = LP_QUEEN_MOB_EG + 28,
    LP_BISHOP_PAIR_EG,
    LP_BAD_BISHOP_MG,
    LP_BAD_BISHOP_EG,
    LP_KNIGHT_OUTPOST_SUPP_MG,
    LP_KNIGHT_OUTPOST_SUPP_EG,
    LP_KNIGHT_OUTPOST_UNSUPP_MG,
    LP_KNIGHT_OUTPOST_UNSUPP_EG,
    LP_BISHOP_OUTPOST_SUPP_MG,
    LP_BISHOP_OUTPOST_SUPP_EG,
    LP_ROOK_OPEN_MG,
    LP_ROOK_OPEN_EG,
    LP_ROOK_SEMI_OPEN_MG,
    LP_ROOK_SEMI_OPEN_EG,
    LP_ROOK_ON_7TH_MG,
    LP_ROOK_ON_7TH_EG,
    LP_ROOK_CONNECTED_MG,
    LP_ROOK_CONNECTED_EG,
    LP_ROOK_TRAPPED_MG,
    LP_ROOK_TRAPPED_EG,
    LP_KING_SHIELD_PAWN_MG,
    LP_KING_OPEN_FILE_MG,
    LP_SHELTER_RANK_MG,
    LP_STORM_UNBLOCKED_MG = LP_SHELTER_RANK_MG + 4,
    LP_STORM_BLOCKED_MG = LP_STORM_UNBLOCKED_MG + 8,
    LP_THREAT_PAWN_MINOR_MG = LP_STORM_BLOCKED_MG + 8,
    LP_THREAT_PAWN_MINOR_EG,
    LP_THREAT_PAWN_ROOK_MG,
    LP_THREAT_PAWN_ROOK_EG,
    LP_THREAT_PAWN_QUEEN_MG,
    LP_THREAT_PAWN_QUEEN_EG,
    LP_THREAT_MINOR_ROOK_MG,
    LP_THREAT_MINOR_ROOK_EG,
    LP_THREAT_MINOR_QUEEN_MG,
    LP_THREAT_MINOR_QUEEN_EG,
    LP_THREAT_ROOK_QUEEN_MG,
    LP_THREAT_ROOK_QUEEN_EG,
    LP_THREAT_HANGING_MG,
    LP_THREAT_HANGING_EG,
    LP_THREAT_PAWN_PUSH_MG,
    LP_THREAT_PAWN_PUSH_EG,
    LP_SPACE_MG,
    NUM_LINEAR_PARAMS
};

} // namespace Evaluate
} // namespace Voraxis

#endif
