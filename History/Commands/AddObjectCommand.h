#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
#include <utility>
namespace nexus::editor {
class AddObjectCommand final : public ICommand {
public:
 AddObjectCommand(ObjectRegistry& r,UIObject object):r_(r),object_(std::move(object)){}
 bool execute() override {if(r_.contains(object_.id))return false;const auto id=r_.insert(object_);if(!id)return false;object_.id=id;return true;}
 void undo() override {if(object_.id)r_.erase(object_.id);}
 const char* name() const noexcept override{return "Add object";}
 [[nodiscard]] ObjectId objectId() const noexcept{return object_.id;}
private:ObjectRegistry& r_;UIObject object_;
};
}
