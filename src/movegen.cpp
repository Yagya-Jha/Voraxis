#include "movegen.h"
#include "magic.h"
#include <chrono>
#include <iomanip>
#include <iostream>

namespace Voraxis {
namespace Movegen {

uint64_t pawnAttacks[2][64];
uint64_t knightAttacks[64];
uint64_t kingAttacks[64];
uint64_t betweenBB[64][64];
uint64_t lineBB[64][64];
static bool tablesInitialized = false;

void initAttackTables() {
    if (tablesInitialized) return;

    for (int sq = 0; sq < 64; ++sq) {
        int f = squareFile(sq);
        int r = squareRank(sq);

        pawnAttacks[WHITE][sq] = 0ULL;
        if (r < 7) {
            if (f > 0) pawnAttacks[WHITE][sq] |= (1ULL << makeSquare(f - 1, r + 1));
            if (f < 7) pawnAttacks[WHITE][sq] |= (1ULL << makeSquare(f + 1, r + 1));
        }

        pawnAttacks[BLACK][sq] = 0ULL;
        if (r > 0) {
            if (f > 0) pawnAttacks[BLACK][sq] |= (1ULL << makeSquare(f - 1, r - 1));
            if (f < 7) pawnAttacks[BLACK][sq] |= (1ULL << makeSquare(f + 1, r - 1));
        }

        knightAttacks[sq] = 0ULL;
        const int kdf[8] = {-2, -2, -1, -1,  1,  1,  2,  2};
        const int kdr[8] = {-1,  1, -2,  2, -2,  2, -1,  1};
        for (int i = 0; i < 8; ++i) {
            int nf = f + kdf[i];
            int nr = r + kdr[i];
            if (nf >= 0 && nf <= 7 && nr >= 0 && nr <= 7) {
                knightAttacks[sq] |= (1ULL << makeSquare(nf, nr));
            }
        }

        kingAttacks[sq] = 0ULL;
        const int dirF[8] = {-1, -1, -1,  0, 0,  1, 1, 1};
        const int dirR[8] = {-1,  0,  1, -1, 1, -1, 0, 1};
        for (int i = 0; i < 8; ++i) {
            int kf = f + dirF[i];
            int kr = r + dirR[i];
            if (kf >= 0 && kf <= 7 && kr >= 0 && kr <= 7) {
                kingAttacks[sq] |= (1ULL << makeSquare(kf, kr));
            }
        }
    }

    Magic::initMagicTables();

    for (int s1 = 0; s1 < 64; ++s1) {
        for (int s2 = 0; s2 < 64; ++s2) {
            betweenBB[s1][s2] = 0ULL;
            lineBB[s1][s2] = 0ULL;
            if (s1 == s2) continue;
            uint64_t b1 = getBishopAttacks(s1, 0ULL);
            if (b1 & (1ULL << s2)) {
                uint64_t b2 = getBishopAttacks(s2, 0ULL);
                lineBB[s1][s2] = (b1 & b2) | (1ULL << s1) | (1ULL << s2);
                betweenBB[s1][s2] = getBishopAttacks(s1, 1ULL << s2) & getBishopAttacks(s2, 1ULL << s1);
            } else {
                uint64_t r1 = getRookAttacks(s1, 0ULL);
                if (r1 & (1ULL << s2)) {
                    uint64_t r2 = getRookAttacks(s2, 0ULL);
                    lineBB[s1][s2] = (r1 & r2) | (1ULL << s1) | (1ULL << s2);
                    betweenBB[s1][s2] = getRookAttacks(s1, 1ULL << s2) & getRookAttacks(s2, 1ULL << s1);
                }
            }
        }
    }

    tablesInitialized = true;
}

static inline bool isSquareAttackedOcc(const Board& board, int sq, int attackerColor, uint64_t occ) {
    if (attackerColor == WHITE) {
        if (pawnAttacks[BLACK][sq] & board.pieceBB[W_PAWN]) return true;
        if (knightAttacks[sq] & board.pieceBB[W_KNIGHT]) return true;
        if (kingAttacks[sq] & board.pieceBB[W_KING]) return true;
        if (getBishopAttacks(sq, occ) & (board.pieceBB[W_BISHOP] | board.pieceBB[W_QUEEN])) return true;
        if (getRookAttacks(sq, occ) & (board.pieceBB[W_ROOK] | board.pieceBB[W_QUEEN])) return true;
    } else {
        if (pawnAttacks[WHITE][sq] & board.pieceBB[B_PAWN]) return true;
        if (knightAttacks[sq] & board.pieceBB[B_KNIGHT]) return true;
        if (kingAttacks[sq] & board.pieceBB[B_KING]) return true;
        if (getBishopAttacks(sq, occ) & (board.pieceBB[B_BISHOP] | board.pieceBB[B_QUEEN])) return true;
        if (getRookAttacks(sq, occ) & (board.pieceBB[B_ROOK] | board.pieceBB[B_QUEEN])) return true;
    }
    return false;
}

bool isSquareAttacked(const Board& board, int sq, int attackerColor) {
    return isSquareAttackedOcc(board, sq, attackerColor, board.occBB[BOTH]);
}

bool inCheck(const Board& board, int color) {
    int kingSq = board.getKingSquare(color);
    if (kingSq == SQ_NONE) return false;
    return isSquareAttackedOcc(board, kingSq, color ^ 1, board.occBB[BOTH]);
}

static inline uint64_t computeCheckersAndPins(const Board& board, int kingSq, int side, uint64_t& checkers) {
    int enemy = side ^ 1;
    uint64_t occ = board.occBB[BOTH];
    uint64_t ownOcc = board.occBB[side];
    uint64_t enemyOcc = board.occBB[enemy];

    uint64_t enemyPawns   = board.pieceBB[(enemy == WHITE) ? W_PAWN   : B_PAWN];
    uint64_t enemyKnights = board.pieceBB[(enemy == WHITE) ? W_KNIGHT : B_KNIGHT];
    uint64_t enemyDiag    = board.pieceBB[(enemy == WHITE) ? W_BISHOP : B_BISHOP] | board.pieceBB[(enemy == WHITE) ? W_QUEEN : B_QUEEN];
    uint64_t enemyOrth    = board.pieceBB[(enemy == WHITE) ? W_ROOK   : B_ROOK]   | board.pieceBB[(enemy == WHITE) ? W_QUEEN : B_QUEEN];

    checkers = (pawnAttacks[side][kingSq] & enemyPawns)
             | (knightAttacks[kingSq] & enemyKnights)
             | (getBishopAttacks(kingSq, occ) & enemyDiag)
             | (getRookAttacks(kingSq, occ) & enemyOrth);

    uint64_t pinners = (getBishopAttacks(kingSq, enemyOcc) & enemyDiag)
                     | (getRookAttacks(kingSq, enemyOcc) & enemyOrth);

    uint64_t pinned = 0ULL;
    while (pinners) {
        int pSq = __builtin_ctzll(pinners);
        pinners &= pinners - 1;
        uint64_t b = betweenBB[kingSq][pSq] & ownOcc;
        if (b && (b & (b - 1)) == 0) {
            pinned |= b;
        }
    }
    return pinned;
}

bool givesCheck(const Board& board, const Move& move) {
    int side = board.sideToMove;
    int enemy = side ^ 1;
    int enemyKingSq = board.getKingSquare(enemy);
    if (enemyKingSq == SQ_NONE) return false;

    int movedPiece = (move.promotion != NO_PIECE) ? move.promotion : move.piece;
    int pt = pieceType(movedPiece);

    uint64_t occ = board.occBB[BOTH];
    occ &= ~(1ULL << move.from);
    occ |= (1ULL << move.to);

    if (move.isEnPassant) {
        int capSq = (side == WHITE) ? (move.to - 8) : (move.to + 8);
        occ &= ~(1ULL << capSq);
    }

    int rookFrom = SQ_NONE;
    int rookTo = SQ_NONE;
    if (move.isCastling) {
        if (move.to == G1) { rookFrom = H1; rookTo = F1; }
        else if (move.to == C1) { rookFrom = A1; rookTo = D1; }
        else if (move.to == G8) { rookFrom = H8; rookTo = F8; }
        else if (move.to == C8) { rookFrom = A8; rookTo = D8; }
        if (rookFrom != SQ_NONE) {
            occ &= ~(1ULL << rookFrom);
            occ |= (1ULL << rookTo);
        }
    }

    uint64_t kingMask = 1ULL << enemyKingSq;
    switch (pt) {
        case PAWN:
            if (getPawnAttacks(side, move.to) & kingMask) return true;
            break;
        case KNIGHT:
            if (getKnightAttacks(move.to) & kingMask) return true;
            break;
        case BISHOP:
            if (getBishopAttacks(move.to, occ) & kingMask) return true;
            break;
        case ROOK:
            if (getRookAttacks(move.to, occ) & kingMask) return true;
            break;
        case QUEEN:
            if (getQueenAttacks(move.to, occ) & kingMask) return true;
            break;
        default:
            break;
    }

    if (rookTo != SQ_NONE) {
        if (getRookAttacks(rookTo, occ) & kingMask) return true;
    }

    uint64_t diagSliders = (side == WHITE)
        ? (board.pieceBB[W_BISHOP] | board.pieceBB[W_QUEEN])
        : (board.pieceBB[B_BISHOP] | board.pieceBB[B_QUEEN]);
    uint64_t straightSliders = (side == WHITE)
        ? (board.pieceBB[W_ROOK] | board.pieceBB[W_QUEEN])
        : (board.pieceBB[B_ROOK] | board.pieceBB[B_QUEEN]);

    diagSliders &= ~(1ULL << move.from);
    straightSliders &= ~(1ULL << move.from);
    if (rookFrom != SQ_NONE) {
        straightSliders &= ~(1ULL << rookFrom);
    }

    if (getBishopAttacks(enemyKingSq, occ) & diagSliders) return true;
    if (getRookAttacks(enemyKingSq, occ) & straightSliders) return true;

    return false;
}

void generatePseudoMoves(const Board& board, MoveList& pseudoMoves, MoveGenType type) {
    pseudoMoves.clear();

    int side = board.sideToMove;
    int enemyColor = side ^ 1;
    bool genCaptures = (type == GEN_ALL || type == GEN_CAPTURES);
    bool genQuiets = (type == GEN_ALL || type == GEN_QUIETS);

    uint64_t targetMask = 0ULL;
    if (genCaptures && genQuiets) {
        targetMask = ~board.occBB[side];
    } else if (genCaptures) {
        targetMask = board.occBB[enemyColor];
    } else {
        targetMask = ~board.occBB[BOTH];
    }

    if (side == WHITE) {
        uint64_t pawns = board.pieceBB[W_PAWN];
        while (pawns) {
            int sq = __builtin_ctzll(pawns);
            pawns &= pawns - 1;

            int f = squareFile(sq);
            int r = squareRank(sq);

            int singleSq = sq + 8;
            if (board.pieceOnSq[singleSq] == NO_PIECE) {
                if (r == 6) {
                    if (genCaptures) {
                        pseudoMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_QUEEN);
                        pseudoMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_ROOK);
                        pseudoMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_BISHOP);
                        pseudoMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_KNIGHT);
                    }
                } else if (genQuiets) {
                    pseudoMoves.emplace_back(sq, singleSq, W_PAWN);

                    if (r == 1) {
                        int doubleSq = sq + 16;
                        if (board.pieceOnSq[doubleSq] == NO_PIECE) {
                            pseudoMoves.emplace_back(sq, doubleSq, W_PAWN, NO_PIECE, NO_PIECE, false, false, true);
                        }
                    }
                }
            }

