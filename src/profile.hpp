#pragma once

#include "gameplay.hpp"

#ifdef PHARAOH_HD
#ifdef PHARAOH_4K
#include "uhd_bytes.hpp"
#else
#include "hd_bytes.hpp"
#endif

namespace pharaoh::profile {
constexpr Word hdCount = sizeof(hd::edits) / sizeof(hd::edits[0]);
constexpr Word editCount = pharaoh::editCount + hdCount;

struct Combined {
    Edit entries[editCount];
};

// Merge at compile time. The installer visits each page only once and can
// roll back the graphics and gameplay changes as one transaction.
constexpr Combined combine() {
    Combined result{};
    Word game = 0, display = 0;
    for (Word i = 0; i < editCount; ++i) {
        if (display == hdCount || (game < pharaoh::editCount &&
                                   pharaoh::edits[game].address < hd::edits[display].address))
            result.entries[i] = pharaoh::edits[game++];
        else
            result.entries[i] = hd::edits[display++];
    }
    return result;
}

constexpr Combined all = combine();
constexpr auto &edits = all.entries;
constexpr Word editBytes = checkedLength(edits);
static_assert(editBytes == pharaoh::editBytes + sizeof(hd::bytes));

// The two sets of edits are disjoint and leave the section length unchanged.
constexpr Word correctedTextCrc = pharaoh::correctedTextCrc ^ hd::crcDifference;
#ifdef PHARAOH_4K
static_assert(editCount == 55);
constexpr const char *active =
    "Pharaoh4K: 3840 x 2160 mode and eight gameplay fixes available.\n";
constexpr const char *output = "Pharaoh4K.exe";
constexpr const char *resolution = "3840 x 2160 (4K UHD)";
#else
static_assert(editCount == 56);
constexpr const char *active =
    "PharaohHD: 1920 x 1080 mode and eight gameplay fixes available.\n";
constexpr const char *output = "PharaohHD.exe";
constexpr const char *resolution = "1920 x 1080 (Full HD)";
#endif
} // namespace pharaoh::profile

#else
namespace pharaoh::profile {
using pharaoh::correctedTextCrc;
using pharaoh::editBytes;
using pharaoh::editCount;
using pharaoh::edits;
constexpr const char *active = "PharaohMod: eight gameplay fixes active.\n";
} // namespace pharaoh::profile
#endif
