#include "../src/board.h"
#include "../src/eval_params.h"
#include "../src/evaluate.h"
#include "../src/movegen.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

using namespace Voraxis;
using namespace Voraxis::Evaluate;

struct SparseTerm {
    uint16_t idx;
    int16_t coeff;
};

enum ScaleType : uint8_t {
    ST_FIXED = 0,
    ST_OCB_PURE = 1,
    ST_OCB_ROOKS = 2,
    ST_KR_VS_KMINOR = 3
};

struct Sample {
    std::vector<SparseTerm> mgTerms;
    std::vector<SparseTerm> egTerms;
    uint8_t mgPhase = 0;
    uint8_t egPhase = 24;
    uint8_t fixedScale = 128;
    ScaleType scaleType = ST_FIXED;
    int16_t mopupCmd = 0;
    int16_t mopupProx = 0;
    int8_t kAtt[2] = {};
    int8_t kPieces[2][4] = {};
    int8_t kWeak[2] = {};
    int8_t kChecks[2][4] = {};
    uint8_t hasQ[2] = {};
    double searchCp = 0.0;
    double wdl = 0.5;
    double target = 0.5;
};

struct KSAndScale {
    int kingAttackWeight[4];
    int kingWeakRingWeight;
    int kingSafeCheckWeight[4];
    int kingQueenlessDiscount;
    int kingDangerDiv;
    int kingMaxDanger;
    int scaleOCBPure;
    int scaleOCBRooks;
    int scaleKRvKMinor;
    int mopupCmdWeight;
    int mopupProxWeight;

    void fromWeights(const EvalWeights& w) {
        for (int i = 0; i < 4; ++i) {
            kingAttackWeight[i] = w.kingAttackWeight[i];
            kingSafeCheckWeight[i] = w.kingSafeCheckWeight[i];
        }
        kingWeakRingWeight = w.kingWeakRingWeight;
        kingQueenlessDiscount = w.kingQueenlessDiscount;
        kingDangerDiv = w.kingDangerDiv;
        kingMaxDanger = w.kingMaxDanger;
        scaleOCBPure = w.scaleOCBPure;
        scaleOCBRooks = w.scaleOCBRooks;
        scaleKRvKMinor = w.scaleKRvKMinor;
        mopupCmdWeight = w.mopupCmdWeight;
        mopupProxWeight = w.mopupProxWeight;
    }

    void applyTo(EvalWeights& w) const {
        for (int i = 0; i < 4; ++i) {
            w.kingAttackWeight[i] = kingAttackWeight[i];
            w.kingSafeCheckWeight[i] = kingSafeCheckWeight[i];
        }
        w.kingWeakRingWeight = kingWeakRingWeight;
        w.kingQueenlessDiscount = kingQueenlessDiscount;
        w.kingDangerDiv = kingDangerDiv;
        w.kingMaxDanger = kingMaxDanger;
        w.scaleOCBPure = scaleOCBPure;
        w.scaleOCBRooks = scaleOCBRooks;
        w.scaleKRvKMinor = scaleKRvKMinor;
        w.mopupCmdWeight = mopupCmdWeight;
        w.mopupProxWeight = mopupProxWeight;
    }
};

static constexpr uint64_t DARK_SQ_BB = 0xAA55AA55AA55AA55ULL;

static ScaleType classifyScaleType(const Board& b, int traceScale) {
    if (traceScale == 0 || traceScale == 16) return ST_FIXED;
    const uint64_t wP = b.pieceBB[W_PAWN];
    const uint64_t bP = b.pieceBB[B_PAWN];
    const uint64_t wN = b.pieceBB[W_KNIGHT];
    const uint64_t bN = b.pieceBB[B_KNIGHT];
    const uint64_t wB = b.pieceBB[W_BISHOP];
    const uint64_t bB = b.pieceBB[B_BISHOP];
    const uint64_t wR = b.pieceBB[W_ROOK];
    const uint64_t bR = b.pieceBB[B_ROOK];
    const uint64_t wQ = b.pieceBB[W_QUEEN];
    const uint64_t bQ = b.pieceBB[B_QUEEN];

    bool isOCB = (__builtin_popcountll(wB) == 1 && __builtin_popcountll(bB) == 1 &&
                  (((wB & DARK_SQ_BB) != 0) != ((bB & DARK_SQ_BB) != 0)));
    if (isOCB && wQ == 0 && bQ == 0 && wN == 0 && bN == 0) {
        if (wR == 0 && bR == 0) return ST_OCB_PURE;
        if (__builtin_popcountll(wR) == 1 && __builtin_popcountll(bR) == 1) return ST_OCB_ROOKS;
    }
    if (wQ == 0 && bQ == 0) {
        int wMin = __builtin_popcountll(wN | wB);
        int bMin = __builtin_popcountll(bN | bB);
        int wRc = __builtin_popcountll(wR);
        int bRc = __builtin_popcountll(bR);
        if (wRc == 1 && wMin == 0 && bRc == 0 && bMin == 1 && __builtin_popcountll(wP) <= 1) {
            return ST_KR_VS_KMINOR;
        }
        if (bRc == 1 && bMin == 0 && wRc == 0 && wMin == 1 && __builtin_popcountll(bP) <= 1) {
            return ST_KR_VS_KMINOR;
        }
    }
    return ST_FIXED;
}

static inline double sigmoid(double K, double score) {
    return 1.0 / (1.0 + std::pow(10.0, -K * score / 400.0));
}

static inline int sampleScale(const Sample& s, const KSAndScale& ks) {
    switch (s.scaleType) {
        case ST_OCB_PURE: return ks.scaleOCBPure;
        case ST_OCB_ROOKS: return ks.scaleOCBRooks;
        case ST_KR_VS_KMINOR: return ks.scaleKRvKMinor;
        default: return s.fixedScale;
    }
}

static inline double computeKingDangerOne(int idx, const Sample& s, const KSAndScale& ks) {
    if (ks.kingMaxDanger <= 0 || ks.kingDangerDiv <= 0 || s.kAtt[idx] < 2) return 0.0;
    int units = 0;
    for (int i = 0; i < 4; ++i) {
        units += s.kPieces[idx][i] * ks.kingAttackWeight[i];
        units += s.kChecks[idx][i] * ks.kingSafeCheckWeight[i];
    }
    units += s.kWeak[idx] * ks.kingWeakRingWeight;
    if (!s.hasQ[idx]) units = (units * ks.kingQueenlessDiscount) / 100;
    if (units <= 0) return 0.0;
    int danger = (units * units) / ks.kingDangerDiv;
    return static_cast<double>(std::min(ks.kingMaxDanger, danger));
}

static inline double evalSample(const Sample& s, const std::vector<double>& p, const KSAndScale& ks) {
    double mg = 0.0, eg = 0.0;
    for (const auto& t : s.mgTerms) mg += t.coeff * p[t.idx];
    for (const auto& t : s.egTerms) eg += t.coeff * p[t.idx];
    mg += computeKingDangerOne(0, s, ks) - computeKingDangerOne(1, s, ks);
    double score = (mg * s.mgPhase + eg * s.egPhase) / 24.0;
    score += s.mopupCmd * ks.mopupCmdWeight + s.mopupProx * ks.mopupProxWeight;
    score *= sampleScale(s, ks) / 128.0;
    return score;
}

