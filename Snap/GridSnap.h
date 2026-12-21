#pragma once

#include "Core/Geometry.h"

namespace nexus::editor {

struct GridSnapSettings {
    bool enabled{true};
    Vec2 spacing{10.0f, 10.0f};
    Vec2 origin{};
};

class GridSnap {
public:
    [[nodiscard]] static Vec2 snapPoint(Vec2 point,
                                        const GridSnapSettings& settings = {}) noexcept;
    [[nodiscard]] static Vec2 snapDelta(Vec2 point, Vec2 delta,
                                        const GridSnapSettings& settings = {}) noexcept;
    [[nodiscard]] static float snapValue(float value, float spacing,
                                         float origin = 0.0f) noexcept;
};

} // namespace nexus::editor
