#ifndef EVAL_PARAMS_H
#define EVAL_PARAMS_H

#include <cstring>

namespace Voraxis {
namespace Evaluate {

namespace Defaults {

constexpr int MATERIAL_MG[5] = { 68, 315, 358, 446, 1041 };
constexpr int MATERIAL_EG[5] = { 110, 302, 317, 527, 959 };

constexpr int PST_MG[6][64] = {
    {
           0,    0,    0,    0,    0,    0,    0,    0,
          57,   92,   23,   55,   30,   84,    4,    2,
          -1,    0,   -1,   12,   29,   20,    3,    5,
           4,   -5,   -2,    9,    4,   -9,    0,    3,
         -13,  -10,    4,   -1,    1,   -9,   -2,   -9,
         -11,  -12,   -7,    0,   16,   -3,   28,    2,
         -19,   -9,  -11,    0,  -15,   13,   21,   -7,
           0,    0,    0,    0,    0,    0,    0,    0,
    },
    {
        -124,  -48,   -3,  -13,   23,  -56,    0,  -66,
         -34,   -9,   32,    5,    1,   23,   -1,    2,
         -12,   21,    8,   28,   44,   87,   33,   10,
           1,    5,    0,   20,   13,   32,    5,    0,
          -1,    2,   12,   -1,   12,    9,   -3,   -9,
         -20,    4,   -1,    2,   11,    2,    2,  -11,
           0,  -16,   -2,   10,    2,   -2,   -1,    0,
         -63,  -16,  -20,   -4,    2,    2,  -23,    0,
    },
    {
          -1,    0,  -42,   -5,    0,   -8,    0,    0,
         -11,   -4,    2,    2,    0,   21,   -2,  -12,
           3,    4,    8,    5,    3,   15,    7,    3,
          -1,    0,    1,   15,    8,    5,   -1,   -5,
          -4,    4,    0,   13,   13,    6,   -4,    5,
          10,   10,    7,    1,   -4,   -1,    9,   -1,
          -1,   -2,    3,   -4,    0,    1,   11,    2,
          -2,    5,  -14,   -5,   -4,  -22,   -6,    0,
    },
    {
           5,    8,    5,   15,   25,    2,    2,    9,
           3,   16,   23,   24,   40,   29,   -1,    8,
           3,    2,    9,    8,    6,   11,   23,    1,
           0,    3,    6,    7,    3,    8,   -1,    0,
          -3,    1,    3,   -3,    2,    3,   -2,    5,
         -13,   -8,   -7,  -12,   -8,    1,    2,   -3,
         -11,   -6,   -8,   -8,   -1,    2,   -2,  -32,
         -15,   -3,   -3,    9,    6,  -13,  -26,   -6,
    },
    {
          -1,    0,    2,    1,   21,   10,    9,   10,
         -11,  -15,    4,    1,    1,   21,    7,   16,
           2,   -3,    4,    5,    9,   21,   13,   22,
           1,   -2,    4,   -3,    3,    6,   -1,    4,
         -17,   -3,   -5,    0,    7,    9,    0,    0,
          -6,   -3,   -4,   -6,   -2,   10,   11,    2,
          -5,   -7,    7,    1,    6,    1,   -5,   -1,
          -8,   -8,  -12,   -3,   -2,   -2,  -12,    0,
    },
    {
         -26,    0,    0,    0,  -18,   -3,    0,    0,
           1,    0,    0,    1,    0,    0,   -5,    0,
           0,    1,    0,    0,    0,    1,    1,    2,
           0,    0,    0,   -1,   -2,    1,    2,   -4,
         -13,    1,   -2,   -6,  -10,  -10,   -4,  -15,
          -1,    0,    0,  -13,   -9,   -4,    0,   -4,
          -4,   -3,    2,  -27,  -18,  -13,   -1,    6,
           0,   23,   18,  -23,   -1,   -5,   28,   13,
    },
};

constexpr int PST_EG[6][64] = {
    {
           0,    0,    0,    0,    0,    0,    0,    0,
         135,  130,  116,   93,  105,   90,  122,  144,
          53,   59,   45,   35,   22,   19,   42,   45,
          12,    7,    9,    8,   -4,    3,   14,    5,
           0,    0,  -14,   -7,   -4,   -6,   -1,   -6,
          -4,    0,   -4,   -6,   -4,    4,   -1,  -10,
           4,    7,   15,    1,    2,    0,   -4,   -2,
           0,    0,    0,    0,    0,    0,    0,    0,
    },
    {
         -21,   -5,   -1,    0,   -2,   -1,  -24,  -58,
          -2,    1,   -1,    1,    0,   -3,   -2,  -16,
          -1,   -4,    5,   11,    0,   -3,   -2,   -7,
           1,    3,   -1,   10,    9,    5,    2,    0,
           3,   -2,    2,    7,    4,    2,   -2,    0,
          -6,    4,    1,    7,    3,   -6,   -8,   -5,
          -8,    2,   -3,   -7,   -5,    0,    0,   -9,
          -1,  -15,   -1,   -2,    0,    1,  -15,  -25,
    },
    {
           0,    0,    1,    0,   -1,   -3,    0,    0,
          -4,    3,    2,   -1,   -3,   -2,   -1,   -4,
           2,    0,    0,   -3,   -4,    6,   -1,   -2,
           1,   10,    8,   -1,   10,   -9,    2,   -2,
          -1,    5,    7,   11,    4,    4,   -3,    0,
           0,    4,    5,    2,   18,  -12,    1,   -2,
           0,    2,    0,   -4,    1,   -1,   -2,    0,
           2,    0,   -7,   -8,   -4,  -14,   -1,    0,
    },
    {
           6,   -1,    5,    1,    3,    2,    4,    9,
           9,   11,   -1,    3,   -2,    6,    0,   -3,
           2,    3,    9,    8,    4,    3,    3,    3,
           6,    9,   13,    4,    1,    4,    1,   -4,
           0,   -3,   10,    1,   -1,    6,   -2,    2,
          -3,    4,   -2,   -7,   -6,   -4,    2,    0,
          -5,  -10,   -3,  -12,  -13,   -7,   -2,   -4,
         -14,   -2,   -4,   -1,  -12,    1,    2,  -26,
    },
    {
          -1,    0,    2,    1,    1,    2,    1,   -1,
          -2,    0,    3,    7,   20,    3,    3,   -2,
          -1,   -1,    2,   14,   13,    6,    1,    1,
          -1,   -3,    1,   10,   20,    9,   20,    5,
           4,    2,    0,   12,    5,    5,    6,    3,
           0,   -1,   -5,   -2,    2,    4,    2,    0,
          -1,   -3,   -6,   -6,   -2,    0,   -5,   -2,
          -5,   -5,   -5,  -10,   -3,   -3,    0,   -7,
    },
    {
         -34,   -3,    0,    0,    0,    0,    0,    0,
          -1,    1,    0,    3,    1,    6,    5,    2,
           1,    4,    0,    2,    4,   12,   12,    3,
           1,    3,    2,    1,    3,   10,   11,   -4,
          -1,    1,    0,    5,    8,   11,    4,   -1,
          -2,    0,    2,    3,    4,    0,   -5,   -4,
          -2,   -4,   -2,   -5,   -4,   -4,   -2,  -10,
         -16,   -3,    7,  -14,  -22,  -19,  -23,  -13,
    },
};

constexpr int TEMPO_MG = 16;
constexpr int TEMPO_EG = 8;

constexpr int ISOLATED_MG = -12;
constexpr int ISOLATED_EG = -9;
constexpr int ISOLATED_OPEN_MG = 0;
constexpr int ISOLATED_OPEN_EG = -2;
constexpr int DOUBLED_MG = -5;
constexpr int DOUBLED_EG = -20;
constexpr int BACKWARD_MG = -6;
constexpr int BACKWARD_EG = -4;

constexpr int PHALANX_MG[8] = { 0, 7, 1, 8, 7, 2, 0, 0 };
constexpr int PHALANX_EG[8] = { 0, -4, -5, 2, 20, 8, 0, 0 };
constexpr int CONNECTED_MG[8] = { 0, 0, 8, 7, 11, 23, 2, 0 };
constexpr int CONNECTED_EG[8] = { 0, 0, 2, -10, -1, 22, 0, 0 };

constexpr int PASSED_MG[8] = { 0, 7, -2, 9, 24, 54, 63, 0 };
constexpr int PASSED_EG[8] = { 0, 7, -1, 30, 56, 83, 121, 0 };
constexpr int PASSED_PROTECTED_MG[8] = { 0, 15, 14, -5, 22, 11, 2, 0 };
constexpr int PASSED_PROTECTED_EG[8] = { 0, 25, 5, 8, 8, 11, 0, 0 };
constexpr int CANDIDATE_PASSED_MG[8] = { 0, -4, 1, 5, 4, 0, 0, 0 };
constexpr int CANDIDATE_PASSED_EG[8] = { 0, -2, 0, 9, 10, 2, 0, 0 };

constexpr int PASSED_FREE_MG[8] = { 0, 2, 6, -9, -5, 19, 9, 0 };
constexpr int PASSED_FREE_EG[8] = { 0, 8, 2, 11, 24, 35, 22, 0 };
constexpr int PASSED_BLOCKADED_MG[8] = { 0, 1, -8, -3, -1, 12, -6, 0 };
constexpr int PASSED_BLOCKADED_EG[8] = { 0, 1, -13, -2, -18, -7, -22, 0 };
constexpr int PASSED_FRIENDLY_KING_DIST_EG = -4;
constexpr int PASSED_ENEMY_KING_DIST_EG = 6;
constexpr int PASSED_ROOK_BEHIND_FRIENDLY_MG = 1;
constexpr int PASSED_ROOK_BEHIND_FRIENDLY_EG = 0;
constexpr int PASSED_ROOK_BEHIND_ENEMY_MG = -9;
constexpr int PASSED_ROOK_BEHIND_ENEMY_EG = -27;
constexpr int PASSED_UNSTOPPABLE_EG = 29;

constexpr int KNIGHT_MOB_MG[9] = { -15, -16, -6, -6, 1, 6, 8, 7, 9 };
constexpr int KNIGHT_MOB_EG[9] = { -17, -8, -10, -2, 2, 9, 18, 12, 3 };
constexpr int BISHOP_MOB_MG[14] = { -23, -15, -2, -1, -1, -4, 8, 7, 1, 6, 0, 2, 1, -1 };
constexpr int BISHOP_MOB_EG[14] = { -24, -13, -12, -7, 1, 14, 9, 9, 20, 8, 9, 2, 3, -4 };
constexpr int ROOK_MOB_MG[15] = { -30, -19, -13, -10, -7, 0, -1, 2, 4, 18, 18, 20, 8, 5, 6 };
constexpr int ROOK_MOB_EG[15] = { -19, -14, -23, -12, -5, -5, 3, 6, 14, 7, 11, 18, 10, 12, 13 };
constexpr int QUEEN_MOB_MG[28] = {
     -5, -16, -11,  -5,  -8,  -3,  -2,   3,   0,   4,   3,  10,   7,   7,
     10,   4,   5,  -2,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0
};
constexpr int QUEEN_MOB_EG[28] = {
     -1,  -8,  -7,  -6,  -4,  -8,   2,  -2,   4,   1,   7,   7,   7,   6,
      6,   4,   4,  -5,  -1,  -1,   1,  -1,   0,   1,   1,   0,   0,   0
};

constexpr int BISHOP_PAIR_MG = 34;
constexpr int BISHOP_PAIR_EG = 22;
constexpr int BAD_BISHOP_MG = -7;
constexpr int BAD_BISHOP_EG = 0;
constexpr int KNIGHT_OUTPOST_SUPP_MG = 25;
constexpr int KNIGHT_OUTPOST_SUPP_EG = 10;
constexpr int KNIGHT_OUTPOST_UNSUPP_MG = 12;
constexpr int KNIGHT_OUTPOST_UNSUPP_EG = -1;
constexpr int BISHOP_OUTPOST_SUPP_MG = 13;
constexpr int BISHOP_OUTPOST_SUPP_EG = 3;
constexpr int ROOK_OPEN_MG = 22;
constexpr int ROOK_OPEN_EG = 16;
constexpr int ROOK_SEMI_OPEN_MG = 9;
constexpr int ROOK_SEMI_OPEN_EG = 21;
constexpr int ROOK_ON_7TH_MG = 13;
constexpr int ROOK_ON_7TH_EG = 28;
constexpr int ROOK_CONNECTED_MG = 6;
constexpr int ROOK_CONNECTED_EG = -2;
constexpr int ROOK_TRAPPED_MG = -29;
constexpr int ROOK_TRAPPED_EG = -22;

constexpr int KING_SHIELD_PAWN_MG = 0;
constexpr int KING_OPEN_FILE_MG = 0;
constexpr int SHELTER_RANK_MG[4] = { 11, 2, 1, -11 };
constexpr int STORM_UNBLOCKED_MG[8] = { 0, 2, -13, 1, -6, 8, 12, 0 };
constexpr int STORM_BLOCKED_MG[8] = { 0, 0, 3, -3, -1, 8, 11, 0 };

constexpr int KING_ATTACK_WEIGHT[4] = { 5, 4, 6, 8 };
constexpr int KING_WEAK_RING_WEIGHT = 4;
constexpr int KING_SAFE_CHECK_WEIGHT[4] = { 4, 4, 5, 6 };
constexpr int KING_QUEENLESS_DISCOUNT = 80;
constexpr int KING_DANGER_DIV = 20;
constexpr int KING_MAX_DANGER = 150;

constexpr int THREAT_PAWN_MINOR_MG = 33;
constexpr int THREAT_PAWN_MINOR_EG = 18;
constexpr int THREAT_PAWN_ROOK_MG = 12;
constexpr int THREAT_PAWN_ROOK_EG = 5;
constexpr int THREAT_PAWN_QUEEN_MG = 12;
constexpr int THREAT_PAWN_QUEEN_EG = 2;
constexpr int THREAT_MINOR_ROOK_MG = 31;
constexpr int THREAT_MINOR_ROOK_EG = 14;
constexpr int THREAT_MINOR_QUEEN_MG = 20;
constexpr int THREAT_MINOR_QUEEN_EG = 3;
constexpr int THREAT_ROOK_QUEEN_MG = 23;
constexpr int THREAT_ROOK_QUEEN_EG = 7;
constexpr int THREAT_HANGING_MG = 23;
constexpr int THREAT_HANGING_EG = 17;
constexpr int THREAT_PAWN_PUSH_MG = 7;
constexpr int THREAT_PAWN_PUSH_EG = 0;

constexpr int SPACE_MG = 5;

constexpr int SCALE_OCB_PURE = 48;
constexpr int SCALE_OCB_ROOKS = 112;
constexpr int SCALE_KR_VS_KMINOR = 80;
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
