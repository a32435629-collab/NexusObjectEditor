#pragma once
#include "InspectorContext.h"
namespace nexus::editor {
class ShapeInspector {
public:
 explicit ShapeInspector(InspectorContext& c)noexcept:context_(c){}
 [[nodiscard]] InspectedValue<ObjectType> objectType()const{return context_.read<ObjectType>([](const UIObject&o){return o.type;});}
 [[nodiscard]] InspectedValue<ShapeType> shape()const{return context_.read<ShapeType>([](const UIObject&o){return o.shape;});}
 std::size_t setObjectType(ObjectType v){return context_.apply([&](UIObject&o){o.type=v;});}
 std::size_t setShape(ShapeType v){return context_.apply([&](UIObject&o){o.shape=v;});}
private: InspectorContext& context_;
};
}
