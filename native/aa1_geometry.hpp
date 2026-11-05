// AA1 geometry for the existing GS rasterizer. Original implementation;
// reference fragments are generated separately by the pinned PCSX2 SW rasterizer.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace ps2::gs::aa1 {
struct Point { float x, y; };
struct Clip { int left, top, right, bottom; }; // Inclusive.
struct Fragment { int x, y; unsigned coverage; float t; };

inline int fixed(float x) { return static_cast<int>(std::lround(x * 16.0f)); }
inline std::int64_t floor_div(std::int64_t n, std::int64_t d) {
    const auto q = n / d, r = n % d;
    return q - (r < 0);
}
inline bool inclusive(Point a, Point b, int orientation) {
    const float nx = (a.y - b.y) * orientation, ny = (b.x - a.x) * orientation;
    return nx > 0 || (nx == 0 && ny > 0);
}
inline bool inside(Point a, Point b, int orientation, int x, int y) {
    const auto ax = fixed(a.x), ay = fixed(a.y), bx = fixed(b.x), by = fixed(b.y);
    const std::int64_t edge = (std::int64_t(bx - ax) * (y * 16 - ay) - std::int64_t(by - ay) * (x * 16 - ax)) * orientation;
    return edge > 0 || (edge == 0 && inclusive(a, b, orientation));
}
struct Projection { int near; float fraction, t; };
inline Projection project(Point a, Point b, bool horizontal, int driver) {
    const int da = fixed(horizontal ? a.x : a.y), db = fixed(horizontal ? b.x : b.y);
    const int va = fixed(horizontal ? a.y : a.x), vb = fixed(horizontal ? b.y : b.x);
    const int delta = db - da, direction = delta > 0 ? 1 : -1;
    const std::int64_t denominator = std::int64_t(std::abs(delta)) * 16;
    const std::int64_t numerator = std::int64_t(va) * std::abs(delta) + std::int64_t(vb - va) * (driver * 16 - da) * direction;
    const auto low = floor_div(numerator, denominator);
    const int near = static_cast<int>(low + (2 * (numerator - low * denominator) >= denominator));
    return {near, static_cast<float>(numerator - near * denominator) / static_cast<float>(denominator),
            static_cast<float>(driver * 16 - da) / static_cast<float>(delta)};
}
inline unsigned quantize(double coverage) {
    return static_cast<unsigned>(std::clamp(static_cast<int>(coverage * 65535.0), 0, 65535)) >> 9;
}

template<class Emit>
void triangle_edge(Point a, Point b, Point c, int orientation, Clip clip, Emit emit) {
    if (clip.left > clip.right || clip.top > clip.bottom) return;
    const float dx = b.x - a.x, dy = b.y - a.y;
    if (dx == 0 && dy == 0) return;
    const bool horizontal = std::abs(dx) >= std::abs(dy);
    const int direction = (horizontal ? dx : dy) >= 0 ? 1 : -1;
    const bool top_left = inclusive(a, b, orientation);
    const bool outside_negative = horizontal ? dx * orientation > 0 : dy * orientation < 0;
    const float start = horizontal ? a.x : a.y, end = horizontal ? b.x : b.y;
    int first = static_cast<int>(direction > 0 ? std::ceil(start - 1) : std::floor(start + 1));
    int last = static_cast<int>(direction > 0 ? std::floor(end + 1) : std::ceil(end - 1));
    const int low = horizontal ? clip.left : clip.top, high = horizontal ? clip.right : clip.bottom;
    first = std::clamp(first, low - 1, high + 1);
    last = std::clamp(last, low - 1, high + 1);
    const int minx = std::max(clip.left, static_cast<int>(std::floor(std::min(a.x, b.x))));
    const int maxx = std::min(clip.right, static_cast<int>(std::ceil(std::max(a.x, b.x))));
    const int miny = std::max(clip.top, static_cast<int>(std::ceil(std::min(a.y, b.y) - 1)));
    const int maxy = std::min(clip.bottom, static_cast<int>(std::floor(std::max(a.y, b.y) + 1)));
    for (int driver = first; direction * (driver - last) <= 0; driver += direction) {
        const auto p = project(a, b, horizontal, driver);
        int dependent;
        double coverage;
        if (p.fraction > 0) {
            dependent = p.near + (outside_negative ? 0 : 1);
            coverage = outside_negative ? 1.0 - p.fraction : p.fraction;
        } else if (p.fraction < 0) {
            dependent = p.near - (outside_negative ? 1 : 0);
            coverage = outside_negative ? -p.fraction : 1.0 + p.fraction;
        } else {
            dependent = p.near + (top_left ? (outside_negative ? -1 : 1) : 0);
            coverage = top_left ? 0 : 1;
        }
        const int x = horizontal ? driver : dependent, y = horizontal ? dependent : driver;
        if (x >= minx && x <= maxx && y >= miny && y <= maxy &&
            inside(b, c, orientation, x, y) && inside(c, a, orientation, x, y))
            emit(Fragment{x, y, quantize(coverage), p.t});
    }
}

template<class Emit>
void line(Point a, Point b, Clip clip, Emit emit) {
    if (clip.left > clip.right || clip.top > clip.bottom) return;
    const float dx = b.x - a.x, dy = b.y - a.y;
    if (dx == 0 && dy == 0) return;
    const bool horizontal = std::abs(dx) >= std::abs(dy);
    const int direction = (horizontal ? dx : dy) >= 0 ? 1 : -1;
    const auto exits = [&](Point v) {
        const float x = v.x - std::floor(v.x + 0.5f), y = v.y - std::floor(v.y + 0.5f);
        const float distance = std::abs(x) + std::abs(y);
        const float main = horizontal ? x : y, secondary = horizontal ? y : x;
        return main * direction > 0 && (distance > 0.5f || (distance == 0.5f && secondary >= 0));
    };
    int first = static_cast<int>(std::floor((horizontal ? a.x : a.y) + 0.5f)) + (exits(a) ? direction : 0);
    int last = static_cast<int>(std::floor((horizontal ? b.x : b.y) + 0.5f)) - (exits(b) ? 0 : direction);
    if (direction * (last - first) < 0) return;
    for (int driver = first; direction * (driver - last) <= 0; driver += direction) {
        const auto p = project(a, b, horizontal, driver);
        const int covered = std::clamp(static_cast<int>(65535.0f * std::abs(p.fraction)), 0, 65535);
        for (int adjacent = 0; adjacent < 2; ++adjacent) {
            const int dependent = p.near + adjacent * (p.fraction >= 0 ? 1 : -1);
            const int x = horizontal ? driver : dependent, y = horizontal ? dependent : driver;
            if (x >= clip.left && x <= clip.right && y >= clip.top && y <= clip.bottom)
                emit(Fragment{x, y, static_cast<unsigned>(adjacent ? covered : 65535 - covered) >> 9, p.t});
        }
    }
}
} // namespace ps2::gs::aa1
