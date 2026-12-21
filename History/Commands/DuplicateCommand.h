#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
namespace nexus::editor {
class DuplicateCommand final : public ICommand {
public:
 DuplicateCommand(ObjectRegistry& r,ObjectId source,Vec2 offset={16.0f,16.0f}):r_(r),source_(source),offset_(offset){}
 bool execute() override {if(created_&&r_.contains(copy_.id))return false;const auto* source=r_.find(source_);if(!source)return false;copy_=*source;copy_.id={};copy_.name=source->name+" Copy";copy_.transform.translate(offset_);const auto id=r_.insert(copy_);if(!id)return false;copy_.id=id;created_=true;return true;}
 void undo() override {if(created_)r_.erase(copy_.id);}
 const char* name() const noexcept override{return "Duplicate object";}
 [[nodiscard]] ObjectId duplicateId() const noexcept{return copy_.id;}
private:ObjectRegistry& r_;ObjectId source_;Vec2 offset_;UIObject copy_{};bool created_{false};
};
}
