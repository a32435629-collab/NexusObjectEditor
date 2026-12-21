#pragma once
#include "Core/Transform.h"
namespace nexus::editor {
class RotateTool {
public:
 void begin(const Transform& transform, Vec2 mouse) noexcept;
 [[nodiscard]] bool update(Transform& transform, Vec2 mouse, float snapRadians=0.0f) noexcept;
 void cancel(Transform& transform) const noexcept;
 [[nodiscard]] bool active() const noexcept{return active_;}
private: Transform initial_{}; Vec2 center_{}; float startAngle_{0}; bool active_{false};
};
} // namespace nexus::editor