static void packWeights(const EvalWeights& w, std::vector<double>& p) {
    p.assign(NUM_LINEAR_PARAMS, 0.0);
    for (int i = 0; i < 5; ++i) {
        p[LP_MATERIAL_MG + i] = w.materialMG[i];
        p[LP_MATERIAL_EG + i] = w.materialEG[i];
    }
    for (int pt = 0; pt < 6; ++pt) {
        for (int sq = 0; sq < 64; ++sq) {
            p[LP_PST_MG + pt * 64 + sq] = w.pstMG[pt][sq];
            p[LP_PST_EG + pt * 64 + sq] = w.pstEG[pt][sq];
        }
    }
    p[LP_TEMPO_MG] = w.tempoMG;
    p[LP_TEMPO_EG] = w.tempoEG;
    p[LP_ISOLATED_MG] = w.isolatedMG;
    p[LP_ISOLATED_EG] = w.isolatedEG;
    p[LP_ISOLATED_OPEN_MG] = w.isolatedOpenMG;
    p[LP_ISOLATED_OPEN_EG] = w.isolatedOpenEG;
    p[LP_DOUBLED_MG] = w.doubledMG;
    p[LP_DOUBLED_EG] = w.doubledEG;
    p[LP_BACKWARD_MG] = w.backwardMG;
    p[LP_BACKWARD_EG] = w.backwardEG;
    for (int r = 0; r < 8; ++r) {
        p[LP_PHALANX_MG + r] = w.phalanxMG[r];
        p[LP_PHALANX_EG + r] = w.phalanxEG[r];
        p[LP_CONNECTED_MG + r] = w.connectedMG[r];
        p[LP_CONNECTED_EG + r] = w.connectedEG[r];
        p[LP_PASSED_MG + r] = w.passedMG[r];
        p[LP_PASSED_EG + r] = w.passedEG[r];
        p[LP_PASSED_PROTECTED_MG + r] = w.passedProtectedMG[r];
        p[LP_PASSED_PROTECTED_EG + r] = w.passedProtectedEG[r];
        p[LP_CANDIDATE_PASSED_MG + r] = w.candidatePassedMG[r];
        p[LP_CANDIDATE_PASSED_EG + r] = w.candidatePassedEG[r];
        p[LP_PASSED_FREE_MG + r] = w.passedFreeMG[r];
        p[LP_PASSED_FREE_EG + r] = w.passedFreeEG[r];
        p[LP_PASSED_BLOCKADED_MG + r] = w.passedBlockadedMG[r];
        p[LP_PASSED_BLOCKADED_EG + r] = w.passedBlockadedEG[r];
        p[LP_STORM_UNBLOCKED_MG + r] = w.stormUnblockedMG[r];
        p[LP_STORM_BLOCKED_MG + r] = w.stormBlockedMG[r];
    }
    p[LP_PASSED_FRIENDLY_KING_DIST_EG] = w.passedFriendlyKingDistEG;
    p[LP_PASSED_ENEMY_KING_DIST_EG] = w.passedEnemyKingDistEG;
    p[LP_PASSED_ROOK_BEHIND_FRIENDLY_MG] = w.passedRookBehindFriendlyMG;
    p[LP_PASSED_ROOK_BEHIND_FRIENDLY_EG] = w.passedRookBehindFriendlyEG;
    p[LP_PASSED_ROOK_BEHIND_ENEMY_MG] = w.passedRookBehindEnemyMG;
    p[LP_PASSED_ROOK_BEHIND_ENEMY_EG] = w.passedRookBehindEnemyEG;
    p[LP_PASSED_UNSTOPPABLE_EG] = w.passedUnstoppableEG;
    for (int i = 0; i < 9; ++i) {
        p[LP_KNIGHT_MOB_MG + i] = w.knightMobMG[i];
        p[LP_KNIGHT_MOB_EG + i] = w.knightMobEG[i];
    }
    for (int i = 0; i < 14; ++i) {
        p[LP_BISHOP_MOB_MG + i] = w.bishopMobMG[i];
        p[LP_BISHOP_MOB_EG + i] = w.bishopMobEG[i];
    }
    for (int i = 0; i < 15; ++i) {
        p[LP_ROOK_MOB_MG + i] = w.rookMobMG[i];
        p[LP_ROOK_MOB_EG + i] = w.rookMobEG[i];
    }
    for (int i = 0; i < 28; ++i) {
        p[LP_QUEEN_MOB_MG + i] = w.queenMobMG[i];
        p[LP_QUEEN_MOB_EG + i] = w.queenMobEG[i];
    }
    p[LP_BISHOP_PAIR_MG] = w.bishopPairMG;
    p[LP_BISHOP_PAIR_EG] = w.bishopPairEG;
    p[LP_BAD_BISHOP_MG] = w.badBishopMG;
    p[LP_BAD_BISHOP_EG] = w.badBishopEG;
    p[LP_KNIGHT_OUTPOST_SUPP_MG] = w.knightOutpostSupportedMG;
    p[LP_KNIGHT_OUTPOST_SUPP_EG] = w.knightOutpostSupportedEG;
    p[LP_KNIGHT_OUTPOST_UNSUPP_MG] = w.knightOutpostUnsupportedMG;
    p[LP_KNIGHT_OUTPOST_UNSUPP_EG] = w.knightOutpostUnsupportedEG;
    p[LP_BISHOP_OUTPOST_SUPP_MG] = w.bishopOutpostSupportedMG;
    p[LP_BISHOP_OUTPOST_SUPP_EG] = w.bishopOutpostSupportedEG;
    p[LP_ROOK_OPEN_MG] = w.rookOpenMG;
    p[LP_ROOK_OPEN_EG] = w.rookOpenEG;
    p[LP_ROOK_SEMI_OPEN_MG] = w.rookSemiOpenMG;
    p[LP_ROOK_SEMI_OPEN_EG] = w.rookSemiOpenEG;
    p[LP_ROOK_ON_7TH_MG] = w.rookOn7thMG;
    p[LP_ROOK_ON_7TH_EG] = w.rookOn7thEG;
    p[LP_ROOK_CONNECTED_MG] = w.rookConnectedMG;
    p[LP_ROOK_CONNECTED_EG] = w.rookConnectedEG;
    p[LP_ROOK_TRAPPED_MG] = w.rookTrappedMG;
    p[LP_ROOK_TRAPPED_EG] = w.rookTrappedEG;
    p[LP_KING_SHIELD_PAWN_MG] = w.kingShieldPawnMG;
    p[LP_KING_OPEN_FILE_MG] = w.kingOpenFileMG;
    for (int i = 0; i < 4; ++i) p[LP_SHELTER_RANK_MG + i] = w.shelterRankMG[i];
    p[LP_THREAT_PAWN_MINOR_MG] = w.threatPawnMinorMG;
    p[LP_THREAT_PAWN_MINOR_EG] = w.threatPawnMinorEG;
    p[LP_THREAT_PAWN_ROOK_MG] = w.threatPawnRookMG;
    p[LP_THREAT_PAWN_ROOK_EG] = w.threatPawnRookEG;
    p[LP_THREAT_PAWN_QUEEN_MG] = w.threatPawnQueenMG;
    p[LP_THREAT_PAWN_QUEEN_EG] = w.threatPawnQueenEG;
    p[LP_THREAT_MINOR_ROOK_MG] = w.threatMinorRookMG;
    p[LP_THREAT_MINOR_ROOK_EG] = w.threatMinorRookEG;
    p[LP_THREAT_MINOR_QUEEN_MG] = w.threatMinorQueenMG;
    p[LP_THREAT_MINOR_QUEEN_EG] = w.threatMinorQueenEG;
    p[LP_THREAT_ROOK_QUEEN_MG] = w.threatRookQueenMG;
    p[LP_THREAT_ROOK_QUEEN_EG] = w.threatRookQueenEG;
    p[LP_THREAT_HANGING_MG] = w.threatHangingMG;
    p[LP_THREAT_HANGING_EG] = w.threatHangingEG;
    p[LP_THREAT_PAWN_PUSH_MG] = w.threatPawnPushMG;
    p[LP_THREAT_PAWN_PUSH_EG] = w.threatPawnPushEG;
    p[LP_SPACE_MG] = w.spaceMG;
}