            if (genCaptures) {
                if (f > 0) {
                    int capSq = sq + 7;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemyColor) {
                        if (r == 6) {
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_QUEEN);
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_ROOK);
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_BISHOP);
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_KNIGHT);
                        } else {
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece);
                        }
                    } else if (capSq == board.epSquare) {
                        pseudoMoves.emplace_back(sq, capSq, W_PAWN, B_PAWN, NO_PIECE, false, true, false);
                    }
                }

                if (f < 7) {
                    int capSq = sq + 9;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemyColor) {
                        if (r == 6) {
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_QUEEN);
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_ROOK);
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_BISHOP);
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_KNIGHT);
                        } else {
                            pseudoMoves.emplace_back(sq, capSq, W_PAWN, capPiece);
                        }
                    } else if (capSq == board.epSquare) {
                        pseudoMoves.emplace_back(sq, capSq, W_PAWN, B_PAWN, NO_PIECE, false, true, false);
                    }
                }
            }
        }
    } else {
        uint64_t pawns = board.pieceBB[B_PAWN];
        while (pawns) {
            int sq = __builtin_ctzll(pawns);
            pawns &= pawns - 1;

            int f = squareFile(sq);
            int r = squareRank(sq);

            int singleSq = sq - 8;
            if (board.pieceOnSq[singleSq] == NO_PIECE) {
                if (r == 1) {
                    if (genCaptures) {
                        pseudoMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_QUEEN);
                        pseudoMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_ROOK);
                        pseudoMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_BISHOP);
                        pseudoMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_KNIGHT);
                    }
                } else if (genQuiets) {
                    pseudoMoves.emplace_back(sq, singleSq, B_PAWN);

                    if (r == 6) {
                        int doubleSq = sq - 16;
                        if (board.pieceOnSq[doubleSq] == NO_PIECE) {
                            pseudoMoves.emplace_back(sq, doubleSq, B_PAWN, NO_PIECE, NO_PIECE, false, false, true);
                        }
                    }
                }
            }

            if (genCaptures) {
                if (f > 0) {
                    int capSq = sq - 9;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemyColor) {
                        if (r == 1) {
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_QUEEN);
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_ROOK);
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_BISHOP);
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_KNIGHT);
                        } else {
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece);
                        }
                    } else if (capSq == board.epSquare) {
                        pseudoMoves.emplace_back(sq, capSq, B_PAWN, W_PAWN, NO_PIECE, false, true, false);
                    }
                }

                if (f < 7) {
                    int capSq = sq - 7;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemyColor) {
                        if (r == 1) {
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_QUEEN);
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_ROOK);
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_BISHOP);
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_KNIGHT);
                        } else {
                            pseudoMoves.emplace_back(sq, capSq, B_PAWN, capPiece);
                        }
                    } else if (capSq == board.epSquare) {
                        pseudoMoves.emplace_back(sq, capSq, B_PAWN, W_PAWN, NO_PIECE, false, true, false);
                    }
                }
            }
        }
    }

    int knightPiece = (side == WHITE) ? W_KNIGHT : B_KNIGHT;
    uint64_t knights = board.pieceBB[knightPiece];
    while (knights) {
        int sq = __builtin_ctzll(knights);
        knights &= knights - 1;
        uint64_t targets = knightAttacks[sq] & targetMask;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            int cap = board.pieceOnSq[toSq];
            pseudoMoves.emplace_back(sq, toSq, knightPiece, cap);
        }
    }

    int bishopPiece = (side == WHITE) ? W_BISHOP : B_BISHOP;
    uint64_t bishops = board.pieceBB[bishopPiece];
    while (bishops) {
        int sq = __builtin_ctzll(bishops);
        bishops &= bishops - 1;
        uint64_t targets = getBishopAttacks(sq, board.occBB[BOTH]) & targetMask;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            int cap = board.pieceOnSq[toSq];
            pseudoMoves.emplace_back(sq, toSq, bishopPiece, cap);
        }
    }

    int rookPiece = (side == WHITE) ? W_ROOK : B_ROOK;
    uint64_t rooks = board.pieceBB[rookPiece];
    while (rooks) {
        int sq = __builtin_ctzll(rooks);
        rooks &= rooks - 1;
        uint64_t targets = getRookAttacks(sq, board.occBB[BOTH]) & targetMask;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            int cap = board.pieceOnSq[toSq];
            pseudoMoves.emplace_back(sq, toSq, rookPiece, cap);
        }
    }

    int queenPiece = (side == WHITE) ? W_QUEEN : B_QUEEN;
    uint64_t queens = board.pieceBB[queenPiece];
    while (queens) {
        int sq = __builtin_ctzll(queens);
        queens &= queens - 1;
        uint64_t targets = getQueenAttacks(sq, board.occBB[BOTH]) & targetMask;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            int cap = board.pieceOnSq[toSq];
            pseudoMoves.emplace_back(sq, toSq, queenPiece, cap);
        }
    }

    int kingPiece = (side == WHITE) ? W_KING : B_KING;
    int kingSq = board.getKingSquare(side);
    if (kingSq != SQ_NONE) {
        uint64_t targets = kingAttacks[kingSq] & targetMask;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            int cap = board.pieceOnSq[toSq];
            pseudoMoves.emplace_back(kingSq, toSq, kingPiece, cap);
        }

        if (genQuiets && !inCheck(board, side)) {
            if (side == WHITE) {
                if ((board.castlingRights & WHITE_OO) &&
                    board.pieceOnSq[F1] == NO_PIECE && board.pieceOnSq[G1] == NO_PIECE &&
                    board.pieceOnSq[H1] == W_ROOK &&
                    !isSquareAttacked(board, F1, BLACK) && !isSquareAttacked(board, G1, BLACK)) {
                    pseudoMoves.emplace_back(E1, G1, W_KING, NO_PIECE, NO_PIECE, true);
                }
                if ((board.castlingRights & WHITE_OOO) &&
                    board.pieceOnSq[D1] == NO_PIECE && board.pieceOnSq[C1] == NO_PIECE && board.pieceOnSq[B1] == NO_PIECE &&
                    board.pieceOnSq[A1] == W_ROOK &&
                    !isSquareAttacked(board, D1, BLACK) && !isSquareAttacked(board, C1, BLACK)) {
                    pseudoMoves.emplace_back(E1, C1, W_KING, NO_PIECE, NO_PIECE, true);
                }
            } else {
                if ((board.castlingRights & BLACK_OO) &&
                    board.pieceOnSq[F8] == NO_PIECE && board.pieceOnSq[G8] == NO_PIECE &&
                    board.pieceOnSq[H8] == B_ROOK &&
                    !isSquareAttacked(board, F8, WHITE) && !isSquareAttacked(board, G8, WHITE)) {
                    pseudoMoves.emplace_back(E8, G8, B_KING, NO_PIECE, NO_PIECE, true);
                }
                if ((board.castlingRights & BLACK_OOO) &&
                    board.pieceOnSq[D8] == NO_PIECE && board.pieceOnSq[C8] == NO_PIECE && board.pieceOnSq[B8] == NO_PIECE &&
                    board.pieceOnSq[A8] == B_ROOK &&
                    !isSquareAttacked(board, D8, WHITE) && !isSquareAttacked(board, C8, WHITE)) {
                    pseudoMoves.emplace_back(E8, C8, B_KING, NO_PIECE, NO_PIECE, true);
                }
            }
        }
    }
}

