#pragma once
#include "Core/UIObject.h"
#include <algorithm>
#include <vector>
namespace nexus::editor {
class RenderOrder {
public:
 [[nodiscard]] static std::vector<const UIObject*> sort(const std::vector<const UIObject*>& objects) {
  auto result = objects;
  std::stable_sort(result.begin(), result.end(), [](const UIObject* a, const UIObject* b) {
   if (!a) return false;
   if (!b) return true;
   return a->zIndex < b->zIndex;
  });
  return result;
 }
};
} // namespace nexus::editor
