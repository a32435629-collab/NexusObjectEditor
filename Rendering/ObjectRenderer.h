#pragma once
#include "Core/ObjectRegistry.h"
#include "RenderContext.h"
#include "ShapeRenderer.h"
#include <vector>
namespace nexus::editor {
class ObjectRenderer {
public:
 void draw(const ObjectRegistry& registry, IRenderContext& context) const;
 void draw(const std::vector<const UIObject*>& objects, IRenderContext& context) const;
private:
 ShapeRenderer shapes_;
};
} // namespace nexus::editor
