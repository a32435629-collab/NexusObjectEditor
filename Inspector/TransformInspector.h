#pragma once
#include "InspectorContext.h"
#include <cmath>
namespace nexus::editor {
class TransformInspector {
public:
 explicit TransformInspector(InspectorContext& c) noexcept : context_(c) {}
 [[nodiscard]] InspectedValue<Vec2> position() const { return context_.read<Vec2>([](const UIObject& o){return o.transform.position;}, [](Vec2 a,Vec2 b){return a.nearlyEquals(b);}); }
 [[nodiscard]] InspectedValue<Vec2> size() const { return context_.read<Vec2>([](const UIObject& o){return o.transform.size;}, [](Vec2 a,Vec2 b){return a.nearlyEquals(b);}); }
 [[nodiscard]] InspectedValue<Vec2> scale() const { return context_.read<Vec2>([](const UIObject& o){return o.transform.scale;}, [](Vec2 a,Vec2 b){return a.nearlyEquals(b);}); }
 [[nodiscard]] InspectedValue<Vec2> pivot() const { return context_.read<Vec2>([](const UIObject& o){return o.transform.pivot;}, [](Vec2 a,Vec2 b){return a.nearlyEquals(b);}); }
 [[nodiscard]] InspectedValue<float> rotation() const { return context_.read<float>([](const UIObject& o){return o.transform.rotation;}, [](float a,float b){return std::fabs(a-b)<=1e-5f;}); }
 std::size_t setPosition(Vec2 v){return context_.apply([&](UIObject& o){o.transform.position=v;});}
 std::size_t setSize(Vec2 v){return context_.apply([&](UIObject& o){o.transform.setSize(v);});}
 std::size_t setScale(Vec2 v){return context_.apply([&](UIObject& o){o.transform.setScale(v);});}
 std::size_t setPivot(Vec2 v){v.x=clamp01(v.x);v.y=clamp01(v.y);return context_.apply([&](UIObject& o){o.transform.pivot=v;});}
 std::size_t setRotation(float v){return context_.apply([&](UIObject& o){o.transform.rotation=v;});}
 std::size_t translate(Vec2 d){return context_.apply([&](UIObject& o){o.transform.translate(d);});}
private:
 static float clamp01(float v) noexcept{return v<0?0:(v>1?1:v);}
 InspectorContext& context_;
};
}
