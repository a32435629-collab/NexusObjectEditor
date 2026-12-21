#pragma once
#include "Core/UIObject.h"
#include "Gizmo/Handles.h"
#include "RenderContext.h"
namespace nexus::editor {
struct SelectionStyle {
 Color outline{0.20f, 0.55f, 1.0f, 1.0f};
 Color handleFill{1.0f, 1.0f, 1.0f, 1.0f};
 Color handleOutline{0.12f, 0.42f, 0.90f, 1.0f};
 float outlineWidth{1.5f};
 float handleSize{8.0f};
};
class SelectionRenderer {
public:
 void draw(const UIObject& object, IRenderContext& context, const SelectionStyle& style = {}) const;
 void drawHandles(const UIObject& object, IRenderContext& context, const SelectionStyle& style = {}) const;
};
} // namespace nexus::editor
