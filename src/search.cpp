#include "search.h"
#include "threadpool.h"
#include "board.h"
#include "evaluate.h"
#include "syzygy_bridge.h"
#include "see.h"
#include <iostream>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#ifndef _WIN32
#include <sys/select.h>
#include <unistd.h>
#endif

namespace Voraxis {
namespace Search {

std::atomic<bool> stopSearch(false);
std::atomic<bool> quitRequested(false);
std::unique_ptr<TTCluster[]> ttClusters;
size_t ttClusterMask = 0;
size_t ttClusterCount = 0;
std::atomic<uint8_t> ttGen(0);

static int lmrTable[64][64];
static bool lmrInitialized = false;

static void initLMRTable() {
    if (lmrInitialized) return;
    for (int d = 0; d < 64; ++d) {
        for (int m = 0; m < 64; ++m) {
            if (d == 0 || m == 0) {
                lmrTable[d][m] = 0;
            } else {
                lmrTable[d][m] = static_cast<int>(0.75 + std::log(static_cast<double>(d)) * std::log(static_cast<double>(m)) / 2.25);
            }
        }
    }
    lmrInitialized = true;
}

uint16_t packMove(const Move& m) {
    if (m.from < 0 || m.from > 63 || m.to < 0 || m.to > 63 || m.from == m.to) {
        return 0;
    }
    uint16_t special = 0;
    uint16_t promo = 0;
    if (m.promotion != NO_PIECE) {
        special = 1;
        int pt = pieceType(m.promotion);
        promo = static_cast<uint16_t>(std::max(0, std::min(3, pt - KNIGHT)));
    } else if (m.isEnPassant) {
        special = 2;
    } else if (m.isCastling) {
        special = 3;
    }
    return static_cast<uint16_t>(m.from | (m.to << 6) | (promo << 12) | (special << 14));
}

Move unpackMove(uint16_t m16, const Board& board) {
    if (m16 == 0) return Move();
    int from = m16 & 0x3F;
    int to = (m16 >> 6) & 0x3F;
    int promoCode = (m16 >> 12) & 0x3;
    int special = (m16 >> 14) & 0x3;
    int piece = board.pieceOnSq[from];
    if (piece == NO_PIECE) return Move();
    int side = pieceColor(piece);
    bool isEP = (special == 2);
    bool isCastle = (special == 3);
    int promo = (special == 1) ? ((side == WHITE ? W_KNIGHT : B_KNIGHT) + promoCode) : NO_PIECE;
    int cap = isEP ? (side == WHITE ? B_PAWN : W_PAWN) : board.pieceOnSq[to];
    bool isDPP = (pieceType(piece) == PAWN && std::abs(squareRank(to) - squareRank(from)) == 2);
    return Move(from, to, piece, cap, promo, isCastle, isEP, isDPP);
}

int scoreToTT(int score, int ply) {
    if (score == VALUE_NONE || score >= VALUE_INFINITE || score <= -VALUE_INFINITE) return score;
    if (score >= TB_WIN_THRESHOLD) return std::min(score + ply, MATE_SCORE);
    if (score <= -TB_WIN_THRESHOLD) return std::max(score - ply, -MATE_SCORE);
    return score;
}

int scoreFromTT(int score, int ply) {
    if (score == VALUE_NONE || score >= VALUE_INFINITE || score <= -VALUE_INFINITE) return score;
    if (score >= TB_WIN_THRESHOLD) return score - ply;
    if (score <= -TB_WIN_THRESHOLD) return score + ply;
    return score;
}

static inline uint64_t packTTPayload(const TTData& d) {
    return (static_cast<uint64_t>(d.move16))
         | (static_cast<uint64_t>(static_cast<uint16_t>(d.score)) << 16)
         | (static_cast<uint64_t>(static_cast<uint16_t>(d.staticEval)) << 32)
         | (static_cast<uint64_t>(static_cast<uint8_t>(d.depth)) << 48)
         | (static_cast<uint64_t>(d.genBound8) << 56);
}

static inline TTData unpackTTPayload(uint64_t raw) {
    TTData d;
    d.move16 = static_cast<uint16_t>(raw & 0xFFFFULL);
    d.score = static_cast<int16_t>((raw >> 16) & 0xFFFFULL);
    d.staticEval = static_cast<int16_t>((raw >> 32) & 0xFFFFULL);
    d.depth = static_cast<int8_t>((raw >> 48) & 0xFFULL);
    d.genBound8 = static_cast<uint8_t>((raw >> 56) & 0xFFULL);
    return d;
}

void prefetchTT(uint64_t key) {
#if defined(__GNUC__) || defined(__clang__)
    if (ttClusters) {
        __builtin_prefetch(&ttClusters[key & ttClusterMask]);
    }
#else
    (void)key;
#endif
}

bool probeTT(uint64_t key, TTData& out) {
    if (!ttClusters) return false;
    TTCluster& cluster = ttClusters[key & ttClusterMask];
    for (int i = 0; i < 4; ++i) {
        uint64_t raw = cluster.entries[i].data.load(std::memory_order_relaxed);
        uint64_t xk = cluster.entries[i].keyXorData.load(std::memory_order_relaxed);
        if ((xk ^ raw) == key) {
            TTData d = unpackTTPayload(raw);
            if (d.flag() != TT_NONE) {
                out = d;
                return true;
            }
        }
    }
    return false;
}

void storeTT(uint64_t key, int depth, int score, TTFlag flag, Move bestMove, int ply, int staticEval, bool ttPV) {
    if (!ttClusters) return;
    TTCluster& cluster = ttClusters[key & ttClusterMask];
    uint8_t curGen = static_cast<uint8_t>(ttGen.load(std::memory_order_relaxed) & 0xF8);
    uint16_t newMove16 = packMove(bestMove);
    int8_t clampedDepth = static_cast<int8_t>(std::max(-128, std::min(127, depth)));

    int replaceIdx = 0;
    int worstValue = 1000000;

    for (int i = 0; i < 4; ++i) {
        uint64_t raw = cluster.entries[i].data.load(std::memory_order_relaxed);
        uint64_t xk = cluster.entries[i].keyXorData.load(std::memory_order_relaxed);
        TTData d = unpackTTPayload(raw);
        TTFlag oldFlag = d.flag();

        if (oldFlag == TT_NONE) {
            replaceIdx = i;
            TTData nd;
            nd.move16 = newMove16;
            nd.score = static_cast<int16_t>(scoreToTT(score, ply));
            nd.staticEval = static_cast<int16_t>(staticEval);
            nd.depth = clampedDepth;
            nd.genBound8 = static_cast<uint8_t>(curGen | (ttPV ? 0x04 : 0) | (flag & 0x03));
            uint64_t nraw = packTTPayload(nd);
            cluster.entries[replaceIdx].data.store(nraw, std::memory_order_relaxed);
            cluster.entries[replaceIdx].keyXorData.store(key ^ nraw, std::memory_order_relaxed);
            return;
        }

        if ((xk ^ raw) == key) {
            uint8_t oldAge = static_cast<uint8_t>((256 + curGen - d.gen()) & 0xF8);
            bool shouldReplace = (flag == TT_EXACT)
                              || (static_cast<int>(clampedDepth) + 4 + (ttPV ? 2 : 0) > static_cast<int>(d.depth))
                              || (oldAge > 0);
            if (shouldReplace) {
                TTData nd;
                nd.move16 = (newMove16 != 0) ? newMove16 : d.move16;
                nd.score = static_cast<int16_t>(scoreToTT(score, ply));
                nd.staticEval = (staticEval != VALUE_NONE) ? static_cast<int16_t>(staticEval) : d.staticEval;
                nd.depth = clampedDepth;
                nd.genBound8 = static_cast<uint8_t>(curGen | ((ttPV || d.isPV()) ? 0x04 : 0) | (flag & 0x03));
                uint64_t nraw = packTTPayload(nd);
                cluster.entries[i].data.store(nraw, std::memory_order_relaxed);
                cluster.entries[i].keyXorData.store(key ^ nraw, std::memory_order_relaxed);
            } else if (newMove16 != 0 && d.move16 == 0) {
                d.move16 = newMove16;
                uint64_t nraw = packTTPayload(d);
                cluster.entries[i].data.store(nraw, std::memory_order_relaxed);
                cluster.entries[i].keyXorData.store(key ^ nraw, std::memory_order_relaxed);
            }
            return;
        }

        uint8_t oldAge = static_cast<uint8_t>((256 + curGen - d.gen()) & 0xF8);
        int value = static_cast<int>(d.depth) - static_cast<int>(oldAge);
        if (value < worstValue) {
            worstValue = value;
            replaceIdx = i;
        }
    }

    TTData nd;
    nd.move16 = newMove16;
    nd.score = static_cast<int16_t>(scoreToTT(score, ply));
    nd.staticEval = static_cast<int16_t>(staticEval);
    nd.depth = clampedDepth;
    nd.genBound8 = static_cast<uint8_t>(curGen | (ttPV ? 0x04 : 0) | (flag & 0x03));
    uint64_t nraw = packTTPayload(nd);
    cluster.entries[replaceIdx].data.store(nraw, std::memory_order_relaxed);
    cluster.entries[replaceIdx].keyXorData.store(key ^ nraw, std::memory_order_relaxed);
}

void clearTT() {
    ttGen.store(0, std::memory_order_relaxed);
    if (!ttClusters) {
        setTTSize(64);
        return;
    }
    for (size_t c = 0; c < ttClusterCount; ++c) {
        for (int i = 0; i < 4; ++i) {
            ttClusters[c].entries[i].data.store(0ULL, std::memory_order_relaxed);
            ttClusters[c].entries[i].keyXorData.store(0ULL, std::memory_order_relaxed);
        }
    }
}

void setTTSize(size_t mbSize) {
    mbSize = std::max<size_t>(1, std::min<size_t>(mbSize, 2048));
    size_t targetClusters = (mbSize * 1024 * 1024) / sizeof(TTCluster);
    size_t clusters = 1;
    while (clusters * 2 <= targetClusters) {
        clusters *= 2;
    }
    ttClusters.reset(new TTCluster[clusters]);
    ttClusterCount = clusters;
    ttClusterMask = clusters - 1;
    clearTT();
}

int getHashFull() {
    if (!ttClusters || ttClusterCount == 0) return 0;
    size_t sampleClusters = std::min<size_t>(250, ttClusterCount);
    uint8_t curGen = static_cast<uint8_t>(ttGen.load(std::memory_order_relaxed) & 0xF8);
    int used = 0;
    for (size_t c = 0; c < sampleClusters; ++c) {
        for (int i = 0; i < 4; ++i) {
            uint64_t raw = ttClusters[c].entries[i].data.load(std::memory_order_relaxed);
            uint8_t gb = static_cast<uint8_t>((raw >> 56) & 0xFFULL);
            if ((gb & 0x03) != TT_NONE && (gb & 0xF8) == curGen) {
                used++;
            }
        }
    }
    return (used * 1000) / static_cast<int>(sampleClusters * 4);
}

long long nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()
    ).count();
}

