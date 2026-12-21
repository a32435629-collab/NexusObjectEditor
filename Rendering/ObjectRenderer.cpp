#include "ObjectRenderer.h"
#include "RenderOrder.h"
namespace nexus::editor {
void ObjectRenderer::draw(const ObjectRegistry& registry, IRenderContext& context) const {
 draw(registry.objects(), context);
}
void ObjectRenderer::draw(const std::vector<const UIObject*>& objects, IRenderContext& context) const {
 for (const UIObject* object : RenderOrder::sort(objects))
  if (object) shapes_.draw(*object, context);
}
} // namespace nexus::editor
