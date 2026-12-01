// SPDX-License-Identifier: MIT
#include "lumen/geometry.h"

namespace lumen {

Rect clip(const Rect& a, const Rect& b) {
    if (a.empty() || b.empty()) {
        return Rect{};
    }
    const int x0 = a.x > b.x ? a.x : b.x;
    const int y0 = a.y > b.y ? a.y : b.y;
    const int x1 = a.right() < b.right() ? a.right() : b.right();
    const int y1 = a.bottom() < b.bottom() ? a.bottom() : b.bottom();
    if (x1 <= x0 || y1 <= y0) {
        return Rect{};
    }
    return Rect{x0, y0, x1 - x0, y1 - y0};
}

Rect unite(const Rect& a, const Rect& b) {
    if (a.empty()) {
        return b.empty() ? Rect{} : b;
    }
    if (b.empty()) {
        return a;
    }
    const int x0 = a.x < b.x ? a.x : b.x;
    const int y0 = a.y < b.y ? a.y : b.y;
    const int x1 = a.right() > b.right() ? a.right() : b.right();
    const int y1 = a.bottom() > b.bottom() ? a.bottom() : b.bottom();
    return Rect{x0, y0, x1 - x0, y1 - y0};
}

}  // namespace lumen
