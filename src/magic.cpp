#include "magic.h"
#include "magic_numbers.inc"

namespace Voraxis {
namespace Magic {

MagicEntry bishopMagics[64];
MagicEntry rookMagics[64];

static uint64_t bishopTable[5248];
static uint64_t rookTable[102400];
static bool tablesInitialized = false;

static uint64_t computeRookMask(int sq) {
    uint64_t mask = 0ULL;
    int f = sq % 8, r = sq / 8;
    for (int curR = r + 1; curR < 7; ++curR) mask |= (1ULL << (curR * 8 + f));
    for (int curR = r - 1; curR > 0; --curR) mask |= (1ULL << (curR * 8 + f));
    for (int curF = f + 1; curF < 7; ++curF) mask |= (1ULL << (r * 8 + curF));
    for (int curF = f - 1; curF > 0; --curF) mask |= (1ULL << (r * 8 + curF));
    return mask;
}

static uint64_t computeBishopMask(int sq) {
    uint64_t mask = 0ULL;
    int f = sq % 8, r = sq / 8;
    for (int cf = f + 1, cr = r + 1; cf < 7 && cr < 7; ++cf, ++cr) mask |= (1ULL << (cr * 8 + cf));
    for (int cf = f - 1, cr = r + 1; cf > 0 && cr < 7; --cf, ++cr) mask |= (1ULL << (cr * 8 + cf));
    for (int cf = f + 1, cr = r - 1; cf < 7 && cr > 0; ++cf, --cr) mask |= (1ULL << (cr * 8 + cf));
    for (int cf = f - 1, cr = r - 1; cf > 0 && cr > 0; --cf, --cr) mask |= (1ULL << (cr * 8 + cf));
    return mask;
}

static uint64_t computeRookAttacksSlow(int sq, uint64_t occ) {
    uint64_t attacks = 0ULL;
    int f = sq % 8, r = sq / 8;
    for (int cf = f + 1; cf <= 7; ++cf) { attacks |= (1ULL << (r * 8 + cf)); if (occ & (1ULL << (r * 8 + cf))) break; }
    for (int cf = f - 1; cf >= 0; --cf) { attacks |= (1ULL << (r * 8 + cf)); if (occ & (1ULL << (r * 8 + cf))) break; }
    for (int cr = r + 1; cr <= 7; ++cr) { attacks |= (1ULL << (cr * 8 + f)); if (occ & (1ULL << (cr * 8 + f))) break; }
    for (int cr = r - 1; cr >= 0; --cr) { attacks |= (1ULL << (cr * 8 + f)); if (occ & (1ULL << (cr * 8 + f))) break; }
    return attacks;
}

static uint64_t computeBishopAttacksSlow(int sq, uint64_t occ) {
    uint64_t attacks = 0ULL;
    int f = sq % 8, r = sq / 8;
    for (int cf = f + 1, cr = r + 1; cf <= 7 && cr <= 7; ++cf, ++cr) { attacks |= (1ULL << (cr * 8 + cf)); if (occ & (1ULL << (cr * 8 + cf))) break; }
    for (int cf = f - 1, cr = r + 1; cf >= 0 && cr <= 7; --cf, ++cr) { attacks |= (1ULL << (cr * 8 + cf)); if (occ & (1ULL << (cr * 8 + cf))) break; }
    for (int cf = f + 1, cr = r - 1; cf <= 7 && cr >= 0; ++cf, --cr) { attacks |= (1ULL << (cr * 8 + cf)); if (occ & (1ULL << (cr * 8 + cf))) break; }
    for (int cf = f - 1, cr = r - 1; cf >= 0 && cr >= 0; --cf, --cr) { attacks |= (1ULL << (cr * 8 + cf)); if (occ & (1ULL << (cr * 8 + cf))) break; }
    return attacks;
}

void initMagicTables() {
    if (tablesInitialized) return;

    unsigned int bOffset = 0;
    for (int sq = 0; sq < 64; ++sq) {
        uint64_t mask = computeBishopMask(sq);
        int bits = __builtin_popcountll(mask);
        int shift = 64 - bits;
        uint64_t* base = &bishopTable[bOffset];

        bishopMagics[sq] = {base, mask, BISHOP_MAGICS[sq], shift};

        uint64_t current = 0ULL;
        do {
            unsigned int idx = static_cast<unsigned int>((current * BISHOP_MAGICS[sq]) >> shift);
            base[idx] = computeBishopAttacksSlow(sq, current);
            current = (current - mask) & mask;
        } while (current);

        bOffset += (1u << bits);
    }

    unsigned int rOffset = 0;
    for (int sq = 0; sq < 64; ++sq) {
        uint64_t mask = computeRookMask(sq);
        int bits = __builtin_popcountll(mask);
        int shift = 64 - bits;
        uint64_t* base = &rookTable[rOffset];

        rookMagics[sq] = {base, mask, ROOK_MAGICS[sq], shift};

        uint64_t current = 0ULL;
        do {
            unsigned int idx = static_cast<unsigned int>((current * ROOK_MAGICS[sq]) >> shift);
            base[idx] = computeRookAttacksSlow(sq, current);
            current = (current - mask) & mask;
        } while (current);

        rOffset += (1u << bits);
    }

    tablesInitialized = true;
}

}
}
