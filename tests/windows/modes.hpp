#pragma once

#include "geometry/hd_geometry.h"

namespace display_test {
// Win9x (VER_PLATFORM_WIN32_WINDOWS) stores the build in the low word.
constexpr unsigned long buildNumber(unsigned long platform, unsigned long build) {
    return platform == 1 ? build & 0xffffUL : build;
}

struct Counts {
    hd::Size size;
    unsigned indexed = 0;
    unsigned highColor = 0;
};

struct Modes {
    static constexpr unsigned limit = 512;
    Counts entries[6] = {{{640, 480}}, {{800, 600}}, {{1024, 768}},
                          {{1280, 720}}, {{1920, 1080}}, {{3840, 2160}}};

    // Count driver records, including distinct refresh rates for one size.
    constexpr void add(hd::Size screen, unsigned depth) {
        for (auto &entry : entries) {
            if (entry.size.width != screen.width || entry.size.height != screen.height)
                continue;
            if (depth == 8)
                ++entry.indexed;
            if (depth == 16)
                ++entry.highColor;
            return;
        }
    }
};
} // namespace display_test
