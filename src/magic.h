#ifndef MAGIC_H
#define MAGIC_H

#include <cstdint>

namespace Voraxis {
namespace Magic {

struct MagicEntry {
    uint64_t* attacks;
    uint64_t mask;
    uint64_t magic;
    int shift;
};

extern MagicEntry bishopMagics[64];
extern MagicEntry rookMagics[64];

void initMagicTables();

inline uint64_t getBishopAttacks(int sq, uint64_t occ) {
    const MagicEntry& m = bishopMagics[sq];
    return m.attacks[((occ & m.mask) * m.magic) >> m.shift];
}

inline uint64_t getRookAttacks(int sq, uint64_t occ) {
    const MagicEntry& m = rookMagics[sq];
    return m.attacks[((occ & m.mask) * m.magic) >> m.shift];
}

inline uint64_t getQueenAttacks(int sq, uint64_t occ) {
    return getBishopAttacks(sq, occ) | getRookAttacks(sq, occ);
}

}
}

#endif
