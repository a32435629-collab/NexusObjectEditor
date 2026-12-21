#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
namespace nexus::editor {
class ShapeCommand final : public ICommand {
public:
 ShapeCommand(ObjectRegistry& r,ObjectId id,ShapeType shape):r_(r),id_(id),shape_(shape){}
 bool execute() override {auto* o=r_.find(id_);if(!o)return false;if(!captured_){before_=o->shape;captured_=true;}o->shape=shape_;return true;}
 void undo() override {if(auto* o=r_.find(id_))o->shape=before_;}
 const char* name() const noexcept override{return "Change shape";}
private:ObjectRegistry& r_;ObjectId id_;ShapeType shape_;ShapeType before_{ShapeType::None};bool captured_{false};
};
}
