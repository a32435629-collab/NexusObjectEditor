#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
namespace nexus::editor {
class MoveCommand final : public ICommand {
public:
 MoveCommand(ObjectRegistry& r,ObjectId id,Vec2 delta):r_(r),id_(id),delta_(delta){}
 bool execute() override { auto* o=r_.find(id_); if(!o)return false; o->transform.translate(delta_); return true; }
 void undo() override { if(auto* o=r_.find(id_))o->transform.translate(delta_*-1.0f); }
 const char* name() const noexcept override{return "Move";}
private:ObjectRegistry& r_;ObjectId id_;Vec2 delta_;
};
}
