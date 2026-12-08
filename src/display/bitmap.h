#pragma once
#include <array>
#include <cstdint>

namespace bitmap {
constexpr auto reverseBits() {
    std::array<uint8_t,256> table{};
    for (int i=1; i<256; ++i) table[i]=(table[i>>1]>>1)|((i&1)<<7);
    return table;
}
constexpr auto reversed=reverseBits();

inline void drawRow(uint8_t *row, int x, const uint8_t *ink, int bytes) {
    int dst=99-x/8;
    int shift=x%8;
    unsigned carry=0;
    for (int i=0; i<bytes; ++i) {
        unsigned bits=(unsigned(reversed[ink[i]])<<shift)|carry;
        row[dst--]&=~bits;
        carry=bits>>8;
    }
    if (carry) row[dst]&=~carry;
}
}
