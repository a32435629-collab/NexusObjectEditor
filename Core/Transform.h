#pragma once

#include "Geometry.h"

#include <algorithm>

namespace nexus::editor {

struct Transform {
    Vec2 position{0.0f, 0.0f};
    Vec2 size{100.0f, 100.0f};
    Vec2 scale{1.0f, 1.0f};
    Vec2 pivot{0.5f, 0.5f};
    float rotation{0.0f}; // Radians, clockwise in screen coordinates.

    [[nodiscard]] Vec2 pivotPosition() const noexcept {
        return {position.x + size.x * pivot.x, position.y + size.y * pivot.y};
    }

    [[nodiscard]] Rect bounds() const noexcept {
        return Rect::fromPositionSize(position, {size.x * scale.x, size.y * scale.y});
    }

    void translate(Vec2 delta) noexcept { position += delta; }

    void setSize(Vec2 newSize) noexcept {
        size = {std::max(0.0f, newSize.x), std::max(0.0f, newSize.y)};
    }

    void setScale(Vec2 newScale) noexcept {
        scale = {std::max(0.0f, newScale.x), std::max(0.0f, newScale.y)};
    }
};

} // namespace nexus::editor
