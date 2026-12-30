#pragma once

#include "gameplay.hpp"

namespace pharaoh {
namespace {
// CRC-32 for identifying this particular build and verifying the changes.
Word crc32(const Byte *p, Word count) {
    constexpr Word nibble[] = {0,          0x1db71064, 0x3b6e20c8, 0x26d930ac,
                               0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c,
                               0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c,
                               0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c};
    Word crc = ~0u;
    while (count--) {
        crc ^= *p++;
        crc = (crc >> 4) ^ nibble[crc & 15];
        crc = (crc >> 4) ^ nibble[crc & 15];
    }
    return ~crc;
}
} // namespace
} // namespace pharaoh
