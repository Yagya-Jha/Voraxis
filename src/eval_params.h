#ifndef EVAL_PARAMS_H
#define EVAL_PARAMS_H

#include <cstring>

namespace Voraxis {
namespace Evaluate {

namespace Defaults {

constexpr int MATERIAL_MG[5] = { 67, 311, 349, 439, 1039 };
constexpr int MATERIAL_EG[5] = { 108, 296, 317, 531, 964 };

constexpr int PST_MG[6][64] = {
    {
           0,    0,    0,    0,    0,    0,    0,    0,
          45,   80,   12,   43,   18,   72,    1,    2,
          -1,    1,    1,    8,   18,    9,    5,    5,
           5,   -4,   -4,    7,    7,   -7,   -3,    3,
          -9,  -10,    2,    7,   -3,  -11,   -9,   -9,
          -9,  -12,   -9,   -1,   11,   -3,   23,    3,
         -12,   -4,  -11,   -4,  -11,   15,   23,   -4,
           0,    0,    0,    0,    0,    0,    0,    0,
    },
    {
        -112,  -36,    0,   -2,   11,  -44,    0,  -54,
         -22,   -2,   20,    4,    0,   11,    1,    0,
          -2,    9,    7,   16,   32,   75,   21,    3,
           2,    4,    2,   14,    8,   21,    5,    3,
          -3,    1,    9,   -1,    7,    6,   -2,    0,
         -23,   -1,    0,    1,   11,    0,    1,  -13,
          -3,   -5,    0,    4,    2,    0,   -2,    3,
         -51,  -17,   -8,   -1,    2,    1,  -22,    0,
    },
    {
          -1,    0,  -30,   -1,    0,    0,    0,    0,
          -6,   -3,   -2,    0,   -3,    9,   -4,   -7,
          -2,    2,   -2,   -3,   -1,    4,    0,    3,
          -1,   -2,    1,    5,    0,    1,    6,   -6,
          -3,   -2,   -2,   13,    6,    9,    0,    4,
           6,   10,    5,    0,   -3,    1,    8,   -2,
          -2,   -3,   -5,   -3,    3,    5,   13,   -3,
          -7,    3,  -16,   -4,   -1,  -21,    0,    2,
    },
    {
           4,    1,    3,    4,   13,    1,    2,    1,
           2,    9,   12,   12,   28,   17,   -2,   -2,
           4,    3,    6,    6,    3,    2,   11,    2,
           5,    0,    3,    6,    1,    4,   -1,    2,
           1,    3,    1,    4,    2,    3,   -1,    2,
          -5,   -3,   -5,   -4,   -4,   -4,    1,   -1,
          -6,   -8,   -8,    0,    0,    3,   -5,  -20,
         -10,   -1,   -3,    9,    5,   -9,  -35,   -7,
    },
    {
          -4,   -1,    1,    1,    9,    1,    0,    1,
          -6,  -13,    5,   -1,    0,   10,    2,    5,
          -1,   -1,    2,    5,    3,   10,    5,   11,
           3,   -3,    3,    1,    5,    6,   -1,    5,
         -13,   -5,    4,    3,    9,   11,    0,   -1,
          -5,   -3,   -2,   -5,    0,    3,    9,   -1,
          -3,   -7,    7,   -2,    6,    1,   -4,   -2,
          -7,   -2,  -10,   -1,   -5,   -2,   -2,   -1,
    },
    {
         -14,    0,    0,    0,   -7,    0,    0,    0,
           0,    0,    0,    1,    0,    0,    1,    0,
           0,    1,    0,    0,    0,    1,    1,    1,
           0,    0,    0,    0,    0,    1,    1,   -1,
          -2,    0,   -1,    2,    0,    0,   -2,   -4,
          -1,    0,    1,   -3,    1,   -2,   -5,   -5,
          -2,   -1,    0,  -17,   -8,  -15,    6,   12,
           8,   14,   11,  -17,   -1,  -10,   25,   11,
    },
};

constexpr int PST_EG[6][64] = {
    {
           0,    0,    0,    0,    0,    0,    0,    0,
         123,  118,  104,   81,   93,   78,  110,  132,
          41,   47,   33,   25,   13,    9,   30,   33,
          14,    7,    7,    7,   -6,    2,   11,    5,
           0,    4,  -13,   -8,   -5,   -4,   -6,   -3,
          -6,   -2,   -4,   -7,   -4,    1,   -6,  -11,
           3,    3,   11,    1,    2,    0,   -8,   -2,
           0,    0,    0,    0,    0,    0,    0,    0,
    },
    {
         -10,    1,   -1,    0,   -1,    0,  -12,  -46,
          -3,    0,   -2,    1,   -1,   -1,   -1,   -5,
          -2,   -3,    3,    2,    3,   -4,   -1,    1,
           0,    5,    4,   13,   11,    0,    5,   -1,
           1,   -4,    6,    7,    6,    5,   -1,    0,
          -5,   -4,    1,    9,    2,   -5,   -6,   -5,
           0,    2,   -2,   -5,   -2,    1,   -1,    1,
           0,   -7,   -1,    1,    2,    1,   -5,  -13,
    },
    {
          -1,    0,    1,    0,   -1,   -4,    1,    0,
          -4,    3,    1,   -1,   -3,   -3,   -2,   -3,
           1,    3,    1,   -2,   -2,    5,    1,   -2,
           0,   10,    4,    2,   10,   -2,   -1,   -3,
          -1,    1,    3,   10,    6,    4,   -3,   -1,
          -1,    3,    5,   10,   11,   -3,   -1,   -2,
           0,    1,    1,  -12,   -1,   -1,    3,   -2,
           1,   -1,  -13,   -7,   -3,  -13,   -2,    2,
    },
    {
           6,    3,    4,    1,    2,    2,    5,    6,
           4,    3,   -1,    5,   -2,    5,    0,    0,
           7,    4,    8,    6,    2,    5,    3,    4,
           4,    7,   10,    3,    0,    5,    2,   -2,
           2,    2,    7,    0,    1,    6,   -1,    2,
           1,    3,   -1,   -8,   -4,   -4,   -3,   -2,
          -5,   -9,   -2,   -9,  -11,   -3,   -3,   -5,
          -9,   -5,   -3,   -3,  -13,   -5,    3,  -26,
    },
    {
          -3,    0,    2,    1,    1,    1,    1,    1,
          -4,    0,    2,   -2,    9,    2,    1,    0,
          -1,    0,    2,    3,    3,    4,    2,    1,
          -1,   -2,    1,    1,    9,    3,    9,    1,
           3,    1,    0,    5,    5,    3,    0,    1,
           0,   -2,   -3,    0,    1,    4,    3,   -1,
          -2,   -4,   -8,   -5,   -2,   -2,   -3,   -1,
          -3,   -5,   -4,   -3,   -4,   -2,   -1,    1,
    },
    {
         -22,   -1,    0,    0,    0,    0,    1,    0,
          -1,    0,    0,    2,    2,    0,    5,    1,
           1,    4,    2,    0,    5,   10,   10,    5,
           1,    2,    2,    2,    6,   11,    3,   -4,
           0,    2,    5,    5,    8,   10,    5,   -3,
          -3,   -2,    4,    3,    6,    1,   -1,   -4,
          -2,   -6,   -4,   -5,    3,    2,   -3,    0,
          -5,  -11,    1,  -13,  -23,  -12,  -20,  -13,
    },
};

constexpr int TEMPO_MG = 17;
constexpr int TEMPO_EG = 6;

constexpr int ISOLATED_MG = -10;
constexpr int ISOLATED_EG = -8;
constexpr int ISOLATED_OPEN_MG = -2;
constexpr int ISOLATED_OPEN_EG = -5;
constexpr int DOUBLED_MG = -8;
constexpr int DOUBLED_EG = -16;
constexpr int BACKWARD_MG = -3;
constexpr int BACKWARD_EG = -6;

constexpr int PHALANX_MG[8] = { 0, 4, 3, 9, 11, 3, 0, 0 };
constexpr int PHALANX_EG[8] = { 0, -3, -3, 4, 24, 10, 0, 0 };
constexpr int CONNECTED_MG[8] = { 0, 0, 10, 6, 13, 17, 2, 0 };
constexpr int CONNECTED_EG[8] = { 0, 0, 5, -6, 6, 19, -2, 0 };

constexpr int PASSED_MG[8] = { 0, 5, -5, 3, 18, 45, 51, 0 };
constexpr int PASSED_EG[8] = { 0, 3, 4, 24, 46, 75, 109, 0 };
constexpr int PASSED_PROTECTED_MG[8] = { 0, 15, 13, 2, 20, 9, 2, 0 };
constexpr int PASSED_PROTECTED_EG[8] = { 0, 25, 1, 3, 9, 11, -2, 0 };
constexpr int CANDIDATE_PASSED_MG[8] = { 0, -2, 0, 8, 12, 2, 0, 0 };
constexpr int CANDIDATE_PASSED_EG[8] = { 0, -3, 0, 9, 18, 5, 0, 0 };

constexpr int PASSED_FREE_MG[8] = { 0, 4, 1, -3, -2, 11, 8, 0 };
constexpr int PASSED_FREE_EG[8] = { 0, 5, -3, 7, 21, 43, 23, 0 };
constexpr int PASSED_BLOCKADED_MG[8] = { 0, 4, -8, -12, 0, 5, -8, 0 };
constexpr int PASSED_BLOCKADED_EG[8] = { 0, 3, -4, -7, -11, -5, -26, 0 };
constexpr int PASSED_FRIENDLY_KING_DIST_EG = -4;
constexpr int PASSED_ENEMY_KING_DIST_EG = 7;
constexpr int PASSED_ROOK_BEHIND_FRIENDLY_MG = 2;
constexpr int PASSED_ROOK_BEHIND_FRIENDLY_EG = 0;
constexpr int PASSED_ROOK_BEHIND_ENEMY_MG = -8;
constexpr int PASSED_ROOK_BEHIND_ENEMY_EG = -30;
constexpr int PASSED_UNSTOPPABLE_EG = 30;

constexpr int KNIGHT_MOB_MG[9] = { -17, -15, -7, -6, 1, 7, 8, 7, 11 };
constexpr int KNIGHT_MOB_EG[9] = { -15, -16, -16, -8, 2, 12, 13, 12, 2 };
constexpr int BISHOP_MOB_MG[14] = { -26, -15, -5, -3, 0, 0, 5, 7, 2, 4, 1, 3, 2, 0 };
constexpr int BISHOP_MOB_EG[14] = { -26, -15, -10, -7, -5, 7, 8, 5, 18, 9, 8, 1, 4, -2 };
constexpr int ROOK_MOB_MG[15] = { -28, -16, -10, -6, -5, 2, -1, 3, 5, 9, 11, 13, 7, 7, 6 };
constexpr int ROOK_MOB_EG[15] = { -20, -9, -22, -16, -9, -7, 4, 7, 9, 9, 12, 14, 11, 13, 13 };
constexpr int QUEEN_MOB_MG[28] = {
     -5, -13, -10,  -7,  -6,  -3,  -3,   2,  -2,   2,   4,   8,   7,   7,
      9,   5,   5,   0,   0,   0,   0,   0,   1,   0,   0,   0,   0,   0
};
constexpr int QUEEN_MOB_EG[28] = {
     -1,  -8,  -7,  -6,  -8,  -4,   1,  -2,   2,   0,   1,   5,   2,   5,
      6,   3,   3,  -1,  -1,  -1,   1,   0,   2,   1,   1,   0,   0,   0
};

constexpr int BISHOP_PAIR_MG = 25;
constexpr int BISHOP_PAIR_EG = 22;
constexpr int BAD_BISHOP_MG = -7;
constexpr int BAD_BISHOP_EG = 1;
constexpr int KNIGHT_OUTPOST_SUPP_MG = 22;
constexpr int KNIGHT_OUTPOST_SUPP_EG = 9;
constexpr int KNIGHT_OUTPOST_UNSUPP_MG = 16;
constexpr int KNIGHT_OUTPOST_UNSUPP_EG = -5;
constexpr int BISHOP_OUTPOST_SUPP_MG = 12;
constexpr int BISHOP_OUTPOST_SUPP_EG = 6;
constexpr int ROOK_OPEN_MG = 23;
constexpr int ROOK_OPEN_EG = 10;
constexpr int ROOK_SEMI_OPEN_MG = 7;
constexpr int ROOK_SEMI_OPEN_EG = 22;
constexpr int ROOK_ON_7TH_MG = 12;
constexpr int ROOK_ON_7TH_EG = 28;
constexpr int ROOK_CONNECTED_MG = 4;
constexpr int ROOK_CONNECTED_EG = -1;
constexpr int ROOK_TRAPPED_MG = -30;
constexpr int ROOK_TRAPPED_EG = -18;

constexpr int KING_SHIELD_PAWN_MG = 0;
constexpr int KING_OPEN_FILE_MG = 0;
constexpr int SHELTER_RANK_MG[4] = { 12, 4, 0, -13 };
constexpr int STORM_UNBLOCKED_MG[8] = { 0, 6, -11, 9, 0, 11, 11, 0 };
constexpr int STORM_BLOCKED_MG[8] = { 0, 0, 1, 2, 4, 10, 14, 0 };

constexpr int KING_ATTACK_WEIGHT[4] = { 5, 2, 6, 5 };
constexpr int KING_WEAK_RING_WEIGHT = 4;
constexpr int KING_SAFE_CHECK_WEIGHT[4] = { 7, 5, 8, 8 };
constexpr int KING_QUEENLESS_DISCOUNT = 65;
constexpr int KING_DANGER_DIV = 12;
constexpr int KING_MAX_DANGER = 325;

constexpr int THREAT_PAWN_MINOR_MG = 42;
constexpr int THREAT_PAWN_MINOR_EG = 9;
constexpr int THREAT_PAWN_ROOK_MG = 14;
constexpr int THREAT_PAWN_ROOK_EG = 5;
constexpr int THREAT_PAWN_QUEEN_MG = 11;
constexpr int THREAT_PAWN_QUEEN_EG = 1;
constexpr int THREAT_MINOR_ROOK_MG = 33;
constexpr int THREAT_MINOR_ROOK_EG = 14;
constexpr int THREAT_MINOR_QUEEN_MG = 23;
constexpr int THREAT_MINOR_QUEEN_EG = 3;
constexpr int THREAT_ROOK_QUEEN_MG = 24;
constexpr int THREAT_ROOK_QUEEN_EG = 7;
constexpr int THREAT_HANGING_MG = 22;
constexpr int THREAT_HANGING_EG = 16;
constexpr int THREAT_PAWN_PUSH_MG = 9;
constexpr int THREAT_PAWN_PUSH_EG = 4;

constexpr int SPACE_MG = 3;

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