void checkTime(int threadId, const SearchLimits& limits, long long nodes) {
    if (threadId != 0) return;
    if ((nodes & 1023) == 0) {
        if (limits.time > 0 && nowMs() - limits.startTime >= limits.time) {
            stopSearch.store(true, std::memory_order_relaxed);
            return;
        }
        if (limits.maxNodes > 0 && ThreadPool::getTotalNodes() >= limits.maxNodes) {
            stopSearch.store(true, std::memory_order_relaxed);
            return;
        }
        if ((nodes & 2047) == 0) {
#ifdef _WIN32
            static HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
            DWORD bytesAvail = 0;
            if (PeekNamedPipe(hStdin, NULL, 0, NULL, &bytesAvail, NULL) && bytesAvail > 0) {
                std::string line;
                if (std::getline(std::cin, line)) {
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    if (line == "stop") {
                        stopSearch.store(true, std::memory_order_relaxed);
                    } else if (line == "quit") {
                        stopSearch.store(true, std::memory_order_relaxed);
                        quitRequested.store(true, std::memory_order_relaxed);
                    }
                }
            }
#else
            fd_set fds;
            FD_ZERO(&fds);
            FD_SET(STDIN_FILENO, &fds);
            struct timeval tv = {0, 0};
            if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0) {
                std::string line;
                if (std::getline(std::cin, line)) {
                    if (!line.empty() && line.back() == '\r') line.pop_back();
                    if (line == "stop") {
                        stopSearch.store(true, std::memory_order_relaxed);
                    } else if (line == "quit") {
                        stopSearch.store(true, std::memory_order_relaxed);
                        quitRequested.store(true, std::memory_order_relaxed);
                    }
                }
            }
#endif
        }
    }
}

int getPieceValue(int pType) {
    constexpr int arr[] = {100, 300, 350, 500, 900, 10000};
    return arr[pType];
}

