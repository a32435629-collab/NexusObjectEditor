#pragma once
#include "InspectorContext.h"
#include <vector>
namespace nexus::editor {
class ParentInspector {
public:
 explicit ParentInspector(InspectorContext& c)noexcept:context_(c){}
 [[nodiscard]] bool available()const noexcept{return context_.parents()!=nullptr;}
 [[nodiscard]] ObjectId parentOf(ObjectId id)const noexcept{const auto*p=context_.parents();return p?p->parentOf(id):ObjectId{};}
 [[nodiscard]] InspectedValue<ObjectId> commonParent()const{const auto*p=context_.parents();if(!p)return {};return context_.read<ObjectId>([&](const UIObject&o){return p->parentOf(o.id);});}
 [[nodiscard]] std::vector<ObjectId> childrenOf(ObjectId id)const{const auto*p=context_.parents();return p?p->childrenOf(id):std::vector<ObjectId>{};}
 [[nodiscard]] bool setParent(ObjectId parent){
  auto*p=context_.parents();if(!p||!context_.hasSelection())return false;
  const auto selected=context_.selection();
  for(ObjectId id:selected)if(id==parent||(parent&&p->isDescendant(parent,id)))return false;
  bool ok=true;for(ObjectId id:selected){const bool changed=parent?p->setParent(id,parent):p->clearParent(id);ok=changed&&ok;}return ok;
 }
private: InspectorContext& context_;
};
}
