#pragma once
#include "InspectorContext.h"
namespace nexus::editor {
class LayerInspector {
public:
 explicit LayerInspector(InspectorContext& c)noexcept:context_(c){}
 [[nodiscard]] InspectedValue<int> zIndex()const{return context_.read<int>([](const UIObject&o){return o.zIndex;});}
 [[nodiscard]] InspectedValue<bool> visible()const{return context_.read<bool>([](const UIObject&o){return o.visible;});}
 [[nodiscard]] InspectedValue<bool> locked()const{return context_.read<bool>([](const UIObject&o){return o.locked;});}
 [[nodiscard]] InspectedValue<bool> enabled()const{return context_.read<bool>([](const UIObject&o){return o.enabled;});}
 std::size_t setZIndex(int v){return context_.apply([&](UIObject&o){o.zIndex=v;});}
 std::size_t setVisible(bool v){return context_.apply([&](UIObject&o){o.visible=v;});}
 std::size_t setLocked(bool v){return context_.apply([&](UIObject&o){o.locked=v;});}
 std::size_t setEnabled(bool v){return context_.apply([&](UIObject&o){o.enabled=v;});}
private: InspectorContext& context_;
};
}
