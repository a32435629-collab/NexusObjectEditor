#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
namespace nexus::editor {
class ResizeCommand final : public ICommand {
public:
 ResizeCommand(ObjectRegistry& r,ObjectId id,Vec2 size):r_(r),id_(id),size_(size){}
 bool execute() override {auto* o=r_.find(id_);if(!o)return false;if(!captured_){before_=o->transform;captured_=true;}o->transform.setSize(size_);return true;}
 void undo() override {if(auto* o=r_.find(id_))o->transform=before_;}
 const char* name() const noexcept override{return "Resize";}
private:ObjectRegistry& r_;ObjectId id_;Vec2 size_;Transform before_{};bool captured_{false};
};
}