static void unpackWeights(const std::vector<double>& p, const KSAndScale& ks, EvalWeights& w) {
    auto rd = [](double v) { return static_cast<int>(std::lround(v)); };
    for (int i = 0; i < 5; ++i) {
        w.materialMG[i] = rd(p[LP_MATERIAL_MG + i]);
        w.materialEG[i] = rd(p[LP_MATERIAL_EG + i]);
    }
    for (int pt = 0; pt < 6; ++pt) {
        for (int sq = 0; sq < 64; ++sq) {
            w.pstMG[pt][sq] = rd(p[LP_PST_MG + pt * 64 + sq]);
            w.pstEG[pt][sq] = rd(p[LP_PST_EG + pt * 64 + sq]);
        }
    }
    w.tempoMG = rd(p[LP_TEMPO_MG]);
    w.tempoEG = rd(p[LP_TEMPO_EG]);
    w.isolatedMG = rd(p[LP_ISOLATED_MG]);
    w.isolatedEG = rd(p[LP_ISOLATED_EG]);
    w.isolatedOpenMG = rd(p[LP_ISOLATED_OPEN_MG]);
    w.isolatedOpenEG = rd(p[LP_ISOLATED_OPEN_EG]);
    w.doubledMG = rd(p[LP_DOUBLED_MG]);
    w.doubledEG = rd(p[LP_DOUBLED_EG]);
    w.backwardMG = rd(p[LP_BACKWARD_MG]);
    w.backwardEG = rd(p[LP_BACKWARD_EG]);
    for (int r = 0; r < 8; ++r) {
        w.phalanxMG[r] = rd(p[LP_PHALANX_MG + r]);
        w.phalanxEG[r] = rd(p[LP_PHALANX_EG + r]);
        w.connectedMG[r] = rd(p[LP_CONNECTED_MG + r]);
        w.connectedEG[r] = rd(p[LP_CONNECTED_EG + r]);
        w.passedMG[r] = rd(p[LP_PASSED_MG + r]);
        w.passedEG[r] = rd(p[LP_PASSED_EG + r]);
        w.passedProtectedMG[r] = rd(p[LP_PASSED_PROTECTED_MG + r]);
        w.passedProtectedEG[r] = rd(p[LP_PASSED_PROTECTED_EG + r]);
        w.candidatePassedMG[r] = rd(p[LP_CANDIDATE_PASSED_MG + r]);
        w.candidatePassedEG[r] = rd(p[LP_CANDIDATE_PASSED_EG + r]);
        w.passedFreeMG[r] = rd(p[LP_PASSED_FREE_MG + r]);
        w.passedFreeEG[r] = rd(p[LP_PASSED_FREE_EG + r]);
        w.passedBlockadedMG[r] = rd(p[LP_PASSED_BLOCKADED_MG + r]);
        w.passedBlockadedEG[r] = rd(p[LP_PASSED_BLOCKADED_EG + r]);
        w.stormUnblockedMG[r] = rd(p[LP_STORM_UNBLOCKED_MG + r]);
        w.stormBlockedMG[r] = rd(p[LP_STORM_BLOCKED_MG + r]);
    }
    w.passedFriendlyKingDistEG = rd(p[LP_PASSED_FRIENDLY_KING_DIST_EG]);
    w.passedEnemyKingDistEG = rd(p[LP_PASSED_ENEMY_KING_DIST_EG]);
    w.passedRookBehindFriendlyMG = rd(p[LP_PASSED_ROOK_BEHIND_FRIENDLY_MG]);
    w.passedRookBehindFriendlyEG = rd(p[LP_PASSED_ROOK_BEHIND_FRIENDLY_EG]);
    w.passedRookBehindEnemyMG = rd(p[LP_PASSED_ROOK_BEHIND_ENEMY_MG]);
    w.passedRookBehindEnemyEG = rd(p[LP_PASSED_ROOK_BEHIND_ENEMY_EG]);
    w.passedUnstoppableEG = rd(p[LP_PASSED_UNSTOPPABLE_EG]);
    for (int i = 0; i < 9; ++i) {
        w.knightMobMG[i] = rd(p[LP_KNIGHT_MOB_MG + i]);
        w.knightMobEG[i] = rd(p[LP_KNIGHT_MOB_EG + i]);
    }
    for (int i = 0; i < 14; ++i) {
        w.bishopMobMG[i] = rd(p[LP_BISHOP_MOB_MG + i]);
        w.bishopMobEG[i] = rd(p[LP_BISHOP_MOB_EG + i]);
    }
    for (int i = 0; i < 15; ++i) {
        w.rookMobMG[i] = rd(p[LP_ROOK_MOB_MG + i]);
        w.rookMobEG[i] = rd(p[LP_ROOK_MOB_EG + i]);
    }
    for (int i = 0; i < 28; ++i) {
        w.queenMobMG[i] = rd(p[LP_QUEEN_MOB_MG + i]);
        w.queenMobEG[i] = rd(p[LP_QUEEN_MOB_EG + i]);
    }
    w.bishopPairMG = rd(p[LP_BISHOP_PAIR_MG]);
    w.bishopPairEG = rd(p[LP_BISHOP_PAIR_EG]);
    w.badBishopMG = rd(p[LP_BAD_BISHOP_MG]);
    w.badBishopEG = rd(p[LP_BAD_BISHOP_EG]);
    w.knightOutpostSupportedMG = rd(p[LP_KNIGHT_OUTPOST_SUPP_MG]);
    w.knightOutpostSupportedEG = rd(p[LP_KNIGHT_OUTPOST_SUPP_EG]);
    w.knightOutpostUnsupportedMG = rd(p[LP_KNIGHT_OUTPOST_UNSUPP_MG]);
    w.knightOutpostUnsupportedEG = rd(p[LP_KNIGHT_OUTPOST_UNSUPP_EG]);
    w.bishopOutpostSupportedMG = rd(p[LP_BISHOP_OUTPOST_SUPP_MG]);
    w.bishopOutpostSupportedEG = rd(p[LP_BISHOP_OUTPOST_SUPP_EG]);
    w.rookOpenMG = rd(p[LP_ROOK_OPEN_MG]);
    w.rookOpenEG = rd(p[LP_ROOK_OPEN_EG]);
    w.rookSemiOpenMG = rd(p[LP_ROOK_SEMI_OPEN_MG]);
    w.rookSemiOpenEG = rd(p[LP_ROOK_SEMI_OPEN_EG]);
    w.rookOn7thMG = rd(p[LP_ROOK_ON_7TH_MG]);
    w.rookOn7thEG = rd(p[LP_ROOK_ON_7TH_EG]);
    w.rookConnectedMG = rd(p[LP_ROOK_CONNECTED_MG]);
    w.rookConnectedEG = rd(p[LP_ROOK_CONNECTED_EG]);
    w.rookTrappedMG = rd(p[LP_ROOK_TRAPPED_MG]);
    w.rookTrappedEG = rd(p[LP_ROOK_TRAPPED_EG]);
    w.kingShieldPawnMG = rd(p[LP_KING_SHIELD_PAWN_MG]);
    w.kingOpenFileMG = rd(p[LP_KING_OPEN_FILE_MG]);
    for (int i = 0; i < 4; ++i) w.shelterRankMG[i] = rd(p[LP_SHELTER_RANK_MG + i]);
    w.threatPawnMinorMG = rd(p[LP_THREAT_PAWN_MINOR_MG]);
    w.threatPawnMinorEG = rd(p[LP_THREAT_PAWN_MINOR_EG]);
    w.threatPawnRookMG = rd(p[LP_THREAT_PAWN_ROOK_MG]);
    w.threatPawnRookEG = rd(p[LP_THREAT_PAWN_ROOK_EG]);
    w.threatPawnQueenMG = rd(p[LP_THREAT_PAWN_QUEEN_MG]);
    w.threatPawnQueenEG = rd(p[LP_THREAT_PAWN_QUEEN_EG]);
    w.threatMinorRookMG = rd(p[LP_THREAT_MINOR_ROOK_MG]);
    w.threatMinorRookEG = rd(p[LP_THREAT_MINOR_ROOK_EG]);
    w.threatMinorQueenMG = rd(p[LP_THREAT_MINOR_QUEEN_MG]);
    w.threatMinorQueenEG = rd(p[LP_THREAT_MINOR_QUEEN_EG]);
    w.threatRookQueenMG = rd(p[LP_THREAT_ROOK_QUEEN_MG]);
    w.threatRookQueenEG = rd(p[LP_THREAT_ROOK_QUEEN_EG]);
    w.threatHangingMG = rd(p[LP_THREAT_HANGING_MG]);
    w.threatHangingEG = rd(p[LP_THREAT_HANGING_EG]);
    w.threatPawnPushMG = rd(p[LP_THREAT_PAWN_PUSH_MG]);
    w.threatPawnPushEG = rd(p[LP_THREAT_PAWN_PUSH_EG]);
    w.spaceMG = rd(p[LP_SPACE_MG]);
    ks.applyTo(w);
}