void generateLegalMoves(Board& board, MoveList& legalMoves, MoveGenType type) {
    legalMoves.clear();
    int side = board.sideToMove;
    int enemy = side ^ 1;
    int kingSq = board.getKingSquare(side);

    if (kingSq == SQ_NONE) {
        MoveList pseudoMoves;
        generatePseudoMoves(board, pseudoMoves, type);
        for (int i = 0; i < pseudoMoves.count; ++i) {
            const Move& m = pseudoMoves.moves[i];
            board.applyMove(m);
            if (!inCheck(board, side)) {
                legalMoves.push_back(m);
            }
            board.undoMove(m);
        }
        return;
    }

    bool genCaptures = (type == GEN_ALL || type == GEN_CAPTURES);
    bool genQuiets = (type == GEN_ALL || type == GEN_QUIETS);
    uint64_t occ = board.occBB[BOTH];
    uint64_t occNoKing = occ ^ (1ULL << kingSq);

    uint64_t targetMask = 0ULL;
    if (genCaptures && genQuiets) {
        targetMask = ~board.occBB[side];
    } else if (genCaptures) {
        targetMask = board.occBB[enemy];
    } else {
        targetMask = ~occ;
    }

    uint64_t checkers = 0ULL;
    uint64_t pinnedBB = computeCheckersAndPins(board, kingSq, side, checkers);
    bool singleCheck = false;
    uint64_t evasionMask = ~0ULL;

    if (checkers) {
        if (checkers & (checkers - 1)) {
            int kingPiece = (side == WHITE) ? W_KING : B_KING;
            uint64_t targets = kingAttacks[kingSq] & targetMask;
            while (targets) {
                int toSq = __builtin_ctzll(targets);
                targets &= targets - 1;
                if (!isSquareAttackedOcc(board, toSq, enemy, occNoKing)) {
                    legalMoves.emplace_back(kingSq, toSq, kingPiece, board.pieceOnSq[toSq]);
                }
            }
            return;
        }
        singleCheck = true;
        int checkerSq = __builtin_ctzll(checkers);
        evasionMask = checkers | betweenBB[kingSq][checkerSq];
    }

    auto tryAddEP = [&](int from, int to, int pawnPiece, int capPawn) {
        Move m(from, to, pawnPiece, capPawn, NO_PIECE, false, true, false);
        board.applyMove(m);
        if (!inCheck(board, side)) {
            legalMoves.push_back(m);
        }
        board.undoMove(m);
    };

    if (side == WHITE) {
        uint64_t pawns = board.pieceBB[W_PAWN];
        while (pawns) {
            int sq = __builtin_ctzll(pawns);
            pawns &= pawns - 1;
            int f = squareFile(sq);
            int r = squareRank(sq);
            uint64_t pinRay = (pinnedBB & (1ULL << sq)) ? lineBB[kingSq][sq] : ~0ULL;

            int singleSq = sq + 8;
            if (board.pieceOnSq[singleSq] == NO_PIECE) {
                uint64_t singleBit = 1ULL << singleSq;
                if (r == 6) {
                    if (genCaptures && (evasionMask & singleBit) && (pinRay & singleBit)) {
                        legalMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_QUEEN);
                        legalMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_ROOK);
                        legalMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_BISHOP);
                        legalMoves.emplace_back(sq, singleSq, W_PAWN, NO_PIECE, W_KNIGHT);
                    }
                } else if (genQuiets) {
                    if ((evasionMask & singleBit) && (pinRay & singleBit)) {
                        legalMoves.emplace_back(sq, singleSq, W_PAWN);
                    }
                    if (r == 1) {
                        int doubleSq = sq + 16;
                        uint64_t doubleBit = 1ULL << doubleSq;
                        if (board.pieceOnSq[doubleSq] == NO_PIECE &&
                            (evasionMask & doubleBit) && (pinRay & doubleBit)) {
                            legalMoves.emplace_back(sq, doubleSq, W_PAWN, NO_PIECE, NO_PIECE, false, false, true);
                        }
                    }
                }
            }

            if (genCaptures) {
                if (f > 0) {
                    int capSq = sq + 7;
                    uint64_t capBit = 1ULL << capSq;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemy) {
                        if ((evasionMask & capBit) && (pinRay & capBit)) {
                            if (r == 6) {
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_QUEEN);
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_ROOK);
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_BISHOP);
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_KNIGHT);
                            } else {
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece);
                            }
                        }
                    } else if (capSq == board.epSquare) {
                        tryAddEP(sq, capSq, W_PAWN, B_PAWN);
                    }
                }
                if (f < 7) {
                    int capSq = sq + 9;
                    uint64_t capBit = 1ULL << capSq;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemy) {
                        if ((evasionMask & capBit) && (pinRay & capBit)) {
                            if (r == 6) {
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_QUEEN);
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_ROOK);
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_BISHOP);
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece, W_KNIGHT);
                            } else {
                                legalMoves.emplace_back(sq, capSq, W_PAWN, capPiece);
                            }
                        }
                    } else if (capSq == board.epSquare) {
                        tryAddEP(sq, capSq, W_PAWN, B_PAWN);
                    }
                }
            }
        }
    } else {
        uint64_t pawns = board.pieceBB[B_PAWN];
        while (pawns) {
            int sq = __builtin_ctzll(pawns);
            pawns &= pawns - 1;
            int f = squareFile(sq);
            int r = squareRank(sq);
            uint64_t pinRay = (pinnedBB & (1ULL << sq)) ? lineBB[kingSq][sq] : ~0ULL;

            int singleSq = sq - 8;
            if (board.pieceOnSq[singleSq] == NO_PIECE) {
                uint64_t singleBit = 1ULL << singleSq;
                if (r == 1) {
                    if (genCaptures && (evasionMask & singleBit) && (pinRay & singleBit)) {
                        legalMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_QUEEN);
                        legalMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_ROOK);
                        legalMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_BISHOP);
                        legalMoves.emplace_back(sq, singleSq, B_PAWN, NO_PIECE, B_KNIGHT);
                    }
                } else if (genQuiets) {
                    if ((evasionMask & singleBit) && (pinRay & singleBit)) {
                        legalMoves.emplace_back(sq, singleSq, B_PAWN);
                    }
                    if (r == 6) {
                        int doubleSq = sq - 16;
                        uint64_t doubleBit = 1ULL << doubleSq;
                        if (board.pieceOnSq[doubleSq] == NO_PIECE &&
                            (evasionMask & doubleBit) && (pinRay & doubleBit)) {
                            legalMoves.emplace_back(sq, doubleSq, B_PAWN, NO_PIECE, NO_PIECE, false, false, true);
                        }
                    }
                }
            }

            if (genCaptures) {
                if (f > 0) {
                    int capSq = sq - 9;
                    uint64_t capBit = 1ULL << capSq;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemy) {
                        if ((evasionMask & capBit) && (pinRay & capBit)) {
                            if (r == 1) {
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_QUEEN);
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_ROOK);
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_BISHOP);
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_KNIGHT);
                            } else {
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece);
                            }
                        }
                    } else if (capSq == board.epSquare) {
                        tryAddEP(sq, capSq, B_PAWN, W_PAWN);
                    }
                }
                if (f < 7) {
                    int capSq = sq - 7;
                    uint64_t capBit = 1ULL << capSq;
                    int capPiece = board.pieceOnSq[capSq];
                    if (capPiece != NO_PIECE && pieceColor(capPiece) == enemy) {
                        if ((evasionMask & capBit) && (pinRay & capBit)) {
                            if (r == 1) {
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_QUEEN);
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_ROOK);
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_BISHOP);
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece, B_KNIGHT);
                            } else {
                                legalMoves.emplace_back(sq, capSq, B_PAWN, capPiece);
                            }
                        }
                    } else if (capSq == board.epSquare) {
                        tryAddEP(sq, capSq, B_PAWN, W_PAWN);
                    }
                }
            }
        }
    }

    uint64_t allowedTargets = targetMask & evasionMask;

    int knightPiece = (side == WHITE) ? W_KNIGHT : B_KNIGHT;
    uint64_t knights = board.pieceBB[knightPiece] & ~pinnedBB;
    while (knights) {
        int sq = __builtin_ctzll(knights);
        knights &= knights - 1;
        uint64_t targets = knightAttacks[sq] & allowedTargets;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            legalMoves.emplace_back(sq, toSq, knightPiece, board.pieceOnSq[toSq]);
        }
    }

    int bishopPiece = (side == WHITE) ? W_BISHOP : B_BISHOP;
    uint64_t bishops = board.pieceBB[bishopPiece];
    while (bishops) {
        int sq = __builtin_ctzll(bishops);
        bishops &= bishops - 1;
        uint64_t pinRay = (pinnedBB & (1ULL << sq)) ? lineBB[kingSq][sq] : ~0ULL;
        uint64_t targets = getBishopAttacks(sq, occ) & allowedTargets & pinRay;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            legalMoves.emplace_back(sq, toSq, bishopPiece, board.pieceOnSq[toSq]);
        }
    }

    int rookPiece = (side == WHITE) ? W_ROOK : B_ROOK;
    uint64_t rooks = board.pieceBB[rookPiece];
    while (rooks) {
        int sq = __builtin_ctzll(rooks);
        rooks &= rooks - 1;
        uint64_t pinRay = (pinnedBB & (1ULL << sq)) ? lineBB[kingSq][sq] : ~0ULL;
        uint64_t targets = getRookAttacks(sq, occ) & allowedTargets & pinRay;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            legalMoves.emplace_back(sq, toSq, rookPiece, board.pieceOnSq[toSq]);
        }
    }

    int queenPiece = (side == WHITE) ? W_QUEEN : B_QUEEN;
    uint64_t queens = board.pieceBB[queenPiece];
    while (queens) {
        int sq = __builtin_ctzll(queens);
        queens &= queens - 1;
        uint64_t pinRay = (pinnedBB & (1ULL << sq)) ? lineBB[kingSq][sq] : ~0ULL;
        uint64_t targets = getQueenAttacks(sq, occ) & allowedTargets & pinRay;
        while (targets) {
            int toSq = __builtin_ctzll(targets);
            targets &= targets - 1;
            legalMoves.emplace_back(sq, toSq, queenPiece, board.pieceOnSq[toSq]);
        }
    }

    int kingPiece = (side == WHITE) ? W_KING : B_KING;
    uint64_t kTargets = kingAttacks[kingSq] & targetMask;
    while (kTargets) {
        int toSq = __builtin_ctzll(kTargets);
        kTargets &= kTargets - 1;
        if (!isSquareAttackedOcc(board, toSq, enemy, occNoKing)) {
            legalMoves.emplace_back(kingSq, toSq, kingPiece, board.pieceOnSq[toSq]);
        }
    }

    if (genQuiets && !singleCheck) {
        if (side == WHITE) {
            if ((board.castlingRights & WHITE_OO) &&
                board.pieceOnSq[F1] == NO_PIECE && board.pieceOnSq[G1] == NO_PIECE &&
                board.pieceOnSq[H1] == W_ROOK &&
                !isSquareAttackedOcc(board, F1, BLACK, occ) && !isSquareAttackedOcc(board, G1, BLACK, occ)) {
                legalMoves.emplace_back(E1, G1, W_KING, NO_PIECE, NO_PIECE, true);
            }
            if ((board.castlingRights & WHITE_OOO) &&
                board.pieceOnSq[D1] == NO_PIECE && board.pieceOnSq[C1] == NO_PIECE && board.pieceOnSq[B1] == NO_PIECE &&
                board.pieceOnSq[A1] == W_ROOK &&
                !isSquareAttackedOcc(board, D1, BLACK, occ) && !isSquareAttackedOcc(board, C1, BLACK, occ)) {
                legalMoves.emplace_back(E1, C1, W_KING, NO_PIECE, NO_PIECE, true);
            }
        } else {
            if ((board.castlingRights & BLACK_OO) &&
                board.pieceOnSq[F8] == NO_PIECE && board.pieceOnSq[G8] == NO_PIECE &&
                board.pieceOnSq[H8] == B_ROOK &&
                !isSquareAttackedOcc(board, F8, WHITE, occ) && !isSquareAttackedOcc(board, G8, WHITE, occ)) {
                legalMoves.emplace_back(E8, G8, B_KING, NO_PIECE, NO_PIECE, true);
            }
            if ((board.castlingRights & BLACK_OOO) &&
                board.pieceOnSq[D8] == NO_PIECE && board.pieceOnSq[C8] == NO_PIECE && board.pieceOnSq[B8] == NO_PIECE &&
                board.pieceOnSq[A8] == B_ROOK &&
                !isSquareAttackedOcc(board, D8, WHITE, occ) && !isSquareAttackedOcc(board, C8, WHITE, occ)) {
                legalMoves.emplace_back(E8, C8, B_KING, NO_PIECE, NO_PIECE, true);
            }
        }
    }
}

