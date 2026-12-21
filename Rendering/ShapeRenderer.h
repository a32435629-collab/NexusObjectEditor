#pragma once
#include "Core/UIObject.h"
#include "RenderContext.h"
namespace nexus::editor {
class ShapeRenderer {
public:
 void draw(const UIObject& object, IRenderContext& context) const;
};
} // namespace nexus::editor
