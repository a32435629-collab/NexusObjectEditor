#pragma once

#include <algorithm>
#include <cmath>

namespace nexus::editor {

struct Vec2 {
    float x{0.0f};
    float y{0.0f};

    constexpr Vec2() noexcept = default;
    constexpr Vec2(float xValue, float yValue) noexcept : x(xValue), y(yValue) {}

    [[nodiscard]] constexpr Vec2 operator+(Vec2 rhs) const noexcept {
        return {x + rhs.x, y + rhs.y};
    }
    [[nodiscard]] constexpr Vec2 operator-(Vec2 rhs) const noexcept {
        return {x - rhs.x, y - rhs.y};
    }
    [[nodiscard]] constexpr Vec2 operator*(float scalar) const noexcept {
        return {x * scalar, y * scalar};
    }
    [[nodiscard]] constexpr Vec2 operator/(float scalar) const noexcept {
        return scalar == 0.0f ? Vec2{} : Vec2{x / scalar, y / scalar};
    }
    constexpr Vec2& operator+=(Vec2 rhs) noexcept {
        x += rhs.x; y += rhs.y; return *this;
    }
    constexpr Vec2& operator-=(Vec2 rhs) noexcept {
        x -= rhs.x; y -= rhs.y; return *this;
    }

    [[nodiscard]] float length() const noexcept { return std::sqrt(x * x + y * y); }
    [[nodiscard]] constexpr float lengthSquared() const noexcept { return x * x + y * y; }
    [[nodiscard]] bool nearlyEquals(Vec2 rhs, float epsilon = 1e-5f) const noexcept {
        return std::fabs(x - rhs.x) <= epsilon && std::fabs(y - rhs.y) <= epsilon;
    }
};

struct Rect {
    Vec2 min{};
    Vec2 max{};

    constexpr Rect() noexcept = default;
    constexpr Rect(Vec2 minimum, Vec2 maximum) noexcept : min(minimum), max(maximum) {}
    constexpr Rect(float x, float y, float width, float height) noexcept
        : min{x, y}, max{x + width, y + height} {}

    [[nodiscard]] constexpr float width() const noexcept { return max.x - min.x; }
    [[nodiscard]] constexpr float height() const noexcept { return max.y - min.y; }
    [[nodiscard]] constexpr Vec2 size() const noexcept { return {width(), height()}; }
    [[nodiscard]] constexpr Vec2 center() const noexcept {
        return {(min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f};
    }
    [[nodiscard]] constexpr bool isEmpty() const noexcept {
        return width() <= 0.0f || height() <= 0.0f;
    }

    [[nodiscard]] constexpr bool contains(Vec2 point) const noexcept {
        return point.x >= min.x && point.x <= max.x &&
               point.y >= min.y && point.y <= max.y;
    }
    [[nodiscard]] constexpr bool intersects(const Rect& other) const noexcept {
        return !(max.x < other.min.x || min.x > other.max.x ||
                 max.y < other.min.y || min.y > other.max.y);
    }

    [[nodiscard]] static constexpr Rect fromPositionSize(Vec2 position, Vec2 size) noexcept {
        return {position, position + size};
    }
    [[nodiscard]] static constexpr Rect normalized(Vec2 a, Vec2 b) noexcept {
        return {{std::min(a.x, b.x), std::min(a.y, b.y)},
                {std::max(a.x, b.x), std::max(a.y, b.y)}};
    }
};

struct Color {
    float r{1.0f};
    float g{1.0f};
    float b{1.0f};
    float a{1.0f};

    [[nodiscard]] constexpr Color clamped() const noexcept {
        return {
            std::clamp(r, 0.0f, 1.0f),
            std::clamp(g, 0.0f, 1.0f),
            std::clamp(b, 0.0f, 1.0f),
            std::clamp(a, 0.0f, 1.0f)
        };
    }
};

} // namespace nexus::editor
