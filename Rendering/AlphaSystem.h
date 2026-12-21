#pragma once
#include "Core/Geometry.h"
#include <algorithm>
namespace nexus::editor {
class AlphaSystem {
public:
 [[nodiscard]] static Color apply(Color color, float opacity) noexcept {
  color.a *= std::clamp(opacity, 0.0f, 1.0f);
  return color.clamped();
 }
};
} // namespace nexus::editor
