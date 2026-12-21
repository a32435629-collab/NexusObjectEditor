#include "SelectionRenderer.h"
namespace nexus::editor {
void SelectionRenderer::draw(const UIObject& object, IRenderContext& context, const SelectionStyle& style) const {
 if (!object.visible) return;
 context.strokeRect(object.bounds(), style.outline, style.outlineWidth);
 drawHandles(object, context, style);
}
void SelectionRenderer::drawHandles(const UIObject& object, IRenderContext& context, const SelectionStyle& style) const {
 if (!object.visible || object.locked) return;
 const Rect bounds = object.bounds();
 constexpr GizmoHandle handles[] = {GizmoHandle::TopLeft, GizmoHandle::Top, GizmoHandle::TopRight,
  GizmoHandle::Right, GizmoHandle::BottomRight, GizmoHandle::Bottom, GizmoHandle::BottomLeft, GizmoHandle::Left};
 const float half = style.handleSize * 0.5f;
 for (GizmoHandle handle : handles) {
  const Vec2 p = handlePosition(bounds, handle);
  const Rect r{p.x-half, p.y-half, style.handleSize, style.handleSize};
  context.fillRect(r, style.handleFill);
  context.strokeRect(r, style.handleOutline, 1.0f);
 }
}
} // namespace nexus::editor
