#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "board.h"
#include "magic.h"
#include <utility>
#include <vector>

namespace Voraxis {
namespace Movegen {

struct MoveList {
    Move moves[256];
    int count = 0;

    int size() const { return count; }
    bool empty() const { return count == 0; }
    void clear() { count = 0; }
    void push_back(const Move& m) {
        if (count < 256) moves[count++] = m;
    }
    template <typename... Args>
    void emplace_back(Args&&... args) {
        if (count < 256) moves[count++] = Move(std::forward<Args>(args)...);
    }
    Move& operator[](int i) { return moves[i]; }
    const Move& operator[](int i) const { return moves[i]; }
    Move* begin() { return moves; }
    Move* end() { return moves + count; }
    const Move* begin() const { return moves; }
    const Move* end() const { return moves + count; }
};

extern uint64_t pawnAttacks[2][64];
extern uint64_t knightAttacks[64];
extern uint64_t kingAttacks[64];
extern uint64_t betweenBB[64][64];
extern uint64_t lineBB[64][64];

void initAttackTables();

inline uint64_t getPawnAttacks(int color, int sq) { return pawnAttacks[color][sq]; }
inline uint64_t getKnightAttacks(int sq) { return knightAttacks[sq]; }
inline uint64_t getKingAttacks(int sq) { return kingAttacks[sq]; }
inline uint64_t getBishopAttacks(int sq, uint64_t occ) { return Magic::getBishopAttacks(sq, occ); }
inline uint64_t getRookAttacks(int sq, uint64_t occ) { return Magic::getRookAttacks(sq, occ); }
inline uint64_t getQueenAttacks(int sq, uint64_t occ) { return Magic::getQueenAttacks(sq, occ); }

bool isSquareAttacked(const Board& board, int sq, int attackerColor);
bool inCheck(const Board& board, int color);
bool givesCheck(const Board& board, const Move& move);

enum MoveGenType {
    GEN_ALL = 0,
    GEN_CAPTURES = 1,
    GEN_QUIETS = 2
};

void generatePseudoMoves(const Board& board, MoveList& pseudoMoves, MoveGenType type = GEN_ALL);
void generateLegalMoves(Board& board, MoveList& legalMoves, MoveGenType type = GEN_ALL);
std::vector<Move> generateLegalMoves(Board& board, MoveGenType type = GEN_ALL);

bool isCheckmate(Board& board);
bool isStalemate(Board& board);
bool isDraw(Board& board);

uint64_t perft(Board& board, int depth);
bool runPerftSuite();

}
}

#endif