bool isPseudoLegal(const Board& b, const Move& m) {
    if (m.from < 0 || m.from > 63 || m.to < 0 || m.to > 63 || m.from == m.to) return false;
    int side = b.getSideToMove();
    int p = b.pieceOnSq[m.from];
    if (p == NO_PIECE || pieceColor(p) != side) return false;
    if (m.piece != p) return false;

    int pt = pieceType(p);
    int cap = b.pieceOnSq[m.to];

    if (m.isCastling && pt != KING) return false;
    if (m.isDoublePawnPush && pt != PAWN) return false;

    if (m.isEnPassant) {
        if (pt != PAWN) return false;
        if (m.to != b.epSquare || cap != NO_PIECE) return false;
        if (m.promotion != NO_PIECE) return false;
        int enemyPawn = (side == WHITE) ? B_PAWN : W_PAWN;
        int capSq = (side == WHITE) ? (m.to - 8) : (m.to + 8);
        if (m.captured != enemyPawn || b.pieceOnSq[capSq] != enemyPawn) return false;
    } else {
        if (cap != NO_PIECE && pieceColor(cap) == side) return false;
        if (m.captured != cap) return false;
    }

    if (m.promotion != NO_PIECE) {
        if (pt != PAWN) return false;
        if (pieceColor(m.promotion) != side) return false;
        int prt = pieceType(m.promotion);
        if (prt != KNIGHT && prt != BISHOP && prt != ROOK && prt != QUEEN) return false;
        if (squareRank(m.to) != (side == WHITE ? 7 : 0)) return false;
    } else if (pt == PAWN && squareRank(m.to) == (side == WHITE ? 7 : 0)) {
        return false;
    }

    uint64_t occ = b.occBB[BOTH];

    switch (pt) {
        case PAWN: {
            int dir = (side == WHITE) ? 8 : -8;
            int startRank = (side == WHITE) ? 1 : 6;
            int rFrom = squareRank(m.from);
            int rTo = squareRank(m.to);
            int fFrom = squareFile(m.from);
            int fTo = squareFile(m.to);
            if (fFrom == fTo) {
                if (m.isEnPassant) return false;
                if (m.to == m.from + dir && cap == NO_PIECE && !m.isDoublePawnPush) return true;
                if (m.isDoublePawnPush && rFrom == startRank && m.to == m.from + 2 * dir &&
                    b.pieceOnSq[m.from + dir] == NO_PIECE && cap == NO_PIECE) return true;
            } else if (std::abs(fFrom - fTo) == 1 && rTo == rFrom + (side == WHITE ? 1 : -1)) {
                if (m.isDoublePawnPush) return false;
                if (m.isEnPassant) return true;
                if (cap != NO_PIECE && pieceColor(cap) != side) return true;
            }
            return false;
        }
        case KNIGHT:
            return (Movegen::getKnightAttacks(m.from) & (1ULL << m.to)) != 0;
        case BISHOP:
            return (Movegen::getBishopAttacks(m.from, occ) & (1ULL << m.to)) != 0;
        case ROOK:
            return (Movegen::getRookAttacks(m.from, occ) & (1ULL << m.to)) != 0;
        case QUEEN:
            return (Movegen::getQueenAttacks(m.from, occ) & (1ULL << m.to)) != 0;
        case KING:
            if (m.isCastling) {
                if (cap != NO_PIECE) return false;
                if (side == WHITE) {
                    if (m.from != E1) return false;
                    if (m.to == G1 && (b.castlingRights & WHITE_OO) &&
                        b.pieceOnSq[H1] == W_ROOK &&
                        !(occ & ((1ULL << F1) | (1ULL << G1)))) {
                        return !Movegen::isSquareAttacked(b, E1, BLACK) && !Movegen::isSquareAttacked(b, F1, BLACK);
                    }
                    if (m.to == C1 && (b.castlingRights & WHITE_OOO) &&
                        b.pieceOnSq[A1] == W_ROOK &&
                        !(occ & ((1ULL << D1) | (1ULL << C1) | (1ULL << B1)))) {
                        return !Movegen::isSquareAttacked(b, E1, BLACK) && !Movegen::isSquareAttacked(b, D1, BLACK);
                    }
                } else {
                    if (m.from != E8) return false;
                    if (m.to == G8 && (b.castlingRights & BLACK_OO) &&
                        b.pieceOnSq[H8] == B_ROOK &&
                        !(occ & ((1ULL << F8) | (1ULL << G8)))) {
                        return !Movegen::isSquareAttacked(b, E8, WHITE) && !Movegen::isSquareAttacked(b, F8, WHITE);
                    }
                    if (m.to == C8 && (b.castlingRights & BLACK_OOO) &&
                        b.pieceOnSq[A8] == B_ROOK &&
                        !(occ & ((1ULL << D8) | (1ULL << C8) | (1ULL << B8)))) {
                        return !Movegen::isSquareAttacked(b, E8, WHITE) && !Movegen::isSquareAttacked(b, D8, WHITE);
                    }
                }
                return false;
            }
            return (Movegen::getKingAttacks(m.from) & (1ULL << m.to)) != 0;
        default:
            return false;
    }
}

bool isLegalMove(Board& b, const Move& m) {
    if (!isPseudoLegal(b, m)) return false;
    int side = b.getSideToMove();
    b.applyMove(m);
    bool legal = !Movegen::inCheck(b, side);
    b.undoMove(m);
    return legal;
}

std::vector<Move> extractPV(Board board, int depth) {
    std::vector<Move> pv;
    std::vector<uint64_t> seen;
    for (int i = 0; i < depth && i < 64; ++i) {
        TTData entry;
        if (!probeTT(board.zobristKey, entry) || entry.move16 == 0) {
            break;
        }
        Move m = unpackMove(entry.move16, board);
        if (m.from == SQ_NONE || !isLegalMove(board, m)) break;
        if (std::find(seen.begin(), seen.end(), board.zobristKey) != seen.end()) break;
        seen.push_back(board.zobristKey);
        pv.push_back(m);
        board.applyMove(m);
    }
    return pv;
}

static inline void updateGravity(int16_t& entry, int bonus) {
    int clamped = std::max(-MAX_HISTORY, std::min(MAX_HISTORY, bonus));
    entry = static_cast<int16_t>(entry + clamped - (static_cast<int>(entry) * std::abs(clamped)) / MAX_HISTORY);
}

static inline int pickBestMove(Move* moves, int* scores, int start, int count) {
    int bestIdx = start;
    int bestScore = scores[start];
    for (int i = start + 1; i < count; ++i) {
        if (scores[i] > bestScore) {
            bestScore = scores[i];
            bestIdx = i;
        }
    }
    if (bestIdx != start) {
        std::swap(moves[start], moves[bestIdx]);
        std::swap(scores[start], scores[bestIdx]);
    }
    return bestIdx;
}

static inline int capVictimType(const Move& move) {
    if (move.isEnPassant) return PAWN;
    if (move.captured != NO_PIECE) return pieceType(move.captured);
    return PAWN;
}

static inline int mvvLvaScore(const Move& move) {
    int vicVal = getPieceValue(capVictimType(move));
    int attVal = (move.piece >= 0 && move.piece < 12) ? getPieceValue(pieceType(move.piece)) : 100;
    return vicVal * 16 - attVal;
}

SearchWorker::SearchWorker(int id) : threadId(id) {
    initLMRTable();
    reset();
}

void SearchWorker::clearHistory() {
    std::memset(historyTable, 0, sizeof(historyTable));
    std::memset(conthist, 0, sizeof(conthist));
    std::memset(capHist, 0, sizeof(capHist));
    std::memset(counterMoveTable, 0, sizeof(counterMoveTable));
    for (int i = 0; i < MAX_PLY + 12; ++i) {
        stack[i] = SearchStack{};
    }
}

void SearchWorker::decayHistory() {
    for (int p = 0; p < 12; ++p) {
        for (int sq = 0; sq < 64; ++sq) {
            historyTable[p][sq] = static_cast<int16_t>(historyTable[p][sq] / 2);
            for (int ct = 0; ct < 6; ++ct) {
                capHist[p][sq][ct] = static_cast<int16_t>(capHist[p][sq][ct] / 2);
            }
        }
    }
    for (int p1 = 0; p1 < 12; ++p1) {
        for (int s1 = 0; s1 < 64; ++s1) {
            for (int p2 = 0; p2 < 12; ++p2) {
                for (int s2 = 0; s2 < 64; ++s2) {
                    conthist[p1][s1][p2][s2] = static_cast<int16_t>(conthist[p1][s1][p2][s2] / 2);
                }
            }
        }
    }
}

void SearchWorker::prepareSearch() {
    searchedNodes.store(0, std::memory_order_relaxed);
    seldepth.store(0, std::memory_order_relaxed);
    bestScore = 0;
    bestMove = Move();
    decayHistory();
    for (int i = 0; i < MAX_PLY + 12; ++i) {
        stack[i] = SearchStack{};
    }
}

void SearchWorker::reset() {
    searchedNodes.store(0, std::memory_order_relaxed);
    seldepth.store(0, std::memory_order_relaxed);
    bestScore = 0;
    bestMove = Move();
    clearHistory();
}

