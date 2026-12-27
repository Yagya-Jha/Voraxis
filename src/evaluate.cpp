#include "evaluate.h"
#include "movegen.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <sstream>

namespace Voraxis {
namespace Evaluate {

static constexpr uint64_t FILE_A = 0x0101010101010101ULL;
static constexpr uint64_t FILE_H = 0x8080808080808080ULL;
static constexpr uint64_t DARK_SQUARES = 0xAA55AA55AA55AA55ULL;
static constexpr uint64_t CENTER_FILES = 0x3C3C3C3C3C3C3C3CULL; // C..F

static uint64_t fileMask[8];
static uint64_t rankMask[8];
static uint64_t passedPawnMask[2][64];
static uint64_t isolatedPawnMask[8];
static uint64_t backwardSupportMask[2][64];
static uint8_t centerManhattan[64];
static bool evalInitialized = false;
static EvalWeights g_defaultWeights;

PawnTable::PawnTable() : entries(std::make_unique<PawnEntry[]>(PAWN_TABLE_SIZE)) {}

void PawnTable::clear() {
    if (entries) {
        std::fill_n(entries.get(), PAWN_TABLE_SIZE, PawnEntry{});
    }
}

static inline int makePiece(int color, int type) {
    return color * 6 + type;
}

void init() {
    if (evalInitialized) return;

    g_defaultWeights.loadDefaults();

    for (int f = 0; f < 8; ++f) {
        fileMask[f] = FILE_A << f;
        isolatedPawnMask[f] = (f > 0 ? (FILE_A << (f - 1)) : 0ULL) |
                              (f < 7 ? (FILE_A << (f + 1)) : 0ULL);
    }

    for (int r = 0; r < 8; ++r) {
        rankMask[r] = 0xFFULL << (r * 8);
    }

    for (int sq = 0; sq < 64; ++sq) {
        int f = squareFile(sq);
        int r = squareRank(sq);

        uint64_t files = isolatedPawnMask[f] | fileMask[f];

        uint64_t whiteFrontRanks = 0ULL;
        for (int nextR = r + 1; nextR < 8; ++nextR) whiteFrontRanks |= rankMask[nextR];
        passedPawnMask[WHITE][sq] = files & whiteFrontRanks;

        uint64_t blackFrontRanks = 0ULL;
        for (int prevR = r - 1; prevR >= 0; --prevR) blackFrontRanks |= rankMask[prevR];
        passedPawnMask[BLACK][sq] = files & blackFrontRanks;

        uint64_t whiteBackRanks = 0ULL;
        for (int br = 0; br <= r; ++br) whiteBackRanks |= rankMask[br];
        backwardSupportMask[WHITE][sq] = isolatedPawnMask[f] & whiteBackRanks;

        uint64_t blackBackRanks = 0ULL;
        for (int br = r; br < 8; ++br) blackBackRanks |= rankMask[br];
        backwardSupportMask[BLACK][sq] = isolatedPawnMask[f] & blackBackRanks;

        int fd = std::max(3 - f, f - 4);
        int rd = std::max(3 - r, r - 4);
        centerManhattan[sq] = static_cast<uint8_t>(fd + rd);
    }

    evalInitialized = true;
}

const EvalWeights& getDefaultWeights() {
    if (!evalInitialized) init();
    return g_defaultWeights;
}

static inline int chebyshevDist(int s1, int s2) {
    return std::max(std::abs(squareFile(s1) - squareFile(s2)),
                    std::abs(squareRank(s1) - squareRank(s2)));
}

static inline int manhattanDist(int s1, int s2) {
    return std::abs(squareFile(s1) - squareFile(s2)) +
           std::abs(squareRank(s1) - squareRank(s2));
}

static inline uint64_t whitePawnAttacks(uint64_t pawns) {
    return ((pawns << 7) & ~FILE_H) | ((pawns << 9) & ~FILE_A);
}

static inline uint64_t blackPawnAttacks(uint64_t pawns) {
    return ((pawns >> 7) & ~FILE_A) | ((pawns >> 9) & ~FILE_H);
}

static inline uint64_t computePinnedBB(const Board& board, int kingSq, int side) {
    if (kingSq == SQ_NONE) return 0ULL;
    int enemy = side ^ 1;
    uint64_t enemyOcc = board.occBB[enemy];
    uint64_t myOcc = board.occBB[side];
    uint64_t enemyRQ = board.pieceBB[makePiece(enemy, ROOK)] | board.pieceBB[makePiece(enemy, QUEEN)];
    uint64_t enemyBQ = board.pieceBB[makePiece(enemy, BISHOP)] | board.pieceBB[makePiece(enemy, QUEEN)];

    uint64_t pinners = (Movegen::getRookAttacks(kingSq, enemyOcc) & enemyRQ) |
                       (Movegen::getBishopAttacks(kingSq, enemyOcc) & enemyBQ);
    uint64_t pinned = 0ULL;
    while (pinners) {
        int pSq = __builtin_ctzll(pinners);
        pinners &= pinners - 1;
        uint64_t blockers = Movegen::betweenBB[kingSq][pSq] & myOcc;
        if (blockers && (blockers & (blockers - 1)) == 0) {
            pinned |= blockers;
        }
    }
    return pinned;
}

static inline int computeKingDangerRaw(int8_t attackersCount, const int8_t attackPieceCount[4],
                                       int8_t weakRing, const int8_t safeChecks[4],
                                       uint8_t hasAttQ, const EvalWeights& w) {
    if (w.kingMaxDanger <= 0 || w.kingDangerDiv <= 0 || attackersCount < 2) {
        return 0;
    }
    int units = 0;
    for (int i = 0; i < 4; ++i) {
        units += attackPieceCount[i] * w.kingAttackWeight[i];
        units += safeChecks[i] * w.kingSafeCheckWeight[i];
    }
    units += weakRing * w.kingWeakRingWeight;
    if (!hasAttQ) {
        units = (units * w.kingQueenlessDiscount) / 100;
    }
    if (units <= 0) return 0;
    int danger = (units * units) / w.kingDangerDiv;
    return std::min(w.kingMaxDanger, danger);
}

static inline int computeKingDanger(int attIdx, const EvalTrace& t, const EvalWeights& w) {
    return computeKingDangerRaw(t.kingAttackersCount[attIdx], t.kingAttackPieceCount[attIdx],
                                t.kingWeakRing[attIdx], t.kingSafeChecks[attIdx],
                                t.hasAttackerQueen[attIdx], w);
}

static void evaluatePawns(const Board& board, const EvalWeights& w,
                          PawnEntry& out, EvalTrace* trace) {
    const uint64_t wPawns = board.pieceBB[W_PAWN];
    const uint64_t bPawns = board.pieceBB[B_PAWN];

    uint64_t wLeft = (wPawns << 7) & ~FILE_H;
    uint64_t wRight = (wPawns << 9) & ~FILE_A;
    uint64_t bRight = (bPawns >> 7) & ~FILE_A;
    uint64_t bLeft = (bPawns >> 9) & ~FILE_H;

    out.key = board.pawnKey;
    out.pawnAttacks[WHITE] = wLeft | wRight;
    out.pawnAttacks[BLACK] = bLeft | bRight;
    out.pawnAttacks2[WHITE] = wLeft & wRight;
    out.pawnAttacks2[BLACK] = bLeft & bRight;
    out.passedBB[WHITE] = 0ULL;
    out.passedBB[BLACK] = 0ULL;
    out.candidateBB[WHITE] = 0ULL;
    out.candidateBB[BLACK] = 0ULL;
    out.semiOpenMask[WHITE] = 0;
    out.semiOpenMask[BLACK] = 0;

    for (int f = 0; f < 8; ++f) {
        if ((fileMask[f] & wPawns) == 0) out.semiOpenMask[WHITE] |= static_cast<uint8_t>(1 << f);
        if ((fileMask[f] & bPawns) == 0) out.semiOpenMask[BLACK] |= static_cast<uint8_t>(1 << f);
    }

    int mg = 0;
    int eg = 0;

    for (int color = WHITE; color <= BLACK; ++color) {
        const int enemy = color ^ 1;
        const int sign = (color == WHITE) ? 1 : -1;
        const uint64_t myPawns = (color == WHITE) ? wPawns : bPawns;
        const uint64_t oppPawns = (color == WHITE) ? bPawns : wPawns;
        const uint64_t oppAtt = out.pawnAttacks[enemy];

        uint64_t bb = myPawns;
        while (bb) {
            int sq = __builtin_ctzll(bb);
            bb &= bb - 1;
            int file = squareFile(sq);
            int rank = squareRank(sq);
            int relRank = (color == WHITE) ? rank : (7 - rank);
            int pstIdx = (color == WHITE) ? (sq ^ 56) : sq;

            mg += sign * (w.materialMG[PAWN] + w.pstMG[PAWN][pstIdx]);
            eg += sign * (w.materialEG[PAWN] + w.pstEG[PAWN][pstIdx]);
            if (trace) {
                trace->material[PAWN] += static_cast<int16_t>(sign);
                trace->pst[PAWN][pstIdx] += static_cast<int16_t>(sign);
                trace->catMatPstMG += sign * (w.materialMG[PAWN] + w.pstMG[PAWN][pstIdx]);
                trace->catMatPstEG += sign * (w.materialEG[PAWN] + w.pstEG[PAWN][pstIdx]);
            }

            uint64_t sameFileAhead = passedPawnMask[color][sq] & fileMask[file];
            bool isPassed = ((passedPawnMask[color][sq] & oppPawns) == 0);
            if (isPassed) {
                out.passedBB[color] |= (1ULL << sq);
                mg += sign * w.passedMG[relRank];
                eg += sign * w.passedEG[relRank];
                if (trace) {
                    trace->passed[relRank] += static_cast<int8_t>(sign);
                    trace->catPassedMG += sign * w.passedMG[relRank];
                    trace->catPassedEG += sign * w.passedEG[relRank];
                }
                if (Movegen::getPawnAttacks(enemy, sq) & myPawns) {
                    mg += sign * w.passedProtectedMG[relRank];
                    eg += sign * w.passedProtectedEG[relRank];
                    if (trace) {
                        trace->passedProtected[relRank] += static_cast<int8_t>(sign);
                        trace->catPassedMG += sign * w.passedProtectedMG[relRank];
                        trace->catPassedEG += sign * w.passedProtectedEG[relRank];
                    }
                }
            } else if (((sameFileAhead & (myPawns | oppPawns)) == 0)) {
                uint64_t stoppers = passedPawnMask[color][sq] & isolatedPawnMask[file] & oppPawns;
                uint64_t supporters = backwardSupportMask[color][sq] & myPawns;
                if (__builtin_popcountll(supporters) >= __builtin_popcountll(stoppers)) {
                    out.candidateBB[color] |= (1ULL << sq);
                    mg += sign * w.candidatePassedMG[relRank];
                    eg += sign * w.candidatePassedEG[relRank];
                    if (trace) {
                        trace->candidatePassed[relRank] += static_cast<int8_t>(sign);
                        trace->catPawnsMG += sign * w.candidatePassedMG[relRank];
                        trace->catPawnsEG += sign * w.candidatePassedEG[relRank];
                    }
                }
            }

            bool isolated = ((isolatedPawnMask[file] & myPawns) == 0);
            if (isolated) {
                mg += sign * w.isolatedMG;
                eg += sign * w.isolatedEG;
                if (trace) {
                    trace->isolated += static_cast<int8_t>(sign);
                    trace->catPawnsMG += sign * w.isolatedMG;
                    trace->catPawnsEG += sign * w.isolatedEG;
                }
                if ((fileMask[file] & oppPawns) == 0) {
                    mg += sign * w.isolatedOpenMG;
                    eg += sign * w.isolatedOpenEG;
                    if (trace) {
                        trace->isolatedOpen += static_cast<int8_t>(sign);
                        trace->catPawnsMG += sign * w.isolatedOpenMG;
                        trace->catPawnsEG += sign * w.isolatedOpenEG;
                    }
                }
            } else if ((backwardSupportMask[color][sq] & myPawns) == 0 && relRank < 7) {
                int stopSq = (color == WHITE) ? (sq + 8) : (sq - 8);
                if (oppAtt & (1ULL << stopSq)) {
                    mg += sign * w.backwardMG;
                    eg += sign * w.backwardEG;
                    if (trace) {
                        trace->backward += static_cast<int8_t>(sign);
                        trace->catPawnsMG += sign * w.backwardMG;
                        trace->catPawnsEG += sign * w.backwardEG;
                    }
                }
            }

            if ((sameFileAhead & myPawns) != 0) {
                mg += sign * w.doubledMG;
                eg += sign * w.doubledEG;
                if (trace) {
                    trace->doubled += static_cast<int8_t>(sign);
                    trace->catPawnsMG += sign * w.doubledMG;
                    trace->catPawnsEG += sign * w.doubledEG;
                }
            }

            if ((isolatedPawnMask[file] & rankMask[rank] & myPawns) != 0) {
                mg += sign * w.phalanxMG[relRank];
                eg += sign * w.phalanxEG[relRank];
                if (trace) {
                    trace->phalanx[relRank] += static_cast<int8_t>(sign);
                    trace->catPawnsMG += sign * w.phalanxMG[relRank];
                    trace->catPawnsEG += sign * w.phalanxEG[relRank];
                }
            }

            if ((Movegen::getPawnAttacks(enemy, sq) & myPawns) != 0) {
                mg += sign * w.connectedMG[relRank];
                eg += sign * w.connectedEG[relRank];
                if (trace) {
                    trace->connected[relRank] += static_cast<int8_t>(sign);
                    trace->catPawnsMG += sign * w.connectedMG[relRank];
                    trace->catPawnsEG += sign * w.connectedEG[relRank];
                }
            }
        }
    }

    out.mgScore = static_cast<int16_t>(mg);
    out.egScore = static_cast<int16_t>(eg);
    out.valid = 1;
}

static bool isWrongColorKBPvK(const Board& board, int strongColor) {
    int weakColor = strongColor ^ 1;
    uint64_t weakNonKing = board.occBB[weakColor] & ~board.pieceBB[makePiece(weakColor, KING)];
    if (weakNonKing != 0) return false;

    if (board.pieceBB[makePiece(strongColor, QUEEN)] ||
        board.pieceBB[makePiece(strongColor, ROOK)] ||
        board.pieceBB[makePiece(strongColor, KNIGHT)]) {
        return false;
    }

    uint64_t bishops = board.pieceBB[makePiece(strongColor, BISHOP)];
    uint64_t pawns = board.pieceBB[makePiece(strongColor, PAWN)];
    if (!bishops || !pawns) return false;

    bool allRookA = (pawns & ~FILE_A) == 0;
    bool allRookH = (pawns & ~FILE_H) == 0;
    if (!allRookA && !allRookH) return false;

    bool hasDark = (bishops & DARK_SQUARES) != 0;
    bool hasLight = (bishops & ~DARK_SQUARES) != 0;
    if (hasDark && hasLight) return false;

    int promoSq = (strongColor == WHITE) ? (allRookA ? A8 : H8) : (allRookA ? A1 : H1);
    bool promoIsDark = (DARK_SQUARES & (1ULL << promoSq)) != 0;
    if (hasDark == promoIsDark) return false;

    int weakKingSq = board.getKingSquare(weakColor);
    return weakKingSq != SQ_NONE && chebyshevDist(weakKingSq, promoSq) <= 1;
}

static int computeScaleFactor(const Board& board, const EvalWeights& w) {
    const uint64_t wP = board.pieceBB[W_PAWN];
    const uint64_t bP = board.pieceBB[B_PAWN];
    const uint64_t wN = board.pieceBB[W_KNIGHT];
    const uint64_t bN = board.pieceBB[B_KNIGHT];
    const uint64_t wB = board.pieceBB[W_BISHOP];
    const uint64_t bB = board.pieceBB[B_BISHOP];
    const uint64_t wR = board.pieceBB[W_ROOK];
    const uint64_t bR = board.pieceBB[B_ROOK];
    const uint64_t wQ = board.pieceBB[W_QUEEN];
    const uint64_t bQ = board.pieceBB[B_QUEEN];

    if (isWrongColorKBPvK(board, WHITE) || isWrongColorKBPvK(board, BLACK)) {
        return 0;
    }

    if (wP == 0 && bP == 0 && wQ == 0 && bQ == 0 && wR == 0 && bR == 0) {
        int wMin = __builtin_popcountll(wN | wB);
        int bMin = __builtin_popcountll(bN | bB);
        if (wMin <= 1 && bMin <= 1) {
            return (wMin == 0 || bMin == 0) ? 0 : 16;
        }
        if ((wMin == 2 && __builtin_popcountll(wN) == 2 && bMin == 0) ||
            (bMin == 2 && __builtin_popcountll(bN) == 2 && wMin == 0)) {
            return 0;
        }
    }

    bool isOCB = (__builtin_popcountll(wB) == 1 && __builtin_popcountll(bB) == 1 &&
                  (((wB & DARK_SQUARES) != 0) != ((bB & DARK_SQUARES) != 0)));
    if (isOCB && wQ == 0 && bQ == 0 && wN == 0 && bN == 0) {
        if (wR == 0 && bR == 0) {
            return w.scaleOCBPure;
        }
        if (__builtin_popcountll(wR) == 1 && __builtin_popcountll(bR) == 1) {
            return w.scaleOCBRooks;
        }
    }

    if (wQ == 0 && bQ == 0) {
        int wMin = __builtin_popcountll(wN | wB);
        int bMin = __builtin_popcountll(bN | bB);
        int wRc = __builtin_popcountll(wR);
        int bRc = __builtin_popcountll(bR);
        if (wRc == 1 && wMin == 0 && bRc == 0 && bMin == 1 && __builtin_popcountll(wP) <= 1) {
            return w.scaleKRvKMinor;
        }
        if (bRc == 1 && bMin == 0 && wRc == 0 && wMin == 1 && __builtin_popcountll(bP) <= 1) {
            return w.scaleKRvKMinor;
        }
    }

    return 128;
}

static void computeMopup(const Board& board, int& mopupCmd, int& mopupProx) {
    mopupCmd = 0;
    mopupProx = 0;

    uint64_t wNonKing = board.occBB[WHITE] & ~board.pieceBB[W_KING];
    uint64_t bNonKing = board.occBB[BLACK] & ~board.pieceBB[B_KING];
    if (wNonKing != 0 && bNonKing != 0) return;

    int wKSq = board.getKingSquare(WHITE);
    int bKSq = board.getKingSquare(BLACK);
    if (wKSq == SQ_NONE || bKSq == SQ_NONE) return;

    for (int strong = WHITE; strong <= BLACK; ++strong) {
        int weak = strong ^ 1;
        uint64_t weakNonKing = board.occBB[weak] & ~board.pieceBB[makePiece(weak, KING)];
        if (weakNonKing != 0) continue;

        uint64_t sN = board.pieceBB[makePiece(strong, KNIGHT)];
        uint64_t sB = board.pieceBB[makePiece(strong, BISHOP)];
        uint64_t sR = board.pieceBB[makePiece(strong, ROOK)];
        uint64_t sQ = board.pieceBB[makePiece(strong, QUEEN)];
        uint64_t sP = board.pieceBB[makePiece(strong, PAWN)];

        int bCnt = __builtin_popcountll(sB);
        int nCnt = __builtin_popcountll(sN);
        bool hasMateMat = (sQ != 0) || (sR != 0) || (bCnt >= 2) || (bCnt >= 1 && nCnt >= 1);
        if (!hasMateMat) continue;

        int sign = (strong == WHITE) ? 1 : -1;
        int sKSq = (strong == WHITE) ? wKSq : bKSq;
        int wkSq = (weak == WHITE) ? wKSq : bKSq;

        int cmd = centerManhattan[wkSq];
        if (sQ == 0 && sR == 0 && sP == 0 && bCnt == 1 && nCnt == 1) {
            bool darkBishop = (sB & DARK_SQUARES) != 0;
            int c1 = darkBishop ? A1 : H1;
            int c2 = darkBishop ? H8 : A8;
            cmd = 7 - std::min(manhattanDist(wkSq, c1), manhattanDist(wkSq, c2));
        }

        int prox = 14 - manhattanDist(sKSq, wkSq);
        mopupCmd = sign * cmd;
        mopupProx = sign * prox;
        return;
    }
}

int evaluate(const Board& board, const EvalWeights& w, PawnTable* pawnTable, EvalTrace* trace) {
    if (!evalInitialized) init();

    if (trace) {
        *trace = EvalTrace{};
    }

    const uint64_t occ = board.occBB[BOTH];
    const uint64_t wPawns = board.pieceBB[W_PAWN];
    const uint64_t bPawns = board.pieceBB[B_PAWN];
    const int kingSq[2] = { board.getKingSquare(WHITE), board.getKingSquare(BLACK) };

    PawnEntry localPawnEntry;
    PawnEntry* pe = &localPawnEntry;
    bool useCache = (pawnTable != nullptr && trace == nullptr && &w == &g_defaultWeights);
    if (useCache) {
        PawnEntry& cached = pawnTable->probe(board.pawnKey);
        if (cached.valid && cached.key == board.pawnKey) {
            pe = &cached;
        } else {
            evaluatePawns(board, w, cached, nullptr);
            pe = &cached;
        }
    } else {
        evaluatePawns(board, w, localPawnEntry, trace);
    }

    int mgScore = pe->mgScore;
    int egScore = pe->egScore;
    int gamePhase = 0;
    int sidePhase[2] = {0, 0};

    const uint64_t pawnAtt[2] = { pe->pawnAttacks[WHITE], pe->pawnAttacks[BLACK] };
    const uint64_t mobArea[2] = {
        ~pawnAtt[BLACK] & ~board.occBB[WHITE],
        ~pawnAtt[WHITE] & ~board.occBB[BLACK]
    };
    const uint64_t pinnedBB[2] = {
        computePinnedBB(board, kingSq[WHITE], WHITE),
        computePinnedBB(board, kingSq[BLACK], BLACK)
    };

    uint64_t kingRing[2] = {0ULL, 0ULL};
    uint64_t kingAttBB[2] = {0ULL, 0ULL};
    for (int c = WHITE; c <= BLACK; ++c) {
        if (kingSq[c] != SQ_NONE) {
            uint64_t kAtt = Movegen::getKingAttacks(kingSq[c]);
            kingAttBB[c] = kAtt;
            uint64_t ring = kAtt | (1ULL << kingSq[c]);
            kingRing[c] = (c == WHITE) ? (ring | (ring << 8)) : (ring | (ring >> 8));
        }
    }

    uint64_t knightAttBB[2] = {0ULL, 0ULL};
    uint64_t bishopAttBB[2] = {0ULL, 0ULL};
    uint64_t rookAttBB[2] = {0ULL, 0ULL};
    uint64_t queenAttBB[2] = {0ULL, 0ULL};

    int8_t kAttackers[2] = {0, 0};
    int8_t kAttPieces[2][4] = {};

    // Per-piece attacks captured to compute safe checks once defender's allAttacks is known.
    struct PieceAttInfo {
        uint64_t att;
        uint8_t pIdx; // 0=N,1=B,2=R,3=Q
    };
    PieceAttInfo attList[2][16];
    int attCount[2] = {0, 0};

    // Knights, bishops, rooks
    for (int c = WHITE; c <= BLACK; ++c) {
        const int enemy = c ^ 1;
        const int sign = (c == WHITE) ? 1 : -1;
        const uint64_t myPawns = (c == WHITE) ? wPawns : bPawns;
        const uint64_t oppPawns = (c == WHITE) ? bPawns : wPawns;
        const uint64_t oppRing = kingRing[enemy];
        const int myKingSq = kingSq[c];
        const int oppKingSq = kingSq[enemy];
        const uint64_t myPinned = pinnedBB[c];

        // Knights
        uint64_t bb = board.pieceBB[makePiece(c, KNIGHT)];
        while (bb) {
            int sq = __builtin_ctzll(bb);
            bb &= bb - 1;
            int pstIdx = (c == WHITE) ? (sq ^ 56) : sq;
            mgScore += sign * (w.materialMG[KNIGHT] + w.pstMG[KNIGHT][pstIdx]);
            egScore += sign * (w.materialEG[KNIGHT] + w.pstEG[KNIGHT][pstIdx]);
            gamePhase += 1;
            sidePhase[c] += 1;

            uint64_t rawAtt = Movegen::getKnightAttacks(sq);
            knightAttBB[c] |= rawAtt;
            if (oppRing && (rawAtt & oppRing)) {
                kAttackers[c]++;
                kAttPieces[c][0]++;
            }
            if (attCount[c] < 16) attList[c][attCount[c]++] = {rawAtt, 0};

            int mob = (myPinned & (1ULL << sq)) ? 0 : __builtin_popcountll(rawAtt & mobArea[c]);
            mgScore += sign * w.knightMobMG[mob];
            egScore += sign * w.knightMobEG[mob];

            if (trace) {
                trace->material[KNIGHT] += static_cast<int16_t>(sign);
                trace->pst[KNIGHT][pstIdx] += static_cast<int16_t>(sign);
                trace->catMatPstMG += sign * (w.materialMG[KNIGHT] + w.pstMG[KNIGHT][pstIdx]);
                trace->catMatPstEG += sign * (w.materialEG[KNIGHT] + w.pstEG[KNIGHT][pstIdx]);
                trace->knightMob[mob] += static_cast<int8_t>(sign);
                trace->catMobilityMG += sign * w.knightMobMG[mob];
                trace->catMobilityEG += sign * w.knightMobEG[mob];
            }

            int relRank = (c == WHITE) ? squareRank(sq) : (7 - squareRank(sq));
            if (relRank >= 3 && relRank <= 5) {
                int f = squareFile(sq);
                if (!(passedPawnMask[c][sq] & isolatedPawnMask[f] & oppPawns)) {
                    if (Movegen::getPawnAttacks(enemy, sq) & myPawns) {
                        mgScore += sign * w.knightOutpostSupportedMG;
                        egScore += sign * w.knightOutpostSupportedEG;
                        if (trace) {
                            trace->knightOutpostSupported += static_cast<int8_t>(sign);
                            trace->catPiecesMG += sign * w.knightOutpostSupportedMG;
                            trace->catPiecesEG += sign * w.knightOutpostSupportedEG;
                        }
                    } else {
                        mgScore += sign * w.knightOutpostUnsupportedMG;
                        egScore += sign * w.knightOutpostUnsupportedEG;
                        if (trace) {
                            trace->knightOutpostUnsupported += static_cast<int8_t>(sign);
                            trace->catPiecesMG += sign * w.knightOutpostUnsupportedMG;
                            trace->catPiecesEG += sign * w.knightOutpostUnsupportedEG;
                        }
                    }
                }
            }
        }

        // Bishops
        uint64_t bishops = board.pieceBB[makePiece(c, BISHOP)];
        if (__builtin_popcountll(bishops) >= 2) {
            mgScore += sign * w.bishopPairMG;
            egScore += sign * w.bishopPairEG;
            if (trace) {
                trace->bishopPair += static_cast<int8_t>(sign);
                trace->catPiecesMG += sign * w.bishopPairMG;
                trace->catPiecesEG += sign * w.bishopPairEG;
            }
        }
        bb = bishops;
        while (bb) {
            int sq = __builtin_ctzll(bb);
            bb &= bb - 1;
            int pstIdx = (c == WHITE) ? (sq ^ 56) : sq;
            mgScore += sign * (w.materialMG[BISHOP] + w.pstMG[BISHOP][pstIdx]);
            egScore += sign * (w.materialEG[BISHOP] + w.pstEG[BISHOP][pstIdx]);
            gamePhase += 1;
            sidePhase[c] += 1;

            uint64_t rawAtt = Movegen::getBishopAttacks(sq, occ);
            bishopAttBB[c] |= rawAtt;
            if (oppRing && (rawAtt & oppRing)) {
                kAttackers[c]++;
                kAttPieces[c][1]++;
            }
            if (attCount[c] < 16) attList[c][attCount[c]++] = {rawAtt, 1};

            uint64_t pinRay = (myPinned & (1ULL << sq)) ? Movegen::lineBB[myKingSq][sq] : ~0ULL;
            int mob = std::min(13, __builtin_popcountll(rawAtt & mobArea[c] & pinRay));
            mgScore += sign * w.bishopMobMG[mob];
            egScore += sign * w.bishopMobEG[mob];

            uint64_t colorMask = ((DARK_SQUARES & (1ULL << sq)) != 0) ? DARK_SQUARES : ~DARK_SQUARES;
            int badCount = __builtin_popcountll(myPawns & colorMask);
            mgScore += sign * badCount * w.badBishopMG;
            egScore += sign * badCount * w.badBishopEG;

            if (trace) {
                trace->material[BISHOP] += static_cast<int16_t>(sign);
                trace->pst[BISHOP][pstIdx] += static_cast<int16_t>(sign);
                trace->catMatPstMG += sign * (w.materialMG[BISHOP] + w.pstMG[BISHOP][pstIdx]);
                trace->catMatPstEG += sign * (w.materialEG[BISHOP] + w.pstEG[BISHOP][pstIdx]);
                trace->bishopMob[mob] += static_cast<int8_t>(sign);
                trace->catMobilityMG += sign * w.bishopMobMG[mob];
                trace->catMobilityEG += sign * w.bishopMobEG[mob];
                trace->badBishop += static_cast<int8_t>(sign * badCount);
                trace->catPiecesMG += sign * badCount * w.badBishopMG;
                trace->catPiecesEG += sign * badCount * w.badBishopEG;
            }

            int relRank = (c == WHITE) ? squareRank(sq) : (7 - squareRank(sq));
            if (relRank >= 3 && relRank <= 5) {
                int f = squareFile(sq);
                if ((Movegen::getPawnAttacks(enemy, sq) & myPawns) &&
                    !(passedPawnMask[c][sq] & isolatedPawnMask[f] & oppPawns)) {
                    mgScore += sign * w.bishopOutpostSupportedMG;
                    egScore += sign * w.bishopOutpostSupportedEG;
                    if (trace) {
                        trace->bishopOutpostSupported += static_cast<int8_t>(sign);
                        trace->catPiecesMG += sign * w.bishopOutpostSupportedMG;
                        trace->catPiecesEG += sign * w.bishopOutpostSupportedEG;
                    }
                }
            }
        }

        // Rooks
        uint64_t rooks = board.pieceBB[makePiece(c, ROOK)];
        int homeRank = (c == WHITE) ? 0 : 7;
        int myKFile = (myKingSq != SQ_NONE && squareRank(myKingSq) == homeRank) ? squareFile(myKingSq) : -1;
        int opp7thRank = (c == WHITE) ? 6 : 1;
        int oppKRelRank = (oppKingSq != SQ_NONE) ? ((c == WHITE) ? squareRank(oppKingSq) : (7 - squareRank(oppKingSq))) : -1;

        bb = rooks;
        while (bb) {
            int sq = __builtin_ctzll(bb);
            bb &= bb - 1;
            int pstIdx = (c == WHITE) ? (sq ^ 56) : sq;
            mgScore += sign * (w.materialMG[ROOK] + w.pstMG[ROOK][pstIdx]);
            egScore += sign * (w.materialEG[ROOK] + w.pstEG[ROOK][pstIdx]);
            gamePhase += 2;
            sidePhase[c] += 2;

            uint64_t rawAtt = Movegen::getRookAttacks(sq, occ);
            rookAttBB[c] |= rawAtt;
            if (oppRing && (rawAtt & oppRing)) {
                kAttackers[c]++;
                kAttPieces[c][2]++;
            }
            if (attCount[c] < 16) attList[c][attCount[c]++] = {rawAtt, 2};

            uint64_t pinRay = (myPinned & (1ULL << sq)) ? Movegen::lineBB[myKingSq][sq] : ~0ULL;
            int mob = std::min(14, __builtin_popcountll(rawAtt & mobArea[c] & pinRay));
            mgScore += sign * w.rookMobMG[mob];
            egScore += sign * w.rookMobEG[mob];

            if (trace) {
                trace->material[ROOK] += static_cast<int16_t>(sign);
                trace->pst[ROOK][pstIdx] += static_cast<int16_t>(sign);
                trace->catMatPstMG += sign * (w.materialMG[ROOK] + w.pstMG[ROOK][pstIdx]);
                trace->catMatPstEG += sign * (w.materialEG[ROOK] + w.pstEG[ROOK][pstIdx]);
                trace->rookMob[mob] += static_cast<int8_t>(sign);
                trace->catMobilityMG += sign * w.rookMobMG[mob];
                trace->catMobilityEG += sign * w.rookMobEG[mob];
            }

            int f = squareFile(sq);
            if (pe->semiOpenMask[c] & (1 << f)) {
                if (pe->semiOpenMask[enemy] & (1 << f)) {
                    mgScore += sign * w.rookOpenMG;
                    egScore += sign * w.rookOpenEG;
                    if (trace) {
                        trace->rookOpen += static_cast<int8_t>(sign);
                        trace->catPiecesMG += sign * w.rookOpenMG;
                        trace->catPiecesEG += sign * w.rookOpenEG;
                    }
                } else {
                    mgScore += sign * w.rookSemiOpenMG;
                    egScore += sign * w.rookSemiOpenEG;
                    if (trace) {
                        trace->rookSemiOpen += static_cast<int8_t>(sign);
                        trace->catPiecesMG += sign * w.rookSemiOpenMG;
                        trace->catPiecesEG += sign * w.rookSemiOpenEG;
                    }
                }
            }

            int relRank = (c == WHITE) ? squareRank(sq) : (7 - squareRank(sq));
            if (relRank == 6 && ((oppPawns & rankMask[opp7thRank]) || oppKRelRank >= 6)) {
                mgScore += sign * w.rookOn7thMG;
                egScore += sign * w.rookOn7thEG;
                if (trace) {
                    trace->rookOn7th += static_cast<int8_t>(sign);
                    trace->catPiecesMG += sign * w.rookOn7thMG;
                    trace->catPiecesEG += sign * w.rookOn7thEG;
                }
            }

            if ((rawAtt & (rooks ^ (1ULL << sq))) != 0) {
                mgScore += sign * w.rookConnectedMG;
                egScore += sign * w.rookConnectedEG;
                if (trace) {
                    trace->rookConnected += static_cast<int8_t>(sign);
                    trace->catPiecesMG += sign * w.rookConnectedMG;
                    trace->catPiecesEG += sign * w.rookConnectedEG;
                }
            }

            if (myKFile >= 0 && squareRank(sq) == homeRank) {
                bool trapped = (myKFile == 5 && (f == 6 || f == 7)) ||
                               (myKFile == 6 && f == 7) ||
                               (myKFile == 2 && (f == 0 || f == 1)) ||
                               (myKFile == 1 && f == 0);
                if (trapped) {
                    mgScore += sign * w.rookTrappedMG;
                    egScore += sign * w.rookTrappedEG;
                    if (trace) {
                        trace->rookTrapped += static_cast<int8_t>(sign);
                        trace->catPiecesMG += sign * w.rookTrappedMG;
                        trace->catPiecesEG += sign * w.rookTrappedEG;
                    }
                }
            }
        }
    }

    // Queens (computed after N/B/R so queen mobility excludes enemy minor/rook attacks)
    for (int c = WHITE; c <= BLACK; ++c) {
        const int enemy = c ^ 1;
        const int sign = (c == WHITE) ? 1 : -1;
        const uint64_t oppRing = kingRing[enemy];
        const int myKingSq = kingSq[c];
        const uint64_t myPinned = pinnedBB[c];
        const uint64_t qMobArea = mobArea[c] & ~(knightAttBB[enemy] | bishopAttBB[enemy] | rookAttBB[enemy]);

        uint64_t bb = board.pieceBB[makePiece(c, QUEEN)];
        while (bb) {
            int sq = __builtin_ctzll(bb);
            bb &= bb - 1;
            int pstIdx = (c == WHITE) ? (sq ^ 56) : sq;
            mgScore += sign * (w.materialMG[QUEEN] + w.pstMG[QUEEN][pstIdx]);
            egScore += sign * (w.materialEG[QUEEN] + w.pstEG[QUEEN][pstIdx]);
            gamePhase += 4;
            sidePhase[c] += 4;

            uint64_t rawAtt = Movegen::getQueenAttacks(sq, occ);
            queenAttBB[c] |= rawAtt;
            if (oppRing && (rawAtt & oppRing)) {
                kAttackers[c]++;
                kAttPieces[c][3]++;
            }
            if (attCount[c] < 16) attList[c][attCount[c]++] = {rawAtt, 3};

            uint64_t pinRay = (myPinned & (1ULL << sq)) ? Movegen::lineBB[myKingSq][sq] : ~0ULL;
            int mob = std::min(27, __builtin_popcountll(rawAtt & qMobArea & pinRay));
            mgScore += sign * w.queenMobMG[mob];
            egScore += sign * w.queenMobEG[mob];

            if (trace) {
                trace->material[QUEEN] += static_cast<int16_t>(sign);
                trace->pst[QUEEN][pstIdx] += static_cast<int16_t>(sign);
                trace->catMatPstMG += sign * (w.materialMG[QUEEN] + w.pstMG[QUEEN][pstIdx]);
                trace->catMatPstEG += sign * (w.materialEG[QUEEN] + w.pstEG[QUEEN][pstIdx]);
                trace->queenMob[mob] += static_cast<int8_t>(sign);
                trace->catMobilityMG += sign * w.queenMobMG[mob];
                trace->catMobilityEG += sign * w.queenMobEG[mob];
            }
        }
    }

    const uint64_t allAttacks[2] = {
        pawnAtt[WHITE] | knightAttBB[WHITE] | bishopAttBB[WHITE] | rookAttBB[WHITE] | queenAttBB[WHITE] | kingAttBB[WHITE],
        pawnAtt[BLACK] | knightAttBB[BLACK] | bishopAttBB[BLACK] | rookAttBB[BLACK] | queenAttBB[BLACK] | kingAttBB[BLACK]
    };

    // Kings, pawn shield, shelter, storm, and king-ring safety
    int8_t kWeakRing[2] = {0, 0};
    int8_t kSafeChecks[2][4] = {};
    uint8_t hasQ[2] = {
        static_cast<uint8_t>(board.pieceBB[W_QUEEN] != 0),
        static_cast<uint8_t>(board.pieceBB[B_QUEEN] != 0)
    };

    for (int c = WHITE; c <= BLACK; ++c) {
        const int enemy = c ^ 1;
        const int sign = (c == WHITE) ? 1 : -1;
        const int kSq = kingSq[c];
        if (kSq == SQ_NONE) continue;

        int pstIdx = (c == WHITE) ? (kSq ^ 56) : kSq;
        mgScore += sign * w.pstMG[KING][pstIdx];
        egScore += sign * w.pstEG[KING][pstIdx];
        if (trace) {
            trace->pst[KING][pstIdx] += static_cast<int16_t>(sign);
            trace->catMatPstMG += sign * w.pstMG[KING][pstIdx];
            trace->catMatPstEG += sign * w.pstEG[KING][pstIdx];
        }

        const uint64_t myPawns = (c == WHITE) ? wPawns : bPawns;
        const uint64_t oppPawns = (c == WHITE) ? bPawns : wPawns;
        const uint64_t shieldRanks = (c == WHITE) ? (rankMask[1] | rankMask[2]) : (rankMask[6] | rankMask[5]);
        int f = squareFile(kSq);

        if (f >= 5) {
            int shield = __builtin_popcountll(myPawns & (fileMask[5] | fileMask[6] | fileMask[7]) & shieldRanks);
            mgScore += sign * (shield - 3) * w.kingShieldPawnMG;
            if (trace) {
                trace->kingShieldPawn += static_cast<int8_t>(sign * (shield - 3));
                trace->catKingSafetyMG += sign * (shield - 3) * w.kingShieldPawnMG;
            }
        } else if (f <= 2) {
            int shield = __builtin_popcountll(myPawns & (fileMask[0] | fileMask[1] | fileMask[2]) & shieldRanks);
            mgScore += sign * (shield - 3) * w.kingShieldPawnMG;
            if (trace) {
                trace->kingShieldPawn += static_cast<int8_t>(sign * (shield - 3));
                trace->catKingSafetyMG += sign * (shield - 3) * w.kingShieldPawnMG;
            }
        }

        if (pe->semiOpenMask[c] & (1 << f)) {
            mgScore += sign * w.kingOpenFileMG;
            if (trace) {
                trace->kingOpenFile += static_cast<int8_t>(sign);
                trace->catKingSafetyMG += sign * w.kingOpenFileMG;
            }
        }

        int cf = std::max(1, std::min(6, f));
        for (int sf = cf - 1; sf <= cf + 1; ++sf) {
            uint64_t myFP = myPawns & fileMask[sf];
            int myRelRank = 8;
            int shBucket = 3;
            if (myFP) {
                int pSq = (c == WHITE) ? __builtin_ctzll(myFP) : (63 - __builtin_clzll(myFP));
                myRelRank = (c == WHITE) ? squareRank(pSq) : (7 - squareRank(pSq));
                if (myRelRank <= 1) shBucket = 0;
                else if (myRelRank == 2) shBucket = 1;
                else if (myRelRank == 3) shBucket = 2;
                else shBucket = 3;
            }
            mgScore += sign * w.shelterRankMG[shBucket];
            if (trace) {
                trace->shelterRank[shBucket] += static_cast<int8_t>(sign);
                trace->catKingSafetyMG += sign * w.shelterRankMG[shBucket];
            }

            uint64_t enFP = oppPawns & fileMask[sf];
            if (enFP) {
                int epSq = (c == WHITE) ? __builtin_ctzll(enFP) : (63 - __builtin_clzll(enFP));
                int epRelRank = (c == WHITE) ? squareRank(epSq) : (7 - squareRank(epSq));
                bool blocked = (myFP != 0 && myRelRank < epRelRank);
                if (blocked) {
                    mgScore += sign * w.stormBlockedMG[epRelRank];
                    if (trace) {
                        trace->stormBlocked[epRelRank] += static_cast<int8_t>(sign);
                        trace->catKingSafetyMG += sign * w.stormBlockedMG[epRelRank];
                    }
                } else {
                    mgScore += sign * w.stormUnblockedMG[epRelRank];
                    if (trace) {
                        trace->stormUnblocked[epRelRank] += static_cast<int8_t>(sign);
                        trace->catKingSafetyMG += sign * w.stormUnblockedMG[epRelRank];
                    }
                }
            }
        }

        // Virtual king-ring danger inflicted by `enemy` attacking `c`'s king.
        if (trace || (w.kingMaxDanger > 0 && kAttackers[enemy] >= 2)) {
            uint64_t defPawnsOrMinors = pawnAtt[c] | knightAttBB[c] | bishopAttBB[c];
            kWeakRing[enemy] = static_cast<int8_t>(__builtin_popcountll(kingRing[c] & allAttacks[enemy] & ~defPawnsOrMinors));

            uint64_t checkSqs[4];
            checkSqs[0] = Movegen::getKnightAttacks(kSq);
            checkSqs[1] = Movegen::getBishopAttacks(kSq, occ);
            checkSqs[2] = Movegen::getRookAttacks(kSq, occ);
            checkSqs[3] = checkSqs[1] | checkSqs[2];

            uint64_t safeTarget = ~board.occBB[enemy] & ~allAttacks[c];
            for (int i = 0; i < attCount[enemy]; ++i) {
                uint8_t pi = attList[enemy][i].pIdx;
                if (attList[enemy][i].att & checkSqs[pi] & safeTarget) {
                    kSafeChecks[enemy][pi]++;
                }
            }
        }
    }

    int dangerWhite = computeKingDangerRaw(kAttackers[0], kAttPieces[0], kWeakRing[0], kSafeChecks[0], hasQ[0], w);
    int dangerBlack = computeKingDangerRaw(kAttackers[1], kAttPieces[1], kWeakRing[1], kSafeChecks[1], hasQ[1], w);
    mgScore += (dangerWhite - dangerBlack);
    if (trace) {
        for (int i = 0; i < 2; ++i) {
            trace->kingAttackersCount[i] = kAttackers[i];
            for (int p = 0; p < 4; ++p) {
                trace->kingAttackPieceCount[i][p] = kAttPieces[i][p];
                trace->kingSafeChecks[i][p] = kSafeChecks[i][p];
            }
            trace->kingWeakRing[i] = kWeakRing[i];
            trace->hasAttackerQueen[i] = hasQ[i];
        }
        trace->catKingSafetyMG += (dangerWhite - dangerBlack);
    }

    // Dynamic passed pawns (outside pawn hash)
    for (int c = WHITE; c <= BLACK; ++c) {
        const int enemy = c ^ 1;
        const int sign = (c == WHITE) ? 1 : -1;
        const uint64_t myRooks = board.pieceBB[makePiece(c, ROOK)];
        const uint64_t oppRooks = board.pieceBB[makePiece(enemy, ROOK)];
        const int myKSq = kingSq[c];
        const int oppKSq = kingSq[enemy];
        const bool oppNoNonPawn = !board.hasNonPawnMaterial(enemy);

        uint64_t bb = pe->passedBB[c];
        while (bb) {
            int sq = __builtin_ctzll(bb);
            bb &= bb - 1;
            int file = squareFile(sq);
            int relRank = (c == WHITE) ? squareRank(sq) : (7 - squareRank(sq));
            int stopSq = (c == WHITE) ? (sq + 8) : (sq - 8);
            uint64_t stopBit = 1ULL << stopSq;

            int blocker = board.pieceOnSq[stopSq];
            if (blocker == NO_PIECE && !(allAttacks[enemy] & stopBit)) {
                mgScore += sign * w.passedFreeMG[relRank];
                egScore += sign * w.passedFreeEG[relRank];
                if (trace) {
                    trace->passedFree[relRank] += static_cast<int8_t>(sign);
                    trace->catPassedMG += sign * w.passedFreeMG[relRank];
                    trace->catPassedEG += sign * w.passedFreeEG[relRank];
                }
            } else if (blocker != NO_PIECE && pieceColor(blocker) == enemy) {
                mgScore += sign * w.passedBlockadedMG[relRank];
                egScore += sign * w.passedBlockadedEG[relRank];
                if (trace) {
                    trace->passedBlockaded[relRank] += static_cast<int8_t>(sign);
                    trace->catPassedMG += sign * w.passedBlockadedMG[relRank];
                    trace->catPassedEG += sign * w.passedBlockadedEG[relRank];
                }
            }

            int rankScale = relRank - 1;
            if (rankScale > 0 && myKSq != SQ_NONE && oppKSq != SQ_NONE) {
                int fDist = chebyshevDist(stopSq, myKSq) * rankScale;
                int eDist = chebyshevDist(stopSq, oppKSq) * rankScale;
                egScore += sign * (fDist * w.passedFriendlyKingDistEG + eDist * w.passedEnemyKingDistEG);
                if (trace) {
                    trace->passedFriendlyKingDist += static_cast<int16_t>(sign * fDist);
                    trace->passedEnemyKingDist += static_cast<int16_t>(sign * eDist);
                    trace->catPassedEG += sign * (fDist * w.passedFriendlyKingDistEG + eDist * w.passedEnemyKingDistEG);
                }
            }

            uint64_t behindMask = passedPawnMask[enemy][sq] & fileMask[file];
            if (behindMask & myRooks) {
                mgScore += sign * w.passedRookBehindFriendlyMG;
                egScore += sign * w.passedRookBehindFriendlyEG;
                if (trace) {
                    trace->passedRookBehindFriendly += static_cast<int8_t>(sign);
                    trace->catPassedMG += sign * w.passedRookBehindFriendlyMG;
                    trace->catPassedEG += sign * w.passedRookBehindFriendlyEG;
                }
            }
            if (behindMask & oppRooks) {
                mgScore += sign * w.passedRookBehindEnemyMG;
                egScore += sign * w.passedRookBehindEnemyEG;
                if (trace) {
                    trace->passedRookBehindEnemy += static_cast<int8_t>(sign);
                    trace->catPassedMG += sign * w.passedRookBehindEnemyMG;
                    trace->catPassedEG += sign * w.passedRookBehindEnemyEG;
                }
            }

            if (oppNoNonPawn && myKSq != SQ_NONE && oppKSq != SQ_NONE) {
                uint64_t aheadMask = passedPawnMask[c][sq] & fileMask[file];
                if ((aheadMask & occ) == 0) {
                    int promoSq = makeSquare(file, (c == WHITE) ? 7 : 0);
                    int distToPromo = (relRank == 1) ? 5 : (7 - relRank);
                    int enemyDist = chebyshevDist(oppKSq, promoSq) - (board.getSideToMove() == enemy ? 1 : 0);
                    if (enemyDist > distToPromo) {
                        egScore += sign * w.passedUnstoppableEG;
                        if (trace) {
                            trace->passedUnstoppable += static_cast<int8_t>(sign);
                            trace->catPassedEG += sign * w.passedUnstoppableEG;
                        }
                    }
                }
            }
        }
    }

    // Threats
    for (int c = WHITE; c <= BLACK; ++c) {
        const int enemy = c ^ 1;
        const int sign = (c == WHITE) ? 1 : -1;
        const uint64_t myPawns = (c == WHITE) ? wPawns : bPawns;
        const uint64_t oppMinors = board.pieceBB[makePiece(enemy, KNIGHT)] | board.pieceBB[makePiece(enemy, BISHOP)];
        const uint64_t oppRooks = board.pieceBB[makePiece(enemy, ROOK)];
        const uint64_t oppQueens = board.pieceBB[makePiece(enemy, QUEEN)];
        const uint64_t oppNonPawns = oppMinors | oppRooks | oppQueens;
        const uint64_t myMinorsAtt = knightAttBB[c] | bishopAttBB[c];

        int tPM = __builtin_popcountll(pawnAtt[c] & oppMinors);
        int tPR = __builtin_popcountll(pawnAtt[c] & oppRooks);
        int tPQ = __builtin_popcountll(pawnAtt[c] & oppQueens);
        int tMR = __builtin_popcountll(myMinorsAtt & oppRooks);
        int tMQ = __builtin_popcountll(myMinorsAtt & oppQueens);
        int tRQ = __builtin_popcountll(rookAttBB[c] & oppQueens);
        int tHang = __builtin_popcountll(oppNonPawns & allAttacks[c] & ~allAttacks[enemy]);

        uint64_t push1 = (c == WHITE) ? ((myPawns << 8) & ~occ) : ((myPawns >> 8) & ~occ);
        uint64_t push2 = (c == WHITE) ? (((push1 & rankMask[2]) << 8) & ~occ)
                                      : (((push1 & rankMask[5]) >> 8) & ~occ);
        uint64_t safePush = (push1 | push2) & ~pawnAtt[enemy] & (~allAttacks[enemy] | allAttacks[c]);
        uint64_t pushAtt = (c == WHITE) ? whitePawnAttacks(safePush) : blackPawnAttacks(safePush);
        int tPush = __builtin_popcountll(pushAtt & oppNonPawns);

        int thMG = tPM * w.threatPawnMinorMG + tPR * w.threatPawnRookMG + tPQ * w.threatPawnQueenMG +
                   tMR * w.threatMinorRookMG + tMQ * w.threatMinorQueenMG + tRQ * w.threatRookQueenMG +
                   tHang * w.threatHangingMG + tPush * w.threatPawnPushMG;
        int thEG = tPM * w.threatPawnMinorEG + tPR * w.threatPawnRookEG + tPQ * w.threatPawnQueenEG +
                   tMR * w.threatMinorRookEG + tMQ * w.threatMinorQueenEG + tRQ * w.threatRookQueenEG +
                   tHang * w.threatHangingEG + tPush * w.threatPawnPushEG;
        mgScore += sign * thMG;
        egScore += sign * thEG;

        if (trace) {
            trace->threatPawnMinor += static_cast<int8_t>(sign * tPM);
            trace->threatPawnRook += static_cast<int8_t>(sign * tPR);
            trace->threatPawnQueen += static_cast<int8_t>(sign * tPQ);
            trace->threatMinorRook += static_cast<int8_t>(sign * tMR);
            trace->threatMinorQueen += static_cast<int8_t>(sign * tMQ);
            trace->threatRookQueen += static_cast<int8_t>(sign * tRQ);
            trace->threatHanging += static_cast<int8_t>(sign * tHang);
            trace->threatPawnPush += static_cast<int8_t>(sign * tPush);
            trace->catThreatsMG += sign * thMG;
            trace->catThreatsEG += sign * thEG;
        }
    }

    // Space (MG-only)
    if (sidePhase[WHITE] >= 4 && sidePhase[BLACK] >= 4) {
        const uint64_t wSpaceArea = CENTER_FILES & (rankMask[1] | rankMask[2] | rankMask[3]);
        const uint64_t bSpaceArea = CENTER_FILES & (rankMask[6] | rankMask[5] | rankMask[4]);

        uint64_t safeW = wSpaceArea & ~wPawns & ~pawnAtt[BLACK];
        uint64_t behindW = (wPawns >> 8) | (wPawns >> 16) | (wPawns >> 24);
        int rawW = __builtin_popcountll(safeW) + __builtin_popcountll(safeW & behindW);
        int countW = __builtin_popcountll(board.occBB[WHITE] & ~board.pieceBB[W_KING]);
        int spW = (rawW * countW) / 16;

        uint64_t safeB = bSpaceArea & ~bPawns & ~pawnAtt[WHITE];
        uint64_t behindB = (bPawns << 8) | (bPawns << 16) | (bPawns << 24);
        int rawB = __builtin_popcountll(safeB) + __builtin_popcountll(safeB & behindB);
        int countB = __builtin_popcountll(board.occBB[BLACK] & ~board.pieceBB[B_KING]);
        int spB = (rawB * countB) / 16;

        int spDelta = spW - spB;
        mgScore += spDelta * w.spaceMG;
        if (trace) {
            trace->space = static_cast<int16_t>(spDelta);
            trace->catSpaceMG = spDelta * w.spaceMG;
        }
    }

    // Tempo (STM)
    int tempoSign = (board.getSideToMove() == WHITE) ? 1 : -1;
    mgScore += tempoSign * w.tempoMG;
    egScore += tempoSign * w.tempoEG;

    int mgPhase = std::min(24, gamePhase);
    int egPhase = 24 - mgPhase;
    int score = (mgScore * mgPhase + egScore * egPhase) / 24;

    int mopupCmd = 0;
    int mopupProx = 0;
    computeMopup(board, mopupCmd, mopupProx);
    int mopupScore = mopupCmd * w.mopupCmdWeight + mopupProx * w.mopupProxWeight;
    score += mopupScore;

    int scale = computeScaleFactor(board, w);
    score = (score * scale) / 128;

    if (trace) {
        trace->tempo = static_cast<int8_t>(tempoSign);
        trace->catTempoMG = tempoSign * w.tempoMG;
        trace->catTempoEG = tempoSign * w.tempoEG;
        trace->mopupCmd = static_cast<int16_t>(mopupCmd);
        trace->mopupProx = static_cast<int16_t>(mopupProx);
        trace->catMopup = mopupScore;
        trace->gamePhase = gamePhase;
        trace->mgPhase = mgPhase;
        trace->egPhase = egPhase;
        trace->scale = scale;
        trace->totalMG = mgScore;
        trace->totalEG = egScore;
        trace->finalScore = score;
    }

    return score;
}

int evaluate(const Board& board) {
    return evaluate(board, getDefaultWeights(), nullptr, nullptr);
}

int evaluate(const Board& board, PawnTable* pawnTable) {
    return evaluate(board, getDefaultWeights(), pawnTable, nullptr);
}

int evaluateFromTrace(const EvalTrace& t, const EvalWeights& w) {
    int mg = 0;
    int eg = 0;

    for (int p = 0; p < 5; ++p) {
        mg += t.material[p] * w.materialMG[p];
        eg += t.material[p] * w.materialEG[p];
    }
    for (int p = 0; p < 6; ++p) {
        for (int sq = 0; sq < 64; ++sq) {
            mg += t.pst[p][sq] * w.pstMG[p][sq];
            eg += t.pst[p][sq] * w.pstEG[p][sq];
        }
    }

    mg += t.tempo * w.tempoMG;
    eg += t.tempo * w.tempoEG;

    mg += t.isolated * w.isolatedMG + t.isolatedOpen * w.isolatedOpenMG +
          t.doubled * w.doubledMG + t.backward * w.backwardMG;
    eg += t.isolated * w.isolatedEG + t.isolatedOpen * w.isolatedOpenEG +
          t.doubled * w.doubledEG + t.backward * w.backwardEG;

    for (int r = 0; r < 8; ++r) {
        mg += t.phalanx[r] * w.phalanxMG[r] + t.connected[r] * w.connectedMG[r] +
              t.passed[r] * w.passedMG[r] + t.passedProtected[r] * w.passedProtectedMG[r] +
              t.candidatePassed[r] * w.candidatePassedMG[r] +
              t.passedFree[r] * w.passedFreeMG[r] + t.passedBlockaded[r] * w.passedBlockadedMG[r];
        eg += t.phalanx[r] * w.phalanxEG[r] + t.connected[r] * w.connectedEG[r] +
              t.passed[r] * w.passedEG[r] + t.passedProtected[r] * w.passedProtectedEG[r] +
              t.candidatePassed[r] * w.candidatePassedEG[r] +
              t.passedFree[r] * w.passedFreeEG[r] + t.passedBlockaded[r] * w.passedBlockadedEG[r];
    }

    eg += t.passedFriendlyKingDist * w.passedFriendlyKingDistEG +
          t.passedEnemyKingDist * w.passedEnemyKingDistEG +
          t.passedUnstoppable * w.passedUnstoppableEG;
    mg += t.passedRookBehindFriendly * w.passedRookBehindFriendlyMG +
          t.passedRookBehindEnemy * w.passedRookBehindEnemyMG;
    eg += t.passedRookBehindFriendly * w.passedRookBehindFriendlyEG +
          t.passedRookBehindEnemy * w.passedRookBehindEnemyEG;

    for (int i = 0; i < 9; ++i) {
        mg += t.knightMob[i] * w.knightMobMG[i];
        eg += t.knightMob[i] * w.knightMobEG[i];
    }
    for (int i = 0; i < 14; ++i) {
        mg += t.bishopMob[i] * w.bishopMobMG[i];
        eg += t.bishopMob[i] * w.bishopMobEG[i];
    }
    for (int i = 0; i < 15; ++i) {
        mg += t.rookMob[i] * w.rookMobMG[i];
        eg += t.rookMob[i] * w.rookMobEG[i];
    }
    for (int i = 0; i < 28; ++i) {
        mg += t.queenMob[i] * w.queenMobMG[i];
        eg += t.queenMob[i] * w.queenMobEG[i];
    }

    mg += t.bishopPair * w.bishopPairMG + t.badBishop * w.badBishopMG +
          t.knightOutpostSupported * w.knightOutpostSupportedMG +
          t.knightOutpostUnsupported * w.knightOutpostUnsupportedMG +
          t.bishopOutpostSupported * w.bishopOutpostSupportedMG +
          t.rookOpen * w.rookOpenMG + t.rookSemiOpen * w.rookSemiOpenMG +
          t.rookOn7th * w.rookOn7thMG + t.rookConnected * w.rookConnectedMG +
          t.rookTrapped * w.rookTrappedMG;
    eg += t.bishopPair * w.bishopPairEG + t.badBishop * w.badBishopEG +
          t.knightOutpostSupported * w.knightOutpostSupportedEG +
          t.knightOutpostUnsupported * w.knightOutpostUnsupportedEG +
          t.bishopOutpostSupported * w.bishopOutpostSupportedEG +
          t.rookOpen * w.rookOpenEG + t.rookSemiOpen * w.rookSemiOpenEG +
          t.rookOn7th * w.rookOn7thEG + t.rookConnected * w.rookConnectedEG +
          t.rookTrapped * w.rookTrappedEG;

    mg += t.kingShieldPawn * w.kingShieldPawnMG + t.kingOpenFile * w.kingOpenFileMG;
    for (int i = 0; i < 4; ++i) mg += t.shelterRank[i] * w.shelterRankMG[i];
    for (int r = 0; r < 8; ++r) {
        mg += t.stormUnblocked[r] * w.stormUnblockedMG[r] + t.stormBlocked[r] * w.stormBlockedMG[r];
    }

    mg += computeKingDanger(0, t, w) - computeKingDanger(1, t, w);

    mg += t.threatPawnMinor * w.threatPawnMinorMG + t.threatPawnRook * w.threatPawnRookMG +
          t.threatPawnQueen * w.threatPawnQueenMG + t.threatMinorRook * w.threatMinorRookMG +
          t.threatMinorQueen * w.threatMinorQueenMG + t.threatRookQueen * w.threatRookQueenMG +
          t.threatHanging * w.threatHangingMG + t.threatPawnPush * w.threatPawnPushMG;
    eg += t.threatPawnMinor * w.threatPawnMinorEG + t.threatPawnRook * w.threatPawnRookEG +
          t.threatPawnQueen * w.threatPawnQueenEG + t.threatMinorRook * w.threatMinorRookEG +
          t.threatMinorQueen * w.threatMinorQueenEG + t.threatRookQueen * w.threatRookQueenEG +
          t.threatHanging * w.threatHangingEG + t.threatPawnPush * w.threatPawnPushEG;

    mg += t.space * w.spaceMG;

    int score = (mg * t.mgPhase + eg * t.egPhase) / 24;
    score += t.mopupCmd * w.mopupCmdWeight + t.mopupProx * w.mopupProxWeight;
    score = (score * t.scale) / 128;
    return score;
}

std::string formatEvalBreakdown(const Board& board) {
    EvalTrace t;
    evaluate(board, getDefaultWeights(), nullptr, &t);

    std::ostringstream oss;
    auto row = [&](const char* name, int mg, int eg) {
        oss << std::left << std::setw(14) << name
            << " | " << std::right << std::setw(6) << mg
            << " | " << std::setw(6) << eg << "\n";
    };

    oss << "Phase: " << t.mgPhase << "/24 (raw " << t.gamePhase << "), Scale: "
        << t.scale << "/128\n";
    oss << std::left << std::setw(14) << "Term" << " | "
        << std::right << std::setw(6) << "MG" << " | "
        << std::setw(6) << "EG" << "\n";
    oss << "---------------+--------+-------\n";
    row("Tempo", t.catTempoMG, t.catTempoEG);
    row("Material+PST", t.catMatPstMG, t.catMatPstEG);
    row("Pawns", t.catPawnsMG, t.catPawnsEG);
    row("Passed", t.catPassedMG, t.catPassedEG);
    row("Mobility", t.catMobilityMG, t.catMobilityEG);
    row("Pieces", t.catPiecesMG, t.catPiecesEG);
    row("King Safety", t.catKingSafetyMG, 0);
    row("Threats", t.catThreatsMG, t.catThreatsEG);
    row("Space", t.catSpaceMG, 0);
    oss << "---------------+--------+-------\n";
    row("Total", t.totalMG, t.totalEG);
    oss << "Mop-up: " << t.catMopup << "\n";
    oss << "Final evaluation (White-relative): " << t.finalScore << " cp\n";
    return oss.str();
}

} // namespace Evaluate
} // namespace Voraxis
