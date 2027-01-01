// Check the actual menu coordinates compiled into each display DLL and copy.
#include "profile.hpp"
#include "windows/modes.hpp"

#include <cstdio>

namespace {
int coordinate(pharaoh::Word address) {
    for (const auto &edit : pharaoh::profile::edits)
        if (edit.address == address && edit.length == 2)
            return edit.code[0] | (edit.code[1] << 8);
    return -1;
}

bool checkMenu() {
#ifdef PHARAOH_4K
    constexpr hd::Size display{3840, 2160};
    constexpr hd::Point expected{1600, 840};
#else
    constexpr hd::Size display{1920, 1080};
    constexpr hd::Point expected{640, 300};
#endif
    hd::Point origin{};
    if (!hd::center(display, {640, 480}, origin) || origin.x != expected.x ||
        origin.y != expected.y)
        return false;

    struct Panel {
        const char *name;
        pharaoh::Word x, y;
        int offsetY;
    };
    constexpr Panel panels[] = {
        {"monument list", 0x40cad2, 0x40cad7, 140},
        {"era list", 0x40cbec, 0x40cbf1, 140},
        {"name hit area", 0x4d81af, 0x4d81b4, 30},
        {"name panel", 0x520d0c, 0x520d11, 30},
    };
    for (const auto &panel : panels) {
        const int x = coordinate(panel.x), y = coordinate(panel.y);
        if (x != origin.x + 110 || y != origin.y + panel.offsetY) {
            std::fprintf(stderr, "%s at (%d,%d), expected (%d,%d)\n", panel.name,
                         x, y, origin.x + 110, origin.y + panel.offsetY);
            return false;
        }
    }
    std::printf("%dx%d menu at (%d,%d). All four panels agree.\n",
                display.width, display.height, origin.x, origin.y);
    return true;
}

bool checkModes() {
    static_assert(display_test::buildNumber(1, 0x040a08aeUL) == 2222);
    static_assert(display_test::buildNumber(2, 0x10001UL) == 65537);
    display_test::Modes modes{};
    modes.add({3840, 2160}, 16);
    modes.add({3840, 2160}, 16);
    modes.add({3840, 2160}, 32);
    modes.add({800, 600}, 8);
    modes.add({800, 600}, 16);
    modes.add({800, 599}, 8);
    modes.add({640, 480}, 8);
    modes.add({1280, 720}, 8);
    modes.add({1920, 1080}, 16);
    modes.add({1024, 768}, 24);
    constexpr unsigned indexed[] = {1, 1, 0, 1, 0, 0};
    constexpr unsigned highColor[] = {0, 1, 0, 0, 1, 2};
    static_assert(sizeof(modes.entries) / sizeof(modes.entries[0]) == 6);
    unsigned i = 0;
    for (const auto &entry : modes.entries) {
        if (entry.indexed != indexed[i] || entry.highColor != highColor[i])
            return false;
        ++i;
    }
    return true;
}
} // namespace

int main() {
    if (!checkModes()) {
        std::fputs("The Windows probe miscounted a mode.\n", stderr);
        return 1;
    }
    return checkMenu() ? 0 : 1;
}