int SearchWorker::getQuietHistory(const Move& move, int ply) const {
    if (move.piece < 0 || move.piece >= 12 || move.to < 0 || move.to >= 64) return 0;
    const SearchStack* ss = &stack[ply + 4];
    int score = historyTable[move.piece][move.to];
    if (ss[-1].contHistEntry) score += ss[-1].contHistEntry[move.piece][move.to];
    if (ss[-2].contHistEntry) score += ss[-2].contHistEntry[move.piece][move.to];
    if (ss[-4].contHistEntry) score += ss[-4].contHistEntry[move.piece][move.to];
    return score;
}

int SearchWorker::getCapHistory(const Move& move) const {
    if (move.piece < 0 || move.piece >= 12 || move.to < 0 || move.to >= 64) return 0;
    int ct = capVictimType(move);
    if (ct < 0 || ct >= 6) return 0;
    return capHist[move.piece][move.to][ct];
}

void SearchWorker::updateQuietHistory(const Move& move, int ply, int bonus) {
    if (move.piece < 0 || move.piece >= 12 || move.to < 0 || move.to >= 64) return;
    SearchStack* ss = &stack[ply + 4];
    updateGravity(historyTable[move.piece][move.to], bonus);
    if (ss[-1].contHistEntry) updateGravity(ss[-1].contHistEntry[move.piece][move.to], bonus);
    if (ss[-2].contHistEntry) updateGravity(ss[-2].contHistEntry[move.piece][move.to], bonus);
    if (ss[-4].contHistEntry) updateGravity(ss[-4].contHistEntry[move.piece][move.to], bonus);
}

void SearchWorker::updateCapHistory(const Move& move, int bonus) {
    if (move.piece < 0 || move.piece >= 12 || move.to < 0 || move.to >= 64) return;
    int ct = capVictimType(move);
    if (ct < 0 || ct >= 6) return;
    updateGravity(capHist[move.piece][move.to][ct], bonus);
}

int SearchWorker::scoreMove(const Move& move, int ply, const Move& ttMove, const Move& prevMove) {
    if (ttMove.from != SQ_NONE && move == ttMove) {
        return 10000000;
    }

    if (move.captured != NO_PIECE || move.isEnPassant) {
        return 5000000 + mvvLvaScore(move) + getCapHistory(move);
    }

    if (move.promotion != NO_PIECE) {
        if (pieceType(move.promotion) == QUEEN) return 4500000;
        return -500000;
    }

    const SearchStack* ss = &stack[ply + 4];
    if (ply < MAX_PLY && move == ss->killers[0]) return 4000000;
    if (ply < MAX_PLY && move == ss->killers[1]) return 3900000;

    if (prevMove.from != SQ_NONE && prevMove.piece >= 0 && prevMove.piece < 12 &&
        prevMove.to >= 0 && prevMove.to < 64 && move == counterMoveTable[prevMove.piece][prevMove.to]) {
        return 3800000;
    }

    return getQuietHistory(move, ply);
}

void SearchWorker::getSortedMoves(Movegen::MoveList& legalMoves, int ply, const Move& prevMove) {
    Movegen::generateLegalMoves(board, legalMoves);
    Move ttMove;
    TTData entry;
    if (probeTT(board.zobristKey, entry) && entry.move16 != 0) {
        ttMove = unpackMove(entry.move16, board);
    }

    int scores[256];
    for (int i = 0; i < legalMoves.count; ++i) {
        scores[i] = scoreMove(legalMoves[i], ply, ttMove, prevMove);
    }
    for (int i = 0; i < legalMoves.count; ++i) {
        pickBestMove(legalMoves.moves, scores, i, legalMoves.count);
    }
}

class MovePicker {
public:
    enum Stage {
        STAGE_TT = 0,
        STAGE_GEN_CAPTURES,
        STAGE_GOOD_CAPTURES,
        STAGE_KILLER_1,
        STAGE_KILLER_2,
        STAGE_COUNTERMOVE,
        STAGE_GEN_QUIETS,
        STAGE_QUIETS,
        STAGE_BAD_CAPTURES,
        STAGE_GEN_EVASIONS,
        STAGE_EVASIONS,
        STAGE_DONE
    };

    SearchWorker& worker;
    Board& board;
    int ply;
    Move ttMove;
    Move prevMove;
    Move killer1;
    Move killer2;
    Move counterMove;
    bool inCheck;
    bool skipQuiets = false;
    Stage stage;
    Movegen::MoveList moves;
    int scores[256];
    int moveIndex = 0;
    Move badCaptures[256];
    int badCapCount = 0;
    int badCapIndex = 0;

    MovePicker(SearchWorker& w, int p, const Move& tt, const Move& prev, bool check)
        : worker(w), board(w.board), ply(p), ttMove(tt), prevMove(prev), inCheck(check), stage(STAGE_TT) {
        if (ply >= 0 && ply < MAX_PLY) {
            killer1 = worker.stack[ply + 4].killers[0];
            killer2 = worker.stack[ply + 4].killers[1];
        }
        if (prevMove.from != SQ_NONE && prevMove.piece >= 0 && prevMove.piece < 12 &&
            prevMove.to >= 0 && prevMove.to < 64) {
            counterMove = worker.counterMoveTable[prevMove.piece][prevMove.to];
        }
    }

    static bool isQuietMove(const Move& m) {
        return m.captured == NO_PIECE && !m.isEnPassant && m.promotion == NO_PIECE;
    }

