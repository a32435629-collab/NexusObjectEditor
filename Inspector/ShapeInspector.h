#pragma once
#include "InspectorContext.h"
#include <algorithm>
namespace nexus::editor {
class ShapeInspector {
public:
 explicit ShapeInspector(InspectorContext& c)noexcept:context_(c){}
 [[nodiscard]] InspectedValue<ObjectType> objectType()const{return context_.read<ObjectType>([](const UIObject&o){return o.type;});}
 [[nodiscard]] InspectedValue<ShapeType> shape()const{return context_.read<ShapeType>([](const UIObject&o){return o.shape;});}
 std::size_t setObjectType(ObjectType v){return context_.apply([&](UIObject&o){o.type=v;});}
 std::size_t setShape(ShapeType v){return context_.apply([&](UIObject&o){o.shape=v;});}
 [[nodiscard]] InspectedValue<float> cornerRadius()const{return context_.read<float>([](const UIObject&o){return o.cornerRadius;});}
 std::size_t setCornerRadius(float value){return context_.apply([&](UIObject&o){
  const float maximum=std::max(0.0f,std::min(o.bounds().width(),o.bounds().height())*0.5f);
  o.cornerRadius=std::clamp(value,0.0f,maximum);
 });}
private: InspectorContext& context_;
};
}