std::vector<Move> generateLegalMoves(Board& board, MoveGenType type) {
    MoveList legalMoves;
    generateLegalMoves(board, legalMoves, type);
    return std::vector<Move>(legalMoves.begin(), legalMoves.end());
}

bool isCheckmate(Board& board) {
    if (!inCheck(board, board.getSideToMove())) return false;
    MoveList moves;
    generateLegalMoves(board, moves);
    return moves.empty();
}

bool isStalemate(Board& board) {
    if (inCheck(board, board.getSideToMove())) return false;
    MoveList moves;
    generateLegalMoves(board, moves);
    return moves.empty();
}

bool isDraw(Board& board) {
    return isStalemate(board) ||
           board.isFiftyMoveDraw() ||
           board.isThreefoldRepetition() ||
           board.isInsufficientMaterial();
}

uint64_t perft(Board& board, int depth) {
    if (depth == 0) return 1ULL;

    MoveList moves;
    generateLegalMoves(board, moves);
    if (depth == 1) return static_cast<uint64_t>(moves.count);

    uint64_t nodes = 0;
    for (int i = 0; i < moves.count; ++i) {
        board.applyMove(moves.moves[i]);
        nodes += perft(board, depth - 1);
        board.undoMove(moves.moves[i]);
    }
    return nodes;
}

