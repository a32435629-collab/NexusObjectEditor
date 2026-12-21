#pragma once
#include "../Core/ObjectRegistry.h"
#include <optional>
#include <vector>
namespace nexus::editor {
class HitTesting {
public:
 [[nodiscard]] static bool containsPoint(const UIObject& object,Vec2 point)noexcept;
 [[nodiscard]] static std::optional<ObjectId> topmost(const ObjectRegistry& registry,Vec2 point,bool includeLocked=false)noexcept;
 [[nodiscard]] static std::vector<ObjectId> inRect(const ObjectRegistry& registry,const Rect& rect,bool fullyContained=false,bool includeLocked=false);
};
}
