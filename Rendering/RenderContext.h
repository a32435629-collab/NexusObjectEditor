#pragma once
#include "Core/Geometry.h"
namespace nexus::editor {
class IRenderContext {
public:
 virtual ~IRenderContext() = default;
 virtual void fillRect(const Rect&, Color) = 0;
 virtual void strokeRect(const Rect&, Color, float) = 0;
 virtual void fillRoundedRect(const Rect&, float, Color) = 0;
 virtual void strokeRoundedRect(const Rect&, float, Color, float) = 0;
 virtual void fillEllipse(const Rect&, Color) = 0;
 virtual void strokeEllipse(const Rect&, Color, float) = 0;
 virtual void line(Vec2, Vec2, Color, float) = 0;
 virtual void fillTriangle(Vec2, Vec2, Vec2, Color) = 0;
 virtual void pushClip(const Rect&) = 0;
 virtual void popClip() = 0;
};
} // namespace nexus::editor