struct PerftTestCase {
    const char* name;
    const char* fen;
    int depth;
    uint64_t expectedNodes;
};

bool runPerftSuite() {
    initAttackTables();
    Board::initZobrist();

    std::vector<PerftTestCase> suite = {

        {"Startpos Depth 1", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 1, 20ULL},
        {"Startpos Depth 2", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 2, 400ULL},
        {"Startpos Depth 3", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 3, 8902ULL},
        {"Startpos Depth 4", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4, 197281ULL},
        {"Startpos Depth 5", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 5, 4865609ULL},

        {"Kiwipete Depth 1", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 1, 48ULL},
        {"Kiwipete Depth 2", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 2, 2039ULL},
        {"Kiwipete Depth 3", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3, 97862ULL},
        {"Kiwipete Depth 4", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 4, 4085603ULL},

        {"Position 3 Depth 1", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 1, 14ULL},
        {"Position 3 Depth 2", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 2, 191ULL},
        {"Position 3 Depth 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 3, 2812ULL},
        {"Position 3 Depth 4", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 4, 43238ULL},
        {"Position 3 Depth 5", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624ULL},

        {"Position 4 Depth 1", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 1, 6ULL},
        {"Position 4 Depth 2", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 2, 264ULL},
        {"Position 4 Depth 3", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 3, 9467ULL},
        {"Position 4 Depth 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333ULL},

        {"Position 5 Depth 1", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 1, 44ULL},
        {"Position 5 Depth 2", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 2, 1486ULL},
        {"Position 5 Depth 3", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3, 62379ULL},
        {"Position 5 Depth 4", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 4, 2103487ULL}
    };

    std::cout << "========================================================\n";
    std::cout << "          VORAXIS CHESS ENGINE - PERFT TEST SUITE       \n";
    std::cout << "========================================================\n";

    bool allPassed = true;
    uint64_t totalNodes = 0;
    auto overallStart = std::chrono::high_resolution_clock::now();

    Board board;
    for (const auto& test : suite) {
        board.loadFEN(test.fen);
        auto tStart = std::chrono::high_resolution_clock::now();
        uint64_t nodes = perft(board, test.depth);
        auto tEnd = std::chrono::high_resolution_clock::now();
        double ms = std::chrono::duration<double, std::milli>(tEnd - tStart).count();

        totalNodes += nodes;
        bool pass = (nodes == test.expectedNodes);
        if (!pass) allPassed = false;

        std::cout << std::left << std::setw(22) << test.name
                  << " Nodes: " << std::setw(10) << nodes
                  << " Expected: " << std::setw(10) << test.expectedNodes
                  << " Time: " << std::setw(8) << std::fixed << std::setprecision(1) << ms << " ms "
                  << (pass ? "[ PASS ]" : "[ FAIL ]") << "\n";
    }

    auto overallEnd = std::chrono::high_resolution_clock::now();
    double totalSeconds = std::chrono::duration<double>(overallEnd - overallStart).count();
    double nps = (totalSeconds > 0.0) ? (totalNodes / totalSeconds) : 0.0;

    std::cout << "--------------------------------------------------------\n";
    std::cout << "Total Nodes: " << totalNodes << " in " << std::fixed << std::setprecision(3)
              << totalSeconds << " s (" << static_cast<uint64_t>(nps) << " nodes/sec)\n";
    std::cout << "Test Suite Result: " << (allPassed ? "ALL TESTS PASSED! PERFECT MOVE GENERATION." : "SOME TESTS FAILED!") << "\n";
    std::cout << "========================================================\n";

    return allPassed;
}

}
}
