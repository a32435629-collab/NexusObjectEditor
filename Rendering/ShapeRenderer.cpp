#include "ShapeRenderer.h"
#include "AlphaSystem.h"
#include <algorithm>
namespace nexus::editor {
void ShapeRenderer::draw(const UIObject& object, IRenderContext& context) const {
 if (!object.visible || object.opacity <= 0.0f) return;
 const Rect bounds = object.bounds();
 if (bounds.isEmpty()) return;
 const Color fill = AlphaSystem::apply(object.fillColor, object.opacity);
 const Color stroke = AlphaSystem::apply(object.strokeColor, object.opacity);
 const float sw = std::max(0.0f, object.strokeWidth);
 switch (object.shape) {
 case ShapeType::Rectangle:
  context.fillRect(bounds, fill);
  if (sw > 0.0f) context.strokeRect(bounds, stroke, sw);
  break;
 case ShapeType::RoundedRectangle: {
  const float radius = std::clamp(object.cornerRadius, 0.0f, std::min(bounds.width(), bounds.height()) * 0.5f);
  context.fillRoundedRect(bounds, radius, fill);
  if (sw > 0.0f) context.strokeRoundedRect(bounds, radius, stroke, sw);
  break;
 }
 case ShapeType::Ellipse:
  context.fillEllipse(bounds, fill);
  if (sw > 0.0f) context.strokeEllipse(bounds, stroke, sw);
  break;
 case ShapeType::Triangle: {
  const Vec2 top{bounds.center().x, bounds.min.y};
  const Vec2 left{bounds.min.x, bounds.max.y};
  const Vec2 right{bounds.max.x, bounds.max.y};
  context.fillTriangle(top, right, left, fill);
  if (sw > 0.0f) { context.line(top, right, stroke, sw); context.line(right, left, stroke, sw); context.line(left, top, stroke, sw); }
  break;
 }
 case ShapeType::Line:
  context.line(bounds.min, bounds.max, stroke, std::max(sw, 1.0f));
  break;
 case ShapeType::Polygon:
 case ShapeType::None:
 default:
  context.fillRect(bounds, fill);
  if (sw > 0.0f) context.strokeRect(bounds, stroke, sw);
  break;
 }
}
} // namespace nexus::editor
