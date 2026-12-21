#pragma once
#include "History/Command.h"
#include "Core/ObjectRegistry.h"
namespace nexus::editor {
class DeleteObjectCommand final : public ICommand {
public:
 DeleteObjectCommand(ObjectRegistry& r,ObjectId id):r_(r),id_(id){}
 bool execute() override {auto* o=r_.find(id_);if(!o)return false;snapshot_=*o;captured_=true;return r_.erase(id_);}
 void undo() override {if(captured_&&!r_.contains(id_))r_.insert(snapshot_);}
 const char* name() const noexcept override{return "Delete object";}
private:ObjectRegistry& r_;ObjectId id_;UIObject snapshot_{};bool captured_{false};
};
}