static void extractSample(const Board& b, const EvalTrace& t, double cp, double wdl, Sample& s) {
    s.mgTerms.clear();
    s.egTerms.clear();
    auto addMG = [&](int idx, int c) {
        if (c != 0) s.mgTerms.push_back({static_cast<uint16_t>(idx), static_cast<int16_t>(c)});
    };
    auto addEG = [&](int idx, int c) {
        if (c != 0) s.egTerms.push_back({static_cast<uint16_t>(idx), static_cast<int16_t>(c)});
    };
    auto addBoth = [&](int mgIdx, int egIdx, int c) {
        addMG(mgIdx, c);
        addEG(egIdx, c);
    };

    for (int i = 0; i < 5; ++i) addBoth(LP_MATERIAL_MG + i, LP_MATERIAL_EG + i, t.material[i]);
    for (int pt = 0; pt < 6; ++pt) {
        for (int sq = 0; sq < 64; ++sq) {
            addBoth(LP_PST_MG + pt * 64 + sq, LP_PST_EG + pt * 64 + sq, t.pst[pt][sq]);
        }
    }
    addBoth(LP_TEMPO_MG, LP_TEMPO_EG, t.tempo);
    addBoth(LP_ISOLATED_MG, LP_ISOLATED_EG, t.isolated);
    addBoth(LP_ISOLATED_OPEN_MG, LP_ISOLATED_OPEN_EG, t.isolatedOpen);
    addBoth(LP_DOUBLED_MG, LP_DOUBLED_EG, t.doubled);
    addBoth(LP_BACKWARD_MG, LP_BACKWARD_EG, t.backward);
    for (int r = 0; r < 8; ++r) {
        addBoth(LP_PHALANX_MG + r, LP_PHALANX_EG + r, t.phalanx[r]);
        addBoth(LP_CONNECTED_MG + r, LP_CONNECTED_EG + r, t.connected[r]);
        addBoth(LP_PASSED_MG + r, LP_PASSED_EG + r, t.passed[r]);
        addBoth(LP_PASSED_PROTECTED_MG + r, LP_PASSED_PROTECTED_EG + r, t.passedProtected[r]);
        addBoth(LP_CANDIDATE_PASSED_MG + r, LP_CANDIDATE_PASSED_EG + r, t.candidatePassed[r]);
        addBoth(LP_PASSED_FREE_MG + r, LP_PASSED_FREE_EG + r, t.passedFree[r]);
        addBoth(LP_PASSED_BLOCKADED_MG + r, LP_PASSED_BLOCKADED_EG + r, t.passedBlockaded[r]);
        addMG(LP_STORM_UNBLOCKED_MG + r, t.stormUnblocked[r]);
        addMG(LP_STORM_BLOCKED_MG + r, t.stormBlocked[r]);
    }
    addEG(LP_PASSED_FRIENDLY_KING_DIST_EG, t.passedFriendlyKingDist);
    addEG(LP_PASSED_ENEMY_KING_DIST_EG, t.passedEnemyKingDist);
    addBoth(LP_PASSED_ROOK_BEHIND_FRIENDLY_MG, LP_PASSED_ROOK_BEHIND_FRIENDLY_EG, t.passedRookBehindFriendly);
    addBoth(LP_PASSED_ROOK_BEHIND_ENEMY_MG, LP_PASSED_ROOK_BEHIND_ENEMY_EG, t.passedRookBehindEnemy);
    addEG(LP_PASSED_UNSTOPPABLE_EG, t.passedUnstoppable);
    for (int i = 0; i < 9; ++i) addBoth(LP_KNIGHT_MOB_MG + i, LP_KNIGHT_MOB_EG + i, t.knightMob[i]);
    for (int i = 0; i < 14; ++i) addBoth(LP_BISHOP_MOB_MG + i, LP_BISHOP_MOB_EG + i, t.bishopMob[i]);
    for (int i = 0; i < 15; ++i) addBoth(LP_ROOK_MOB_MG + i, LP_ROOK_MOB_EG + i, t.rookMob[i]);
    for (int i = 0; i < 28; ++i) addBoth(LP_QUEEN_MOB_MG + i, LP_QUEEN_MOB_EG + i, t.queenMob[i]);
    addBoth(LP_BISHOP_PAIR_MG, LP_BISHOP_PAIR_EG, t.bishopPair);
    addBoth(LP_BAD_BISHOP_MG, LP_BAD_BISHOP_EG, t.badBishop);
    addBoth(LP_KNIGHT_OUTPOST_SUPP_MG, LP_KNIGHT_OUTPOST_SUPP_EG, t.knightOutpostSupported);
    addBoth(LP_KNIGHT_OUTPOST_UNSUPP_MG, LP_KNIGHT_OUTPOST_UNSUPP_EG, t.knightOutpostUnsupported);
    addBoth(LP_BISHOP_OUTPOST_SUPP_MG, LP_BISHOP_OUTPOST_SUPP_EG, t.bishopOutpostSupported);
    addBoth(LP_ROOK_OPEN_MG, LP_ROOK_OPEN_EG, t.rookOpen);
    addBoth(LP_ROOK_SEMI_OPEN_MG, LP_ROOK_SEMI_OPEN_EG, t.rookSemiOpen);
    addBoth(LP_ROOK_ON_7TH_MG, LP_ROOK_ON_7TH_EG, t.rookOn7th);
    addBoth(LP_ROOK_CONNECTED_MG, LP_ROOK_CONNECTED_EG, t.rookConnected);
    addBoth(LP_ROOK_TRAPPED_MG, LP_ROOK_TRAPPED_EG, t.rookTrapped);
    addMG(LP_KING_SHIELD_PAWN_MG, t.kingShieldPawn);
    addMG(LP_KING_OPEN_FILE_MG, t.kingOpenFile);
    for (int i = 0; i < 4; ++i) addMG(LP_SHELTER_RANK_MG + i, t.shelterRank[i]);
    addBoth(LP_THREAT_PAWN_MINOR_MG, LP_THREAT_PAWN_MINOR_EG, t.threatPawnMinor);
    addBoth(LP_THREAT_PAWN_ROOK_MG, LP_THREAT_PAWN_ROOK_EG, t.threatPawnRook);
    addBoth(LP_THREAT_PAWN_QUEEN_MG, LP_THREAT_PAWN_QUEEN_EG, t.threatPawnQueen);
    addBoth(LP_THREAT_MINOR_ROOK_MG, LP_THREAT_MINOR_ROOK_EG, t.threatMinorRook);
    addBoth(LP_THREAT_MINOR_QUEEN_MG, LP_THREAT_MINOR_QUEEN_EG, t.threatMinorQueen);
    addBoth(LP_THREAT_ROOK_QUEEN_MG, LP_THREAT_ROOK_QUEEN_EG, t.threatRookQueen);
    addBoth(LP_THREAT_HANGING_MG, LP_THREAT_HANGING_EG, t.threatHanging);
    addBoth(LP_THREAT_PAWN_PUSH_MG, LP_THREAT_PAWN_PUSH_EG, t.threatPawnPush);
    addMG(LP_SPACE_MG, t.space);

    s.mgPhase = static_cast<uint8_t>(t.mgPhase);
    s.egPhase = static_cast<uint8_t>(t.egPhase);
    s.fixedScale = static_cast<uint8_t>(t.scale);
    s.scaleType = classifyScaleType(b, t.scale);
    s.mopupCmd = static_cast<int16_t>(t.mopupCmd);
    s.mopupProx = static_cast<int16_t>(t.mopupProx);
    for (int i = 0; i < 2; ++i) {
        s.kAtt[i] = t.kingAttackersCount[i];
        s.kWeak[i] = t.kingWeakRing[i];
        s.hasQ[i] = t.hasAttackerQueen[i];
        for (int p = 0; p < 4; ++p) {
            s.kPieces[i][p] = t.kingAttackPieceCount[i][p];
            s.kChecks[i][p] = t.kingSafeChecks[i][p];
        }
    }
    s.searchCp = cp;
    s.wdl = wdl;
    s.target = wdl;
}

static double computeMSE(const std::vector<Sample>& data, size_t start, size_t end,
                         const std::vector<double>& p, const KSAndScale& ks,
                         double K, bool useTarget, int numThreads) {
    size_t count = end - start;
    if (count == 0) return 0.0;
    std::vector<double> partial(static_cast<size_t>(numThreads), 0.0);
    std::vector<std::thread> threads;
    for (int t = 0; t < numThreads; ++t) {
        size_t s0 = start + (count * static_cast<size_t>(t)) / static_cast<size_t>(numThreads);
        size_t s1 = start + (count * static_cast<size_t>(t + 1)) / static_cast<size_t>(numThreads);
        threads.emplace_back([&, t, s0, s1]() {
            double acc = 0.0;
            for (size_t i = s0; i < s1; ++i) {
                double sc = evalSample(data[i], p, ks);
                double sig = sigmoid(K, sc);
                double err = sig - (useTarget ? data[i].target : data[i].wdl);
                acc += err * err;
            }
            partial[static_cast<size_t>(t)] = acc;
        });
    }
    for (auto& th : threads) th.join();
    double sum = 0.0;
    for (double v : partial) sum += v;
    return sum / static_cast<double>(count);
}

static double findOptimalK(const std::vector<Sample>& data, size_t start, size_t end,
                           const std::vector<double>& p, const KSAndScale& ks, int numThreads) {
    double lo = 0.2, hi = 3.0;
    const double phi = (std::sqrt(5.0) - 1.0) * 0.5;
    double c = hi - phi * (hi - lo);
    double d = lo + phi * (hi - lo);
    double fc = computeMSE(data, start, end, p, ks, c, false, numThreads);
    double fd = computeMSE(data, start, end, p, ks, d, false, numThreads);
    for (int iter = 0; iter < 30; ++iter) {
        if (fc < fd) {
            hi = d;
            d = c;
            fd = fc;
            c = hi - phi * (hi - lo);
            fc = computeMSE(data, start, end, p, ks, c, false, numThreads);
        } else {
            lo = c;
            c = d;
            fc = fd;
            d = lo + phi * (hi - lo);
            fd = computeMSE(data, start, end, p, ks, d, false, numThreads);
        }
    }
    return 0.5 * (lo + hi);
}

static void printIntArray(std::ostream& out, const char* name, const int* arr, int n, int perLine, int width = 4) {
    out << "constexpr int " << name << "[" << n << "] = {";
    if (n <= perLine) {
        out << " ";
        for (int i = 0; i < n; ++i) {
            out << arr[i] << (i + 1 < n ? ", " : " ");
        }
        out << "};\n";
    } else {
        out << "\n";
        for (int i = 0; i < n; ++i) {
            if (i % perLine == 0) out << "    ";
            out << std::setw(width) << arr[i];
            if (i + 1 < n) out << ",";
            if ((i + 1) % perLine == 0 || i + 1 == n) out << "\n";
            else out << " ";
        }
        out << "};\n";
    }
}

