#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
namespace nexus::editor {
class ColorCommand final : public ICommand {
public:
 ColorCommand(ObjectRegistry& r,ObjectId id,Color color):r_(r),id_(id),color_(color){}
 bool execute() override {auto* o=r_.find(id_);if(!o)return false;if(!captured_){before_=o->fillColor;captured_=true;}o->fillColor=color_.clamped();return true;}
 void undo() override {if(auto* o=r_.find(id_))o->fillColor=before_;}
 const char* name() const noexcept override{return "Change color";}
private:ObjectRegistry& r_;ObjectId id_;Color color_;Color before_{};bool captured_{false};
};
}