    bool next(Move& move) {
        while (stage != STAGE_DONE) {
            switch (stage) {
                case STAGE_TT: {
                    stage = inCheck ? STAGE_GEN_EVASIONS : STAGE_GEN_CAPTURES;
                    if (ttMove.from != SQ_NONE && isLegalMove(board, ttMove)) {
                        move = ttMove;
                        return true;
                    }
                    break;
                }
                case STAGE_GEN_CAPTURES: {
                    Movegen::generateLegalMoves(board, moves, Movegen::GEN_CAPTURES);
                    int writeIdx = 0;
                    for (int i = 0; i < moves.count; ++i) {
                        Move m = moves[i];
                        if (ttMove.from != SQ_NONE && m == ttMove) continue;
                        if (m.promotion != NO_PIECE && pieceType(m.promotion) != QUEEN &&
                            m.captured == NO_PIECE && !m.isEnPassant) {
                            if (badCapCount < 256) badCaptures[badCapCount++] = m;
                            continue;
                        }
                        int sc = 0;
                        if (m.promotion != NO_PIECE && pieceType(m.promotion) == QUEEN) {
                            sc = 1000000 + ((m.captured != NO_PIECE) ? mvvLvaScore(m) : 0);
                        } else {
                            sc = mvvLvaScore(m) + worker.getCapHistory(m);
                        }
                        moves[writeIdx] = m;
                        scores[writeIdx] = sc;
                        writeIdx++;
                    }
                    moves.count = writeIdx;
                    moveIndex = 0;
                    stage = STAGE_GOOD_CAPTURES;
                    break;
                }
                case STAGE_GOOD_CAPTURES: {
                    while (moveIndex < moves.count) {
                        pickBestMove(moves.moves, scores, moveIndex, moves.count);
                        Move candidate = moves[moveIndex++];
                        if (candidate.promotion != NO_PIECE && pieceType(candidate.promotion) == QUEEN) {
                            move = candidate;
                            return true;
                        }
                        int threshold = -worker.getCapHistory(candidate) / 32;
                        if (SEE::seeGE(board, candidate, threshold)) {
                            move = candidate;
                            return true;
                        }
                        if (badCapCount < 256) {
                            badCaptures[badCapCount++] = candidate;
                        }
                    }
                    stage = skipQuiets ? STAGE_BAD_CAPTURES : STAGE_KILLER_1;
                    break;
                }
                case STAGE_KILLER_1: {
                    stage = skipQuiets ? STAGE_BAD_CAPTURES : STAGE_KILLER_2;
                    if (!skipQuiets && killer1.from != SQ_NONE && killer1 != ttMove &&
                        isQuietMove(killer1) && isLegalMove(board, killer1)) {
                        move = killer1;
                        return true;
                    }
                    break;
                }
                case STAGE_KILLER_2: {
                    stage = skipQuiets ? STAGE_BAD_CAPTURES : STAGE_COUNTERMOVE;
                    if (!skipQuiets && killer2.from != SQ_NONE && killer2 != ttMove &&
                        killer2 != killer1 && isQuietMove(killer2) && isLegalMove(board, killer2)) {
                        move = killer2;
                        return true;
                    }
                    break;
                }
                case STAGE_COUNTERMOVE: {
                    stage = skipQuiets ? STAGE_BAD_CAPTURES : STAGE_GEN_QUIETS;
                    if (!skipQuiets && counterMove.from != SQ_NONE && counterMove != ttMove &&
                        counterMove != killer1 && counterMove != killer2 &&
                        isQuietMove(counterMove) && isLegalMove(board, counterMove)) {
                        move = counterMove;
                        return true;
                    }
                    break;
                }
                case STAGE_GEN_QUIETS: {
                    if (skipQuiets) {
                        stage = STAGE_BAD_CAPTURES;
                        break;
                    }
                    Movegen::generateLegalMoves(board, moves, Movegen::GEN_QUIETS);
                    int writeIdx = 0;
                    for (int i = 0; i < moves.count; ++i) {
                        Move m = moves[i];
                        if ((ttMove.from != SQ_NONE && m == ttMove) ||
                            (killer1.from != SQ_NONE && m == killer1) ||
                            (killer2.from != SQ_NONE && m == killer2) ||
                            (counterMove.from != SQ_NONE && m == counterMove)) {
                            continue;
                        }
                        moves[writeIdx] = m;
                        scores[writeIdx] = worker.getQuietHistory(m, ply);
                        writeIdx++;
                    }
                    moves.count = writeIdx;
                    moveIndex = 0;
                    stage = STAGE_QUIETS;
                    break;
                }
                case STAGE_QUIETS: {
                    if (skipQuiets) {
                        stage = STAGE_BAD_CAPTURES;
                        break;
                    }
                    if (moveIndex < moves.count) {
                        pickBestMove(moves.moves, scores, moveIndex, moves.count);
                        move = moves[moveIndex++];
                        return true;
                    }
                    stage = STAGE_BAD_CAPTURES;
                    break;
                }
                case STAGE_BAD_CAPTURES: {
                    if (badCapIndex < badCapCount) {
                        move = badCaptures[badCapIndex++];
                        return true;
                    }
                    stage = STAGE_DONE;
                    break;
                }
                case STAGE_GEN_EVASIONS: {
                    Movegen::generateLegalMoves(board, moves, Movegen::GEN_ALL);
                    int writeIdx = 0;
                    for (int i = 0; i < moves.count; ++i) {
                        Move m = moves[i];
                        if (ttMove.from != SQ_NONE && m == ttMove) continue;
                        moves[writeIdx] = m;
                        scores[writeIdx] = worker.scoreMove(m, ply, ttMove, prevMove);
                        writeIdx++;
                    }
                    moves.count = writeIdx;
                    moveIndex = 0;
                    stage = STAGE_EVASIONS;
                    break;
                }
                case STAGE_EVASIONS: {
                    if (moveIndex < moves.count) {
                        pickBestMove(moves.moves, scores, moveIndex, moves.count);
                        move = moves[moveIndex++];
                        return true;
                    }
                    stage = STAGE_DONE;
                    break;
                }
                case STAGE_DONE:
                    return false;
            }
        }
        return false;
    }
};

int SearchWorker::quiescence(int alpha, int beta, int ply) {
    long long nodes = searchedNodes.load(std::memory_order_relaxed) + 1;
    searchedNodes.store(nodes, std::memory_order_relaxed);
    if (ply > seldepth.load(std::memory_order_relaxed)) {
        seldepth.store(ply, std::memory_order_relaxed);
    }
    checkTime(threadId, limits, nodes);
    if (stopSearch.load(std::memory_order_relaxed)) {
        return 0;
    }

    if (ply >= MAX_PLY) {
        return (board.getSideToMove() == WHITE ? 1 : -1) * Evaluate::evaluate(board);
    }

    bool inCheck = Movegen::inCheck(board, board.getSideToMove());
    if (ply > 0) {
        if (board.isRepetition(ply) || board.isInsufficientMaterial()) {
            return 0;
        }
        if (board.isFiftyMoveDraw()) {
            if (!inCheck) return 0;
            Movegen::MoveList legal;
            Movegen::generateLegalMoves(board, legal);
            return legal.empty() ? (-MATE_SCORE + ply) : 0;
        }
    }

    bool isPV = (beta - alpha > 1);
    int originalAlpha = alpha;

    TTData entry;
    Move ttMove;
    bool ttHit = probeTT(board.zobristKey, entry);
    if (ttHit) {
        ttMove = unpackMove(entry.move16, board);
        if (!isPV && board.halfmoveClock < 90) {
            int ttScore = scoreFromTT(entry.score, ply);
            TTFlag ttFlag = entry.flag();
            if (ttFlag == TT_EXACT ||
                (ttFlag == TT_LOWERBOUND && ttScore >= beta) ||
                (ttFlag == TT_UPPERBOUND && ttScore <= alpha)) {
                return ttScore;
            }
        }
    }

    int staticEval = VALUE_NONE;
    int bestScoreLocal = -VALUE_INFINITE;

    if (!inCheck) {
        if (ttHit && entry.staticEval != VALUE_NONE) {
            staticEval = entry.staticEval;
        } else {
            staticEval = (board.getSideToMove() == WHITE ? 1 : -1) * Evaluate::evaluate(board);
        }
        bestScoreLocal = staticEval;
        if (staticEval >= beta) {
            return staticEval;
        }
        if (staticEval > alpha) {
            alpha = staticEval;
        }
    }

    Movegen::MoveList legalMoves;
    if (inCheck) {
        Movegen::generateLegalMoves(board, legalMoves, Movegen::GEN_ALL);
    } else {
        Movegen::generateLegalMoves(board, legalMoves, Movegen::GEN_CAPTURES);
    }

    if (legalMoves.empty()) {
        return inCheck ? (-MATE_SCORE + ply) : bestScoreLocal;
    }

    int scores[256];
    for (int i = 0; i < legalMoves.count; ++i) {
        const Move& m = legalMoves[i];
        if (ttMove.from != SQ_NONE && m == ttMove) {
            scores[i] = 10000000;
        } else if (m.captured != NO_PIECE || m.isEnPassant) {
            scores[i] = 5000000 + mvvLvaScore(m) + getCapHistory(m);
        } else if (m.promotion != NO_PIECE && pieceType(m.promotion) == QUEEN) {
            scores[i] = 4500000;
        } else {
            scores[i] = inCheck ? getQuietHistory(m, ply) : -1000000;
        }
    }

    bool hasNonPawn = board.hasNonPawnMaterial(board.getSideToMove());
    Move bestMoveLocal;
    int movesSearched = 0;

    for (int i = 0; i < legalMoves.count; ++i) {
        pickBestMove(legalMoves.moves, scores, i, legalMoves.count);
        const Move& move = legalMoves[i];

        if (!inCheck) {
            bool isPromo = (move.promotion != NO_PIECE);
            if (isPromo && pieceType(move.promotion) != QUEEN && move.captured == NO_PIECE) {
                continue;
            }
            if (!isPromo && hasNonPawn && std::abs(alpha) < MATE_THRESHOLD) {
                int capVal = getPieceValue(capVictimType(move));
                if (staticEval + capVal + 200 <= alpha) {
                    continue;
                }
            }
            if (move.captured != NO_PIECE || move.isEnPassant) {
                if (!SEE::seeGE(board, move, 0)) {
                    continue;
                }
            }
        }

        board.applyMove(move);
        prefetchTT(board.zobristKey);
        int score = -quiescence(-beta, -alpha, ply + 1);
        board.undoMove(move);
        movesSearched++;

        if (stopSearch.load(std::memory_order_relaxed)) {
            return 0;
        }

        if (score > bestScoreLocal) {
            bestScoreLocal = score;
            bestMoveLocal = move;
            if (score > alpha) {
                alpha = score;
                if (score >= beta) {
                    storeTT(board.zobristKey, 0, score, TT_LOWERBOUND, move, ply, staticEval, ttHit && entry.isPV());
                    return score;
                }
            }
        }
    }

    if (inCheck && movesSearched == 0) {
        return -MATE_SCORE + ply;
    }

    TTFlag flag = (bestScoreLocal > originalAlpha) ? TT_EXACT : TT_UPPERBOUND;
    storeTT(board.zobristKey, 0, bestScoreLocal, flag, bestMoveLocal, ply, staticEval, ttHit && entry.isPV());
    return bestScoreLocal;
}

