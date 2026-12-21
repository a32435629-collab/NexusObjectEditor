#pragma once
#include "AppearanceInspector.h"
#include "LayerInspector.h"
#include "ParentInspector.h"
#include "ShapeInspector.h"
#include "TransformInspector.h"
namespace nexus::editor {
class Inspector {
public:
 explicit Inspector(ObjectRegistry& registry,ParentSystem* parents=nullptr)noexcept;
 void setSelection(std::vector<ObjectId> ids);
 void setSelection(ObjectId id);
 void clearSelection()noexcept;
 [[nodiscard]] const std::vector<ObjectId>& selection()const noexcept;
 [[nodiscard]] std::size_t selectionSize()const noexcept;
 [[nodiscard]] bool hasSelection()const noexcept;
 [[nodiscard]] bool isSingleSelection()const noexcept;
 [[nodiscard]] InspectorContext& context()noexcept{return context_;}
 [[nodiscard]] const InspectorContext& context()const noexcept{return context_;}
 [[nodiscard]] TransformInspector& transform()noexcept{return transform_;}
 [[nodiscard]] AppearanceInspector& appearance()noexcept{return appearance_;}
 [[nodiscard]] ShapeInspector& shape()noexcept{return shape_;}
 [[nodiscard]] LayerInspector& layer()noexcept{return layer_;}
 [[nodiscard]] ParentInspector& parent()noexcept{return parent_;}
 [[nodiscard]] const TransformInspector& transform()const noexcept{return transform_;}
 [[nodiscard]] const AppearanceInspector& appearance()const noexcept{return appearance_;}
 [[nodiscard]] const ShapeInspector& shape()const noexcept{return shape_;}
 [[nodiscard]] const LayerInspector& layer()const noexcept{return layer_;}
 [[nodiscard]] const ParentInspector& parent()const noexcept{return parent_;}
private:
 InspectorContext context_;
 TransformInspector transform_;
 AppearanceInspector appearance_;
 ShapeInspector shape_;
 LayerInspector layer_;
 ParentInspector parent_;
};
}
