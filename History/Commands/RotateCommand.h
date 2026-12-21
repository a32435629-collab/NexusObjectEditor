#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
namespace nexus::editor {
class RotateCommand final : public ICommand {
public:
 RotateCommand(ObjectRegistry& r,ObjectId id,float angle):r_(r),id_(id),angle_(angle){}
 bool execute() override {auto* o=r_.find(id_);if(!o)return false;if(!captured_){before_=o->transform.rotation;captured_=true;}o->transform.rotation=angle_;return true;}
 void undo() override {if(auto* o=r_.find(id_))o->transform.rotation=before_;}
 const char* name() const noexcept override{return "Rotate";}
private:ObjectRegistry& r_;ObjectId id_;float angle_;float before_{0};bool captured_{false};
};
}