int SearchWorker::negamax(int depth, int alpha, int beta, int ply, bool allowNull, Move excludedMove, Move prevMove) {
    long long nodes = searchedNodes.load(std::memory_order_relaxed) + 1;
    searchedNodes.store(nodes, std::memory_order_relaxed);
    if (ply > seldepth.load(std::memory_order_relaxed)) {
        seldepth.store(ply, std::memory_order_relaxed);
    }
    checkTime(threadId, limits, nodes);
    if (stopSearch.load(std::memory_order_relaxed)) {
        return 0;
    }

    if (ply >= MAX_PLY) {
        return (board.getSideToMove() == WHITE ? 1 : -1) * Evaluate::evaluate(board);
    }

    bool inCheck = Movegen::inCheck(board, board.getSideToMove());
    SearchStack* ss = &stack[ply + 4];
    ss->inCheck = inCheck;
    ss[1].killers[0] = Move();
    ss[1].killers[1] = Move();
    ss->excludedMove = excludedMove;

    if (ply > 0) {
        if (board.isRepetition(ply) || board.isInsufficientMaterial()) {
            return 0;
        }
        if (board.isFiftyMoveDraw()) {
            if (!inCheck) return 0;
            Movegen::MoveList legal;
            Movegen::generateLegalMoves(board, legal);
            return legal.empty() ? (-MATE_SCORE + ply) : 0;
        }
    }

    if (ply > 0) {
        alpha = std::max(alpha, -MATE_SCORE + ply);
        beta = std::min(beta, MATE_SCORE - ply - 1);
        if (alpha >= beta) {
            return alpha;
        }
    }

    if (inCheck && ply < MAX_PLY - 1 && depth < MAX_PLY - 1) {
        depth++;
    }

    if (depth <= 0) {
        return quiescence(alpha, beta, ply);
    }

    bool isPV = (beta - alpha > 1);

    TTData entry;
    Move ttMove;
    int ttScore = 0;
    bool ttHit = probeTT(board.zobristKey, entry);
    if (ttHit) {
        ttMove = unpackMove(entry.move16, board);
        ttScore = scoreFromTT(entry.score, ply);
        if (ply > 0 && board.halfmoveClock < 90 && entry.depth >= depth && excludedMove.from == SQ_NONE) {
            TTFlag ttFlag = entry.flag();
            if (ttFlag == TT_EXACT) {
                return ttScore;
            }
            if (ttFlag == TT_LOWERBOUND && ttScore >= beta) {
                return ttScore;
            }
            if (ttFlag == TT_UPPERBOUND && ttScore <= alpha) {
                return ttScore;
            }
        }
    }

    if (depth >= 4 && ttMove.from == SQ_NONE && excludedMove.from == SQ_NONE) {
        depth--;
    }

    int staticEval = VALUE_NONE;
    bool improving = false;
    if (inCheck) {
        ss->staticEval = VALUE_NONE;
    } else {
        if (ttHit && entry.staticEval != VALUE_NONE) {
            staticEval = entry.staticEval;
        } else {
            staticEval = (board.getSideToMove() == WHITE ? 1 : -1) * Evaluate::evaluate(board);
        }
        ss->staticEval = staticEval;
        if (ss[-2].staticEval != VALUE_NONE) {
            improving = (staticEval > ss[-2].staticEval);
        }
    }

    if (ply > 0 && Syzygy::isLoaded() && excludedMove.from == SQ_NONE) {
        Syzygy::WDLResult wdl = Syzygy::probeWDL(board);
        if (wdl != Syzygy::WDL_FAILED) {
            int tbScore = 0;
            TTFlag tbFlag = TT_EXACT;
            if (wdl == Syzygy::WDL_WIN) {
                tbScore = TB_WIN_SCORE - ply;
                tbFlag = TT_LOWERBOUND;
            } else if (wdl == Syzygy::WDL_LOSS) {
                tbScore = -TB_WIN_SCORE + ply;
                tbFlag = TT_UPPERBOUND;
            } else {
                tbScore = 0;
                tbFlag = TT_EXACT;
            }

            if (tbFlag == TT_EXACT ||
                (tbFlag == TT_LOWERBOUND && tbScore >= beta) ||
                (tbFlag == TT_UPPERBOUND && tbScore <= alpha)) {
                storeTT(board.zobristKey, std::min(depth + 6, 127), tbScore, tbFlag, Move(), ply, staticEval, isPV);
                return tbScore;
            }
            if (isPV) {
                if (tbFlag == TT_LOWERBOUND) alpha = std::max(alpha, tbScore);
                else beta = std::min(beta, tbScore);
            }
        }
    }

    if (!isPV && !inCheck && ply > 0 && depth <= 6 && excludedMove.from == SQ_NONE && std::abs(beta) < MATE_THRESHOLD) {
        int rfpMargin = (improving ? 65 : 85) * depth;
        if (staticEval - rfpMargin >= beta) {
            return staticEval;
        }
    }

    if (depth <= 3 && !inCheck && ply > 0 && excludedMove.from == SQ_NONE) {
        int razorMargin = 300 + 150 * depth;
        if (staticEval + razorMargin <= alpha) {
            int qScore = quiescence(alpha, beta, ply);
            if (stopSearch.load(std::memory_order_relaxed)) return 0;
            if (qScore <= alpha) {
                return qScore;
            }
        }
    }

    if (allowNull && !inCheck && depth >= 3 && ply > 0 && board.hasNonPawnMaterial(board.getSideToMove()) && excludedMove.from == SQ_NONE) {
        if (staticEval >= beta) {
            int R = 2 + (depth >= 6 ? 1 : 0);
            ss->currentMove = Move();
            ss->contHistEntry = nullptr;
            board.makeNullMove();
            prefetchTT(board.zobristKey);
            int nullScore = -negamax(depth - 1 - R, -beta, -beta + 1, ply + 1, false, Move(), Move());
            board.undoNullMove();

            if (stopSearch.load(std::memory_order_relaxed)) return 0;
            if (nullScore >= beta) {
                return beta;
            }
        }
    }

    int extension = 0;
    if (ply > 0 && depth >= 6 && ttHit && ttMove.from != SQ_NONE &&
        (entry.flag() == TT_LOWERBOUND || entry.flag() == TT_EXACT) &&
        entry.depth >= depth - 3 && std::abs(ttScore) < MATE_THRESHOLD &&
        excludedMove.from == SQ_NONE) {

        int sBeta = ttScore - 2 * depth;
        int sScore = negamax(depth / 2, sBeta - 1, sBeta, ply, false, ttMove, prevMove);
        if (stopSearch.load(std::memory_order_relaxed)) return 0;
        if (sScore < sBeta) {
            extension = 1;
        }
    }

    int originalAlpha = alpha;
    Move bestMoveFound;
    int movesSearched = 0;
    Move quietsSearched[64];
    int quietsCount = 0;
    Move capturesSearched[64];
    int capturesCount = 0;
    Move move;
    MovePicker picker(*this, ply, ttMove, prevMove, inCheck);

    while (picker.next(move)) {
        if (move == excludedMove) {
            continue;
        }

        bool isCapture = (move.captured != NO_PIECE || move.isEnPassant);
        bool isPromotion = (move.promotion != NO_PIECE);
        bool isQuiet = !isCapture && !isPromotion;

        if (movesSearched > 0 && depth <= 2 && !inCheck && isQuiet && ply > 0 && excludedMove.from == SQ_NONE && std::abs(alpha) < MATE_THRESHOLD) {
            if (move != ss->killers[0] && move != ss->killers[1]) {
                int margin = (depth == 1) ? 150 : 300;
                if (staticEval + margin <= alpha) {
                    continue;
                }
            }
        }

        if (!isPV && !inCheck && isQuiet && movesSearched > 0 && ply > 0 &&
            depth <= 4 && excludedMove.from == SQ_NONE && std::abs(alpha) < MATE_THRESHOLD) {
            int lmpThreshold = improving ? (4 + depth * depth) : (3 + (depth * depth) / 2);
            if (movesSearched >= lmpThreshold) {
                continue;
            }
        }

        if (!isPV && !inCheck && isQuiet && movesSearched > 0 && ply > 0 &&
            depth <= 3 && excludedMove.from == SQ_NONE && std::abs(alpha) < MATE_THRESHOLD) {
            if (getQuietHistory(move, ply) < -1500 * depth) {
                continue;
            }
        }

        if (!isPV && !inCheck && movesSearched > 0 && ply > 0 &&
            depth <= 5 && excludedMove.from == SQ_NONE && std::abs(alpha) < MATE_THRESHOLD) {
            if (isQuiet) {
                if (depth <= 3 && !SEE::seeGE(board, move, -50 * depth)) {
                    continue;
                }
            } else if (isCapture && !isPromotion) {
                if (!SEE::seeGE(board, move, -90 * depth)) {
                    continue;
                }
            }
        }

        if (isQuiet && quietsCount < 64) {
            quietsSearched[quietsCount++] = move;
        } else if (isCapture && capturesCount < 64) {
            capturesSearched[capturesCount++] = move;
        }

        ss->currentMove = move;
        ss->contHistEntry = (move.piece >= 0 && move.piece < 12 && move.to >= 0 && move.to < 64)
            ? conthist[move.piece][move.to]
            : nullptr;

        board.applyMove(move);
        prefetchTT(board.zobristKey);
        int score = 0;
        int moveExtension = (move == ttMove) ? extension : 0;
        int targetDepth = depth - 1 + moveExtension;

        if (movesSearched == 0) {
            score = -negamax(targetDepth, -beta, -alpha, ply + 1, true, Move(), move);
        } else {

            bool canLMR = (depth >= 3 && movesSearched >= (isPV ? 4 : 2) && isQuiet && !inCheck &&
                           move != ss->killers[0] && move != ss->killers[1]);
            if (canLMR) {
                int R = lmrTable[std::min(depth, 63)][std::min(movesSearched, 63)];
                if (!isPV) R += 1;
                if (!improving) R += 1;
                int totalHist = getQuietHistory(move, ply);
                int histAdj = totalHist / 4096;
                if (histAdj > 2) histAdj = 2;
                if (histAdj < -2) histAdj = -2;
                R -= histAdj;
                R = std::max(0, R);
                int reducedDepth = std::max(1, std::min(targetDepth, targetDepth - R));
                score = -negamax(reducedDepth, -alpha - 1, -alpha, ply + 1, true, Move(), move);
                if (score > alpha && reducedDepth < targetDepth) {
                    score = -negamax(targetDepth, -alpha - 1, -alpha, ply + 1, true, Move(), move);
                }
            } else {
                score = -negamax(targetDepth, -alpha - 1, -alpha, ply + 1, true, Move(), move);
            }

            if (score > alpha && score < beta) {
                score = -negamax(targetDepth, -beta, -alpha, ply + 1, true, Move(), move);
            }
        }

        board.undoMove(move);
        movesSearched++;

        if (stopSearch.load(std::memory_order_relaxed)) {
            return 0;
        }

        if (score >= beta) {
            int bonus = std::min(300 * depth - 250, 2000);
            if (bonus < 0) bonus = 0;

            if (isQuiet) {
                if (ply < MAX_PLY && move != ss->killers[0]) {
                    ss->killers[1] = ss->killers[0];
                    ss->killers[0] = move;
                }
                if (prevMove.from != SQ_NONE && prevMove.piece >= 0 && prevMove.piece < 12 &&
                    prevMove.to >= 0 && prevMove.to < 64) {
                    counterMoveTable[prevMove.piece][prevMove.to] = move;
                }
                updateQuietHistory(move, ply, bonus);
                for (int q = 0; q < quietsCount; ++q) {
                    if (quietsSearched[q] != move) {
                        updateQuietHistory(quietsSearched[q], ply, -bonus);
                    }
                }
            } else if (isCapture) {
                updateCapHistory(move, bonus);
            }

            for (int c = 0; c < capturesCount; ++c) {
                if (capturesSearched[c] != move) {
                    updateCapHistory(capturesSearched[c], -bonus);
                }
            }

            if (excludedMove.from == SQ_NONE) {
                storeTT(board.zobristKey, depth, beta, TT_LOWERBOUND, move, ply, staticEval, isPV);
            }
            return beta;
        }
        if (score > alpha) {
            alpha = score;
            bestMoveFound = move;
        }
    }

    if (movesSearched == 0) {
        if (excludedMove.from != SQ_NONE) {
            return alpha;
        }
        if (inCheck) {
            return -MATE_SCORE + ply;
        } else {
            return 0;
        }
    }

    if (excludedMove.from == SQ_NONE) {
        TTFlag flag = (alpha > originalAlpha) ? TT_EXACT : TT_UPPERBOUND;
        storeTT(board.zobristKey, depth, alpha, flag, bestMoveFound, ply, staticEval, isPV);
    }

    return alpha;
}

