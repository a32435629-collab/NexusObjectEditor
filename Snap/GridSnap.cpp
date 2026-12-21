#include "GridSnap.h"

#include <cmath>

namespace nexus::editor {

float GridSnap::snapValue(float value, float spacing, float origin) noexcept {
    if (!std::isfinite(value) || !std::isfinite(spacing) ||
        !std::isfinite(origin) || spacing <= 0.0f) return value;
    return origin + std::round((value - origin) / spacing) * spacing;
}

Vec2 GridSnap::snapPoint(Vec2 point, const GridSnapSettings& settings) noexcept {
    if (!settings.enabled) return point;
    return {
        settings.spacing.x > 0.0f ? snapValue(point.x, settings.spacing.x, settings.origin.x) : point.x,
        settings.spacing.y > 0.0f ? snapValue(point.y, settings.spacing.y, settings.origin.y) : point.y
    };
}

Vec2 GridSnap::snapDelta(Vec2 point, Vec2 delta, const GridSnapSettings& settings) noexcept {
    return snapPoint(point + delta, settings) - point;
}

} // namespace nexus::editor
