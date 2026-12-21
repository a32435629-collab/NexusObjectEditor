#pragma once
#include "InspectorContext.h"
#include <algorithm>
#include <cmath>
namespace nexus::editor {
class AppearanceInspector {
public:
 explicit AppearanceInspector(InspectorContext& c) noexcept:context_(c){}
 [[nodiscard]] InspectedValue<Color> fillColor()const{return context_.read<Color>([](const UIObject&o){return o.fillColor;},equalColor);}
 [[nodiscard]] InspectedValue<Color> strokeColor()const{return context_.read<Color>([](const UIObject&o){return o.strokeColor;},equalColor);}
 [[nodiscard]] InspectedValue<float> strokeWidth()const{return context_.read<float>([](const UIObject&o){return o.strokeWidth;},equalFloat);}
 [[nodiscard]] InspectedValue<float> opacity()const{return context_.read<float>([](const UIObject&o){return o.opacity;},equalFloat);}
 [[nodiscard]] InspectedValue<float> cornerRadius()const{return context_.read<float>([](const UIObject&o){return o.cornerRadius;},equalFloat);}
 std::size_t setFillColor(Color v){v=v.clamped();return context_.apply([&](UIObject&o){o.fillColor=v;});}
 std::size_t setStrokeColor(Color v){v=v.clamped();return context_.apply([&](UIObject&o){o.strokeColor=v;});}
 std::size_t setStrokeWidth(float v){v=std::max(0.0f,v);return context_.apply([&](UIObject&o){o.strokeWidth=v;});}
 std::size_t setOpacity(float v){v=clamp01(v);return context_.apply([&](UIObject&o){o.opacity=v;});}
 std::size_t setCornerRadius(float v){v=std::max(0.0f,v);return context_.apply([&](UIObject&o){o.cornerRadius=v;});}
private:
 static bool equalFloat(float a,float b)noexcept{return std::fabs(a-b)<=1e-5f;}
 static bool equalColor(Color a,Color b)noexcept{return equalFloat(a.r,b.r)&&equalFloat(a.g,b.g)&&equalFloat(a.b,b.b)&&equalFloat(a.a,b.a);}
 static float clamp01(float v)noexcept{return std::max(0.0f,std::min(1.0f,v));}
 InspectorContext& context_;
};
}
