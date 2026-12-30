// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Andrzej Lis
// Freestanding C++17 geometry shared by the Windows HD display mods.
#ifndef HD_GEOMETRY_H
#define HD_GEOMETRY_H

namespace hd {

struct Size { int width, height; };
struct Point { int x, y; };

constexpr bool fits(Size outer, Size inner) noexcept {
    return inner.width > 0 && inner.height > 0 &&
           outer.width >= inner.width && outer.height >= inner.height;
}

// Each game supplies its own inclusive limits and pixel alignment policy.
constexpr bool supported(Size screen, Size low, Size high, bool even) noexcept {
    return fits(screen, low) && fits(high, screen) &&
           (!even || ((screen.width | screen.height) & 1) == 0);
}

// Bias an odd spare pixel toward the right or bottom. Reject an oversized
// canvas before subtraction, leaving the caller's fallback untouched.
constexpr bool center(Size screen, Size canvas, Point& origin) noexcept {
    if (!fits(screen, canvas)) return false;
    origin = {(screen.width - canvas.width) / 2, (screen.height - canvas.height) / 2};
    return true;
}

}  // namespace hd

#endif