static void emitEvalParamsHeader(const std::string& path, const EvalWeights& w) {
    std::ofstream out(path);
    if (!out.is_open()) {
        std::cerr << "Failed to write header: " << path << "\n";
        return;
    }

    out << "#ifndef EVAL_PARAMS_H\n"
        << "#define EVAL_PARAMS_H\n\n"
        << "#include <cstring>\n\n"
        << "namespace Voraxis {\n"
        << "namespace Evaluate {\n\n"
        << "namespace Defaults {\n\n";

    printIntArray(out, "MATERIAL_MG", w.materialMG, 5, 5);
    printIntArray(out, "MATERIAL_EG", w.materialEG, 5, 5);
    out << "\n";

    auto emitPST = [&](const char* name, const int pst[6][64]) {
        out << "constexpr int " << name << "[6][64] = {\n";
        for (int pt = 0; pt < 6; ++pt) {
            out << "    {\n";
            for (int r = 0; r < 8; ++r) {
                out << "        ";
                for (int f = 0; f < 8; ++f) {
                    out << std::setw(4) << pst[pt][r * 8 + f] << ",";
                    if (f < 7) out << " ";
                }
                out << "\n";
            }
            out << "    },\n";
        }
        out << "};\n\n";
    };
    emitPST("PST_MG", w.pstMG);
    emitPST("PST_EG", w.pstEG);

    out << "constexpr int TEMPO_MG = " << w.tempoMG << ";\n";
    out << "constexpr int TEMPO_EG = " << w.tempoEG << ";\n\n";

    out << "constexpr int ISOLATED_MG = " << w.isolatedMG << ";\n";
    out << "constexpr int ISOLATED_EG = " << w.isolatedEG << ";\n";
    out << "constexpr int ISOLATED_OPEN_MG = " << w.isolatedOpenMG << ";\n";
    out << "constexpr int ISOLATED_OPEN_EG = " << w.isolatedOpenEG << ";\n";
    out << "constexpr int DOUBLED_MG = " << w.doubledMG << ";\n";
    out << "constexpr int DOUBLED_EG = " << w.doubledEG << ";\n";
    out << "constexpr int BACKWARD_MG = " << w.backwardMG << ";\n";
    out << "constexpr int BACKWARD_EG = " << w.backwardEG << ";\n\n";

    printIntArray(out, "PHALANX_MG", w.phalanxMG, 8, 8);
    printIntArray(out, "PHALANX_EG", w.phalanxEG, 8, 8);
    printIntArray(out, "CONNECTED_MG", w.connectedMG, 8, 8);
    printIntArray(out, "CONNECTED_EG", w.connectedEG, 8, 8);
    out << "\n";

    printIntArray(out, "PASSED_MG", w.passedMG, 8, 8);
    printIntArray(out, "PASSED_EG", w.passedEG, 8, 8);
    printIntArray(out, "PASSED_PROTECTED_MG", w.passedProtectedMG, 8, 8);
    printIntArray(out, "PASSED_PROTECTED_EG", w.passedProtectedEG, 8, 8);
    printIntArray(out, "CANDIDATE_PASSED_MG", w.candidatePassedMG, 8, 8);
    printIntArray(out, "CANDIDATE_PASSED_EG", w.candidatePassedEG, 8, 8);
    out << "\n";

    printIntArray(out, "PASSED_FREE_MG", w.passedFreeMG, 8, 8);
    printIntArray(out, "PASSED_FREE_EG", w.passedFreeEG, 8, 8);
    printIntArray(out, "PASSED_BLOCKADED_MG", w.passedBlockadedMG, 8, 8);
    printIntArray(out, "PASSED_BLOCKADED_EG", w.passedBlockadedEG, 8, 8);
    out << "constexpr int PASSED_FRIENDLY_KING_DIST_EG = " << w.passedFriendlyKingDistEG << ";\n";
    out << "constexpr int PASSED_ENEMY_KING_DIST_EG = " << w.passedEnemyKingDistEG << ";\n";
    out << "constexpr int PASSED_ROOK_BEHIND_FRIENDLY_MG = " << w.passedRookBehindFriendlyMG << ";\n";
    out << "constexpr int PASSED_ROOK_BEHIND_FRIENDLY_EG = " << w.passedRookBehindFriendlyEG << ";\n";
    out << "constexpr int PASSED_ROOK_BEHIND_ENEMY_MG = " << w.passedRookBehindEnemyMG << ";\n";
    out << "constexpr int PASSED_ROOK_BEHIND_ENEMY_EG = " << w.passedRookBehindEnemyEG << ";\n";
    out << "constexpr int PASSED_UNSTOPPABLE_EG = " << w.passedUnstoppableEG << ";\n\n";

    printIntArray(out, "KNIGHT_MOB_MG", w.knightMobMG, 9, 9);
    printIntArray(out, "KNIGHT_MOB_EG", w.knightMobEG, 9, 9);
    printIntArray(out, "BISHOP_MOB_MG", w.bishopMobMG, 14, 14);
    printIntArray(out, "BISHOP_MOB_EG", w.bishopMobEG, 14, 14);
    printIntArray(out, "ROOK_MOB_MG", w.rookMobMG, 15, 15);
    printIntArray(out, "ROOK_MOB_EG", w.rookMobEG, 15, 15);
    printIntArray(out, "QUEEN_MOB_MG", w.queenMobMG, 28, 14, 3);
    printIntArray(out, "QUEEN_MOB_EG", w.queenMobEG, 28, 14, 3);
    out << "\n";

    out << "constexpr int BISHOP_PAIR_MG = " << w.bishopPairMG << ";\n";
    out << "constexpr int BISHOP_PAIR_EG = " << w.bishopPairEG << ";\n";
    out << "constexpr int BAD_BISHOP_MG = " << w.badBishopMG << ";\n";
    out << "constexpr int BAD_BISHOP_EG = " << w.badBishopEG << ";\n";
    out << "constexpr int KNIGHT_OUTPOST_SUPP_MG = " << w.knightOutpostSupportedMG << ";\n";
    out << "constexpr int KNIGHT_OUTPOST_SUPP_EG = " << w.knightOutpostSupportedEG << ";\n";
    out << "constexpr int KNIGHT_OUTPOST_UNSUPP_MG = " << w.knightOutpostUnsupportedMG << ";\n";
    out << "constexpr int KNIGHT_OUTPOST_UNSUPP_EG = " << w.knightOutpostUnsupportedEG << ";\n";
    out << "constexpr int BISHOP_OUTPOST_SUPP_MG = " << w.bishopOutpostSupportedMG << ";\n";
    out << "constexpr int BISHOP_OUTPOST_SUPP_EG = " << w.bishopOutpostSupportedEG << ";\n";
    out << "constexpr int ROOK_OPEN_MG = " << w.rookOpenMG << ";\n";
    out << "constexpr int ROOK_OPEN_EG = " << w.rookOpenEG << ";\n";
    out << "constexpr int ROOK_SEMI_OPEN_MG = " << w.rookSemiOpenMG << ";\n";
    out << "constexpr int ROOK_SEMI_OPEN_EG = " << w.rookSemiOpenEG << ";\n";
    out << "constexpr int ROOK_ON_7TH_MG = " << w.rookOn7thMG << ";\n";
    out << "constexpr int ROOK_ON_7TH_EG = " << w.rookOn7thEG << ";\n";
    out << "constexpr int ROOK_CONNECTED_MG = " << w.rookConnectedMG << ";\n";
    out << "constexpr int ROOK_CONNECTED_EG = " << w.rookConnectedEG << ";\n";
    out << "constexpr int ROOK_TRAPPED_MG = " << w.rookTrappedMG << ";\n";
    out << "constexpr int ROOK_TRAPPED_EG = " << w.rookTrappedEG << ";\n\n";

    out << "constexpr int KING_SHIELD_PAWN_MG = " << w.kingShieldPawnMG << ";\n";
    out << "constexpr int KING_OPEN_FILE_MG = " << w.kingOpenFileMG << ";\n";
    printIntArray(out, "SHELTER_RANK_MG", w.shelterRankMG, 4, 4);
    printIntArray(out, "STORM_UNBLOCKED_MG", w.stormUnblockedMG, 8, 8);
    printIntArray(out, "STORM_BLOCKED_MG", w.stormBlockedMG, 8, 8);
    out << "\n";

    printIntArray(out, "KING_ATTACK_WEIGHT", w.kingAttackWeight, 4, 4);
    out << "constexpr int KING_WEAK_RING_WEIGHT = " << w.kingWeakRingWeight << ";\n";
    printIntArray(out, "KING_SAFE_CHECK_WEIGHT", w.kingSafeCheckWeight, 4, 4);
    out << "constexpr int KING_QUEENLESS_DISCOUNT = " << w.kingQueenlessDiscount << ";\n";
    out << "constexpr int KING_DANGER_DIV = " << w.kingDangerDiv << ";\n";
    out << "constexpr int KING_MAX_DANGER = " << w.kingMaxDanger << ";\n\n";

    out << "constexpr int THREAT_PAWN_MINOR_MG = " << w.threatPawnMinorMG << ";\n";
    out << "constexpr int THREAT_PAWN_MINOR_EG = " << w.threatPawnMinorEG << ";\n";
    out << "constexpr int THREAT_PAWN_ROOK_MG = " << w.threatPawnRookMG << ";\n";
    out << "constexpr int THREAT_PAWN_ROOK_EG = " << w.threatPawnRookEG << ";\n";
    out << "constexpr int THREAT_PAWN_QUEEN_MG = " << w.threatPawnQueenMG << ";\n";
    out << "constexpr int THREAT_PAWN_QUEEN_EG = " << w.threatPawnQueenEG << ";\n";
    out << "constexpr int THREAT_MINOR_ROOK_MG = " << w.threatMinorRookMG << ";\n";
    out << "constexpr int THREAT_MINOR_ROOK_EG = " << w.threatMinorRookEG << ";\n";
    out << "constexpr int THREAT_MINOR_QUEEN_MG = " << w.threatMinorQueenMG << ";\n";
    out << "constexpr int THREAT_MINOR_QUEEN_EG = " << w.threatMinorQueenEG << ";\n";
    out << "constexpr int THREAT_ROOK_QUEEN_MG = " << w.threatRookQueenMG << ";\n";
    out << "constexpr int THREAT_ROOK_QUEEN_EG = " << w.threatRookQueenEG << ";\n";
    out << "constexpr int THREAT_HANGING_MG = " << w.threatHangingMG << ";\n";
    out << "constexpr int THREAT_HANGING_EG = " << w.threatHangingEG << ";\n";
    out << "constexpr int THREAT_PAWN_PUSH_MG = " << w.threatPawnPushMG << ";\n";
    out << "constexpr int THREAT_PAWN_PUSH_EG = " << w.threatPawnPushEG << ";\n\n";

    out << "constexpr int SPACE_MG = " << w.spaceMG << ";\n\n";

    out << "constexpr int SCALE_OCB_PURE = " << w.scaleOCBPure << ";\n";
    out << "constexpr int SCALE_OCB_ROOKS = " << w.scaleOCBRooks << ";\n";
    out << "constexpr int SCALE_KR_VS_KMINOR = " << w.scaleKRvKMinor << ";\n";
    out << "constexpr int MOPUP_CMD_WEIGHT = " << w.mopupCmdWeight << ";\n";
    out << "constexpr int MOPUP_PROX_WEIGHT = " << w.mopupProxWeight << ";\n\n";

    out << "} // namespace Defaults\n\n";

    // Preserve EvalWeights and LinearParamOffset verbatim by reading them from existing src/eval_params.h
    std::ifstream orig("src/eval_params.h");
    std::string line;
    bool copy = false;
    while (std::getline(orig, line)) {
        if (line.find("struct EvalWeights {") != std::string::npos) {
            copy = true;
        }
        if (copy) {
            out << line << "\n";
        }
    }
    if (!copy) {
        std::cerr << "Warning: failed to copy struct EvalWeights trailer from src/eval_params.h!\n";
    }
    out.close();
}

