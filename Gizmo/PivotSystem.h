#pragma once
#include "Core/Transform.h"
namespace nexus::editor {
class PivotSystem {
public:
 [[nodiscard]] static Vec2 worldPosition(const Transform& transform) noexcept;
 static void setWorldPosition(Transform& transform,Vec2 world) noexcept;
 static void setNormalized(Transform& transform,Vec2 normalized) noexcept;
};
} // namespace nexus::editor