Move SearchWorker::searchRoot(bool isMainThread) {
    if (isMainThread) {
        if (!ttClusters) setTTSize(64);
        ttGen.fetch_add(8, std::memory_order_relaxed);
    }

    int maxDepth = (limits.depth > 0) ? std::min(limits.depth, MAX_PLY - 1) : (MAX_PLY - 1);
    if (limits.depth <= 0 && limits.time <= 0 && limits.maxNodes <= 0 && !limits.infinite) {
        maxDepth = 5;
    }

    Movegen::MoveList legalMoves;
    getSortedMoves(legalMoves, 0, Move());
    if (legalMoves.empty()) {
        return Move();
    }

    SearchStack* rootSS = &stack[4];
    rootSS->staticEval = Movegen::inCheck(board, board.getSideToMove())
        ? VALUE_NONE
        : (board.getSideToMove() == WHITE ? 1 : -1) * Evaluate::evaluate(board);

    if (isMainThread && Syzygy::isLoaded() && !limits.infinite) {
        Move tbMove;
        int tbScore = 0;
        if (Syzygy::probeRoot(board, tbMove, tbScore)) {
            std::cout << "info depth 1";
            if (tbScore >= MATE_THRESHOLD) {
                int mateMoves = (MATE_SCORE - tbScore + 1) / 2;
                std::cout << " score mate " << mateMoves;
            } else if (tbScore <= -MATE_THRESHOLD) {
                int mateMoves = -(MATE_SCORE + tbScore + 1) / 2;
                std::cout << " score mate " << mateMoves;
            } else {
                std::cout << " score cp " << tbScore;
            }
            std::cout << " nodes 1 time 0 pv " << tbMove.toUCI() << "\n";
            std::cout.flush();
            bestMove = tbMove;
            bestScore = tbScore;
            return tbMove;
        }
    }

    bestMove = legalMoves[0];
    bestScore = 0;
    Move lastIterBestMove;
    int stableCount = 0;
    int prevScore = 0;
    int startDepth = isMainThread ? 1 : (1 + (threadId % 2));

    for (int currDepth = startDepth; currDepth <= maxDepth; ++currDepth) {
        int delta = 50;
        int alpha = (currDepth >= 4) ? std::max(-MATE_SCORE, prevScore - delta) : -MATE_SCORE;
        int beta  = (currDepth >= 4) ? std::min(MATE_SCORE, prevScore + delta) : MATE_SCORE;

        Move currentIterBestMove = legalMoves[0];
        bool completedMoveFound = false;
        int currentIterScore = 0;

        while (true) {
            int movesSearched = 0;
            int iterBestScore = -MATE_SCORE;
            int searchAlpha = alpha;

            for (const Move& move : legalMoves) {
                rootSS->currentMove = move;
                rootSS->contHistEntry = (move.piece >= 0 && move.piece < 12 && move.to >= 0 && move.to < 64)
                    ? conthist[move.piece][move.to]
                    : nullptr;

                board.applyMove(move);
                prefetchTT(board.zobristKey);
                int score = 0;
                int targetDepth = currDepth - 1;

                if (movesSearched == 0) {
                    score = -negamax(targetDepth, -beta, -searchAlpha, 1, true, Move(), move);
                } else {
                    score = -negamax(targetDepth, -searchAlpha - 1, -searchAlpha, 1, true, Move(), move);
                    if (score > searchAlpha && score < beta) {
                        score = -negamax(targetDepth, -beta, -searchAlpha, 1, true, Move(), move);
                    }
                }

                board.undoMove(move);
                movesSearched++;

                if (stopSearch.load(std::memory_order_relaxed)) {
                    break;
                }

                if (score > iterBestScore) {
                    iterBestScore = score;
                    currentIterBestMove = move;
                }

                if (score > searchAlpha) {
                    searchAlpha = score;
                }

                if (searchAlpha >= beta) {
                    break;
                }
            }

            if (stopSearch.load(std::memory_order_relaxed)) {
                break;
            }

            if (currDepth >= 4) {
                if (iterBestScore <= alpha) {
                    alpha = std::max(-MATE_SCORE, alpha - delta);
                    delta *= 2;
                    if (delta > 800) {
                        alpha = -MATE_SCORE;
                        beta = MATE_SCORE;
                    }
                    continue;
                } else if (iterBestScore >= beta) {
                    beta = std::min(MATE_SCORE, beta + delta);
                    delta *= 2;
                    if (delta > 800) {
                        alpha = -MATE_SCORE;
                        beta = MATE_SCORE;
                    }
                    continue;
                }
            }

            currentIterScore = iterBestScore;
            completedMoveFound = true;
            break;
        }

        if (stopSearch.load(std::memory_order_relaxed)) {
            break;
        }

        if (completedMoveFound) {
            if (currentIterBestMove == lastIterBestMove) {
                stableCount++;
            } else {
                stableCount = 0;
                lastIterBestMove = currentIterBestMove;
            }

            bestMove = currentIterBestMove;
            bestScore = currentIterScore;
            prevScore = currentIterScore;
            storeTT(board.zobristKey, currDepth, prevScore, TT_EXACT, bestMove, 0, rootSS->staticEval, true);

            if (isMainThread) {
                long long elapsed = limits.startTime > 0 ? (nowMs() - limits.startTime) : 0;
                long long totalNodes = ThreadPool::getTotalNodes();
                int maxSel = ThreadPool::getMaxSeldepth();
                long long nps = elapsed > 0 ? (totalNodes * 1000 / elapsed) : (totalNodes * 1000);
                int hashfull = getHashFull();
                std::vector<Move> pv = extractPV(board, currDepth);

                std::cout << "info depth " << currDepth
                          << " seldepth " << maxSel;
                if (prevScore >= MATE_THRESHOLD) {
                    int mateMoves = (MATE_SCORE - prevScore + 1) / 2;
                    std::cout << " score mate " << mateMoves;
                } else if (prevScore <= -MATE_THRESHOLD) {
                    int mateMoves = -(MATE_SCORE + prevScore + 1) / 2;
                    std::cout << " score mate " << mateMoves;
                } else {
                    std::cout << " score cp " << prevScore;
                }
                std::cout << " nodes " << totalNodes
                          << " nps " << nps
                          << " time " << elapsed
                          << " hashfull " << hashfull
                          << " pv";
                if (!pv.empty()) {
                    for (const Move& m : pv) {
                        std::cout << " " << m.toUCI();
                    }
                } else {
                    std::cout << " " << bestMove.toUCI();
                }
                std::cout << "\n";
                std::cout.flush();
            }
        }

        getSortedMoves(legalMoves, 0, Move());

        if (isMainThread && !limits.fixedMoveTime && (limits.optimumTime > 0 || limits.time > 0)) {
            long long elapsed = nowMs() - limits.startTime;
            int64_t opt = (limits.optimumTime > 0) ? limits.optimumTime : limits.time;
            if (currDepth >= 6 && stableCount >= 3 && elapsed >= opt * 0.6) {
                break;
            }
            if (limits.optimumTime > 0 && elapsed >= limits.optimumTime) {
                break;
            } else if (limits.time > 0 && elapsed >= limits.time) {
                break;
            }
        }
    }

    return bestMove;
}

Move getBestMove(Board& board, const SearchLimits& limits) {
    return ThreadPool::startSearch(board, limits);
}

}
}