static void runAdam(std::vector<double>& params, const std::vector<double>& prior,
                    const std::vector<double>& reg, const std::vector<bool>& frozen,
                    const std::vector<Sample>& samples, size_t nTrain,
                    const KSAndScale& ks, double K, int epochs, double initLr, int numThreads,
                    std::vector<double>& bestParams, double& bestValMSE) {
    const int P = NUM_LINEAR_PARAMS;
    const double kScale = K * std::log(10.0) / 400.0;
    const double beta1 = 0.9, beta2 = 0.999, eps = 1e-8;

    std::vector<double> m(P, 0.0), v(P, 0.0);
    std::vector<std::vector<double>> localGrads(static_cast<size_t>(numThreads), std::vector<double>(P, 0.0));
    std::vector<double> grad(P, 0.0);

    double lr = initLr;
    double bestSeenVal = computeMSE(samples, nTrain, samples.size(), params, ks, K, true, numThreads);
    bestParams = params;
    int stale = 0;
    int totalStale = 0;

    for (int epoch = 1; epoch <= epochs; ++epoch) {
        std::vector<std::thread> threads;
        for (int t = 0; t < numThreads; ++t) {
            size_t s0 = (nTrain * static_cast<size_t>(t)) / static_cast<size_t>(numThreads);
            size_t s1 = (nTrain * static_cast<size_t>(t + 1)) / static_cast<size_t>(numThreads);
            threads.emplace_back([&, t, s0, s1]() {
                auto& g = localGrads[static_cast<size_t>(t)];
                std::fill(g.begin(), g.end(), 0.0);
                for (size_t i = s0; i < s1; ++i) {
                    const Sample& s = samples[i];
                    if (sampleScale(s, ks) == 0) continue;
                    double mg = 0.0, eg = 0.0;
                    for (const auto& tm : s.mgTerms) mg += tm.coeff * params[tm.idx];
                    for (const auto& tm : s.egTerms) eg += tm.coeff * params[tm.idx];
                    mg += computeKingDangerOne(0, s, ks) - computeKingDangerOne(1, s, ks);
                    double sc = (mg * s.mgPhase + eg * s.egPhase) / 24.0;
                    sc += s.mopupCmd * ks.mopupCmdWeight + s.mopupProx * ks.mopupProxWeight;
                    double scScale = sampleScale(s, ks) / 128.0;
                    sc *= scScale;
                    double sig = sigmoid(K, sc);
                    double dLoss = 2.0 * (sig - s.target) * sig * (1.0 - sig) * kScale;
                    double mgFactor = dLoss * (s.mgPhase / 24.0) * scScale;
                    double egFactor = dLoss * (s.egPhase / 24.0) * scScale;
                    for (const auto& tm : s.mgTerms) g[tm.idx] += mgFactor * tm.coeff;
                    for (const auto& tm : s.egTerms) g[tm.idx] += egFactor * tm.coeff;
                }
            });
        }
        for (auto& th : threads) th.join();

        double invN = 1.0 / static_cast<double>(nTrain);
        for (int j = 0; j < P; ++j) {
            if (frozen[j]) {
                grad[j] = 0.0;
                continue;
            }
            double sum = 0.0;
            for (int t = 0; t < numThreads; ++t) sum += localGrads[static_cast<size_t>(t)][j];
            grad[j] = sum * invN + 2.0 * reg[j] * (params[j] - prior[j]);
        }

        double b1c = 1.0 - std::pow(beta1, epoch);
        double b2c = 1.0 - std::pow(beta2, epoch);
        for (int j = 0; j < P; ++j) {
            if (frozen[j]) continue;
            m[j] = beta1 * m[j] + (1.0 - beta1) * grad[j];
            v[j] = beta2 * v[j] + (1.0 - beta2) * grad[j] * grad[j];
            double mHat = m[j] / b1c;
            double vHat = v[j] / b2c;
            params[j] -= lr * mHat / (std::sqrt(vHat) + eps);
        }

        if (epoch % 5 == 0 || epoch == epochs || epoch == 1) {
            double trMSE = computeMSE(samples, 0, nTrain, params, ks, K, true, numThreads);
            double vaMSE = computeMSE(samples, nTrain, samples.size(), params, ks, K, true, numThreads);
            double wdlVal = computeMSE(samples, nTrain, samples.size(), params, ks, K, false, numThreads);
            if (vaMSE < bestSeenVal - 1e-8) {
                bestSeenVal = vaMSE;
                bestParams = params;
                stale = 0;
                totalStale = 0;
            } else {
                stale += 5;
                totalStale += 5;
                if (stale >= 15) {
                    lr *= 0.5;
                    stale = 0;
                }
            }
            std::cout << "  epoch " << std::setw(3) << epoch
                      << " lr=" << std::fixed << std::setprecision(3) << lr
                      << " train=" << std::setprecision(7) << trMSE
                      << " val=" << vaMSE
                      << " wdl_val=" << wdlVal << "\n";
            if (totalStale >= 50 || lr < 0.02) {
                std::cout << "  early stop at epoch " << epoch << "\n";
                break;
            }
        }
    }
    bestValMSE = bestSeenVal;
}

int main(int argc, char** argv) {
    std::string dataPath = "/tmp/voraxis_texel.epd";
    std::string outHeader;
    double wdlWeight = 0.6;
    double l2Base = 1e-6;
    double lr = 1.5;
    int epochs = 250;
    int numThreads = 4;
    int seed = 42;
    size_t maxPositions = 0;
    bool zeroLegacyShelter = false;
    bool tuneKingDanger = true;
    bool tuneScaling = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--data" && i + 1 < argc) dataPath = argv[++i];
        else if (arg == "--out-header" && i + 1 < argc) outHeader = argv[++i];
        else if (arg == "--wdl-weight" && i + 1 < argc) wdlWeight = std::atof(argv[++i]);
        else if (arg == "--l2" && i + 1 < argc) l2Base = std::atof(argv[++i]);
        else if (arg == "--lr" && i + 1 < argc) lr = std::atof(argv[++i]);
        else if (arg == "--epochs" && i + 1 < argc) epochs = std::atoi(argv[++i]);
        else if (arg == "--threads" && i + 1 < argc) numThreads = std::max(1, std::atoi(argv[++i]));
        else if (arg == "--seed" && i + 1 < argc) seed = std::atoi(argv[++i]);
        else if (arg == "--max-positions" && i + 1 < argc) maxPositions = std::strtoull(argv[++i], nullptr, 10);
        else if (arg == "--zero-legacy-shelter") zeroLegacyShelter = true;
        else if (arg == "--no-king-danger") tuneKingDanger = false;
        else if (arg == "--no-scaling") tuneScaling = false;
    }

    Movegen::initAttackTables();
    Board::initZobrist();
    Evaluate::init();

    const EvalWeights& defW = getDefaultWeights();
    std::vector<double> initParams;
    packWeights(defW, initParams);
    KSAndScale initKS;
    initKS.fromWeights(defW);

    std::ifstream in(dataPath);
    if (!in.is_open()) {
        std::cerr << "Failed to open dataset: " << dataPath << "\n";
        return 1;
    }

    auto t0 = std::chrono::steady_clock::now();
    std::vector<Sample> samples;
    std::string line;
    Board board;
    size_t verifyChecked = 0;

    while (std::getline(in, line)) {
        if (line.empty()) continue;
        size_t p1 = line.find('|');
        size_t p2 = (p1 != std::string::npos) ? line.find('|', p1 + 1) : std::string::npos;
        if (p1 == std::string::npos || p2 == std::string::npos) continue;

        std::string fen = line.substr(0, p1);
        while (!fen.empty() && fen.back() == ' ') fen.pop_back();
        double cp = std::atof(line.substr(p1 + 1, p2 - p1 - 1).c_str());
        double wdl = std::atof(line.substr(p2 + 1).c_str());

        if (!board.loadFEN(fen)) continue;
        EvalTrace tr;
        int exactEval = Evaluate::evaluate(board, defW, nullptr, &tr);

        Sample s;
        extractSample(board, tr, cp, wdl, s);

        if (verifyChecked < 500) {
            double sparseEval = evalSample(s, initParams, initKS);
            int truncEval = static_cast<int>(sparseEval + (sparseEval >= 0.0 ? 1e-9 : -1e-9));
            if (truncEval != exactEval && std::abs(sparseEval - exactEval) > 1.0 + 1e-6) {
                std::cerr << "FATAL sparse trace mismatch on " << fen
                          << ": sparse=" << sparseEval << " exact=" << exactEval << "\n";
                return 1;
            }
            verifyChecked++;
        }

        samples.push_back(std::move(s));
        if (maxPositions > 0 && samples.size() >= maxPositions) break;
    }
    in.close();

    if (samples.size() < 100) {
        std::cerr << "Too few samples loaded: " << samples.size() << "\n";
        return 1;
    }

    double loadSecs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "Loaded " << samples.size() << " positions in " << std::fixed << std::setprecision(1)
              << loadSecs << "s (verified " << verifyChecked << " sparse traces exact)\n";

    std::mt19937 rng(static_cast<unsigned int>(seed));
    std::shuffle(samples.begin(), samples.end(), rng);
    size_t nTrain = (samples.size() * 9) / 10;
    size_t nVal = samples.size() - nTrain;

    double K = findOptimalK(samples, 0, nTrain, initParams, initKS, numThreads);
    for (auto& s : samples) {
        s.target = wdlWeight * s.wdl + (1.0 - wdlWeight) * sigmoid(K, s.searchCp);
    }

    double baseTrBlended = computeMSE(samples, 0, nTrain, initParams, initKS, K, true, numThreads);
    double baseVaBlended = computeMSE(samples, nTrain, samples.size(), initParams, initKS, K, true, numThreads);
    double baseTrWdl = computeMSE(samples, 0, nTrain, initParams, initKS, K, false, numThreads);
    double baseVaWdl = computeMSE(samples, nTrain, samples.size(), initParams, initKS, K, false, numThreads);

    std::cout << "Dataset split: train=" << nTrain << " val=" << nVal
              << " wdl_weight=" << std::setprecision(2) << wdlWeight
              << " fixed_K=" << std::setprecision(5) << K << "\n";
    std::cout << "Baseline MSE: train=" << std::setprecision(7) << baseTrBlended
              << " val=" << baseVaBlended
              << " | pure-WDL train=" << baseTrWdl
              << " val=" << baseVaWdl << "\n";

    std::vector<int> freq(NUM_LINEAR_PARAMS, 0);
    for (size_t i = 0; i < nTrain; ++i) {
        for (const auto& tm : samples[i].mgTerms) freq[tm.idx]++;
        for (const auto& tm : samples[i].egTerms) freq[tm.idx]++;
    }

    std::vector<double> reg(NUM_LINEAR_PARAMS, l2Base);
    std::vector<double> prior(NUM_LINEAR_PARAMS, 0.0);
    std::vector<bool> frozen(NUM_LINEAR_PARAMS, false);

    // Freeze impossible pawn PST squares (ranks 1 and 8) and rank 0/7 pawn arrays
    for (int f = 0; f < 8; ++f) {
        frozen[LP_PST_MG + PAWN * 64 + f] = true;
        frozen[LP_PST_MG + PAWN * 64 + 56 + f] = true;
        frozen[LP_PST_EG + PAWN * 64 + f] = true;
        frozen[LP_PST_EG + PAWN * 64 + 56 + f] = true;
    }
    for (int r : {0, 7}) {
        frozen[LP_PHALANX_MG + r] = frozen[LP_PHALANX_EG + r] = true;
        frozen[LP_CONNECTED_MG + r] = frozen[LP_CONNECTED_EG + r] = true;
        frozen[LP_PASSED_MG + r] = frozen[LP_PASSED_EG + r] = true;
        frozen[LP_PASSED_PROTECTED_MG + r] = frozen[LP_PASSED_PROTECTED_EG + r] = true;
        frozen[LP_CANDIDATE_PASSED_MG + r] = frozen[LP_CANDIDATE_PASSED_EG + r] = true;
        frozen[LP_PASSED_FREE_MG + r] = frozen[LP_PASSED_FREE_EG + r] = true;
        frozen[LP_PASSED_BLOCKADED_MG + r] = frozen[LP_PASSED_BLOCKADED_EG + r] = true;
        frozen[LP_STORM_UNBLOCKED_MG + r] = frozen[LP_STORM_BLOCKED_MG + r] = true;
    }

    // Stronger L2 for sparse features; anchor material mildly to baseline scale
    for (int j = 0; j < NUM_LINEAR_PARAMS; ++j) {
        if (freq[j] == 0) {
            frozen[j] = true;
            continue;
        }
        reg[j] = l2Base * (1.0 + 200.0 / (static_cast<double>(freq[j]) + 10.0));
        if (j >= LP_MATERIAL_MG && j < LP_MATERIAL_EG + 5) {
            prior[j] = initParams[j];
            reg[j] = l2Base * 0.25;
        } else if (j >= LP_PST_MG && j < LP_PST_EG + 6 * 64) {
            prior[j] = 0.0;
            reg[j] = l2Base * (1.5 + 300.0 / (static_cast<double>(freq[j]) + 10.0));
        }
    }

    std::vector<double> params = initParams;
    KSAndScale ks = initKS;

    if (zeroLegacyShelter) {
        params[LP_KING_SHIELD_PAWN_MG] = 0.0;
        params[LP_KING_OPEN_FILE_MG] = 0.0;
        frozen[LP_KING_SHIELD_PAWN_MG] = true;
        frozen[LP_KING_OPEN_FILE_MG] = true;
        std::cout << "Legacy king shelter/open-file zeroed and frozen.\n";
    }

    std::cout << "\n--- Pass 1: Linear Adam ---\n";
    std::vector<double> bestParams;
    double bestVal = 1.0;
    runAdam(params, prior, reg, frozen, samples, nTrain, ks, K, epochs, lr, numThreads, bestParams, bestVal);
    params = bestParams;

    if (tuneKingDanger) {
        std::cout << "\n--- Pass 2: Nonlinear King Safety Coordinate Search ---\n";
        double curTrain = computeMSE(samples, 0, nTrain, params, ks, K, true, numThreads);
        auto tryUpdate = [&](int& field, int cand) {
            int old = field;
            field = cand;
            double m = computeMSE(samples, 0, nTrain, params, ks, K, true, numThreads);
            if (m < curTrain - 1e-8) {
                curTrain = m;
                return true;
            }
            field = old;
            return false;
        };

        KSAndScale candKS = ks;
        int bestMax = 0, bestDiv = ks.kingDangerDiv;
        double bestM = curTrain;
        for (int md : {0, 100, 150, 225, 325, 450, 650}) {
            for (int dv : {12, 18, 25, 35, 50, 75, 110, 160}) {
                candKS.kingMaxDanger = md;
                candKS.kingDangerDiv = dv;
                double m = computeMSE(samples, 0, nTrain, params, candKS, K, true, numThreads);
                if (m < bestM - 1e-8) {
                    bestM = m;
                    bestMax = md;
                    bestDiv = dv;
                }
            }
        }
        ks.kingMaxDanger = bestMax;
        ks.kingDangerDiv = bestDiv;
        curTrain = bestM;

        if (ks.kingMaxDanger > 0) {
            for (int round = 0; round < 3; ++round) {
                bool improved = false;
                for (int i = 0; i < 4; ++i) {
                    if (tryUpdate(ks.kingAttackWeight[i], std::min(10, ks.kingAttackWeight[i] + 1))) improved = true;
                    else if (ks.kingAttackWeight[i] > 0 && tryUpdate(ks.kingAttackWeight[i], ks.kingAttackWeight[i] - 1)) improved = true;

                    if (tryUpdate(ks.kingSafeCheckWeight[i], std::min(8, ks.kingSafeCheckWeight[i] + 1))) improved = true;
                    else if (ks.kingSafeCheckWeight[i] > 0 && tryUpdate(ks.kingSafeCheckWeight[i], ks.kingSafeCheckWeight[i] - 1)) improved = true;
                }
                if (tryUpdate(ks.kingWeakRingWeight, std::min(6, ks.kingWeakRingWeight + 1))) improved = true;
                else if (ks.kingWeakRingWeight > 0 && tryUpdate(ks.kingWeakRingWeight, ks.kingWeakRingWeight - 1)) improved = true;

                for (int qd : {0, 25, 40, 50, 65, 80, 100}) {
                    if (tryUpdate(ks.kingQueenlessDiscount, qd)) improved = true;
                }
                for (int dv : {30, 45, 60, 80, 100, 130, 170, 220}) {
                    if (tryUpdate(ks.kingDangerDiv, dv)) improved = true;
                }
                if (!improved) break;
            }
        }
        std::cout << "  KS: maxDanger=" << ks.kingMaxDanger << " div=" << ks.kingDangerDiv
                  << " att={" << ks.kingAttackWeight[0] << "," << ks.kingAttackWeight[1]
                  << "," << ks.kingAttackWeight[2] << "," << ks.kingAttackWeight[3] << "}"
                  << " weak=" << ks.kingWeakRingWeight
                  << " chk={" << ks.kingSafeCheckWeight[0] << "," << ks.kingSafeCheckWeight[1]
                  << "," << ks.kingSafeCheckWeight[2] << "," << ks.kingSafeCheckWeight[3] << "}"
                  << " qDisc=" << ks.kingQueenlessDiscount
                  << " train=" << std::setprecision(7) << curTrain << "\n";

        if (ks.kingMaxDanger > 0) {
            std::cout << "\n--- Pass 3: Linear Adam Polish (with active king safety) ---\n";
            std::vector<double> polishBest;
            double polishVal = 1.0;
            runAdam(params, prior, reg, frozen, samples, nTrain, ks, K, 60, std::min(0.4, lr * 0.3), numThreads, polishBest, polishVal);
            params = polishBest;
        }
    }

    if (tuneScaling) {
        std::cout << "\n--- Pass 4: Endgame Scaling Grid Search ---\n";
        double curTrain = computeMSE(samples, 0, nTrain, params, ks, K, true, numThreads);
        auto tryScale = [&](int& field) {
            int best = field;
            for (int v : {32, 48, 64, 80, 96, 112, 128}) {
                field = v;
                double m = computeMSE(samples, 0, nTrain, params, ks, K, true, numThreads);
                if (m < curTrain - 1e-8) {
                    curTrain = m;
                    best = v;
                }
            }
            field = best;
        };
        tryScale(ks.scaleOCBPure);
        tryScale(ks.scaleOCBRooks);
        tryScale(ks.scaleKRvKMinor);
        std::cout << "  Scale: OCB_PURE=" << ks.scaleOCBPure
                  << " OCB_ROOKS=" << ks.scaleOCBRooks
                  << " KR_VS_KMINOR=" << ks.scaleKRvKMinor << "\n";
    }

    // Evaluate exact rounded integer EvalWeights
    EvalWeights tunedW = defW;
    unpackWeights(params, ks, tunedW);
    std::vector<double> roundedParams;
    packWeights(tunedW, roundedParams);

    double finTrBlended = computeMSE(samples, 0, nTrain, roundedParams, ks, K, true, numThreads);
    double finVaBlended = computeMSE(samples, nTrain, samples.size(), roundedParams, ks, K, true, numThreads);
    double finTrWdl = computeMSE(samples, 0, nTrain, roundedParams, ks, K, false, numThreads);
    double finVaWdl = computeMSE(samples, nTrain, samples.size(), roundedParams, ks, K, false, numThreads);

    std::cout << "\n=== Summary (exact rounded integers) ===\n";
    std::cout << "Baseline blended train/val: " << std::setprecision(7) << baseTrBlended << " / " << baseVaBlended << "\n";
    std::cout << "Tuned    blended train/val: " << finTrBlended << " / " << finVaBlended
              << " (delta val " << std::showpos << (finVaBlended - baseVaBlended) << std::noshowpos << ")\n";
    std::cout << "Baseline WDL     train/val: " << baseTrWdl << " / " << baseVaWdl << "\n";
    std::cout << "Tuned    WDL     train/val: " << finTrWdl << " / " << finVaWdl
              << " (delta val " << std::showpos << (finVaWdl - baseVaWdl) << std::noshowpos << ")\n";

    std::cout << "Material MG: P=" << tunedW.materialMG[0] << " N=" << tunedW.materialMG[1]
              << " B=" << tunedW.materialMG[2] << " R=" << tunedW.materialMG[3]
              << " Q=" << tunedW.materialMG[4] << "\n";
    std::cout << "Material EG: P=" << tunedW.materialEG[0] << " N=" << tunedW.materialEG[1]
              << " B=" << tunedW.materialEG[2] << " R=" << tunedW.materialEG[3]
              << " Q=" << tunedW.materialEG[4] << "\n";
    std::cout << "Tempo MG/EG: " << tunedW.tempoMG << "/" << tunedW.tempoEG
              << " | BishopPair MG/EG: " << tunedW.bishopPairMG << "/" << tunedW.bishopPairEG
              << " | Space MG: " << tunedW.spaceMG << "\n";
    std::cout << "Isolated MG/EG: " << tunedW.isolatedMG << "/" << tunedW.isolatedEG
              << " | Doubled MG/EG: " << tunedW.doubledMG << "/" << tunedW.doubledEG
              << " | Backward MG/EG: " << tunedW.backwardMG << "/" << tunedW.backwardEG << "\n";
    std::cout << "Passed MG: ";
    for (int r = 1; r <= 6; ++r) std::cout << tunedW.passedMG[r] << " ";
    std::cout << "| EG: ";
    for (int r = 1; r <= 6; ++r) std::cout << tunedW.passedEG[r] << " ";
    std::cout << "\n";

    std::vector<std::pair<double, int>> shifts;
    for (int j = 0; j < NUM_LINEAR_PARAMS; ++j) {
        shifts.push_back({std::abs(roundedParams[j] - initParams[j]), j});
    }
    std::sort(shifts.rbegin(), shifts.rend());
    std::cout << "Top 10 linear param shifts (idx: old -> new):\n";
    for (int k = 0; k < 10 && k < static_cast<int>(shifts.size()); ++k) {
        int j = shifts[k].second;
        std::cout << "  idx=" << j << ": " << initParams[j] << " -> " << roundedParams[j]
                  << " (freq=" << freq[j] << ")\n";
    }

    if (!outHeader.empty()) {
        emitEvalParamsHeader(outHeader, tunedW);
        std::cout << "Wrote tuned header to " << outHeader << "\n";
    }
    return 0;
}
