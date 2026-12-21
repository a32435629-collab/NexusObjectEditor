#pragma once
#include "History/Command.h"
#include "Hierarchy/GroupSystem.h"
#include <string>
#include <utility>
#include <vector>
namespace nexus::editor {
class GroupCommand final : public ICommand {
public:
 GroupCommand(GroupSystem& groups,ObjectId& result,std::vector<ObjectId> objects,std::string name="Group")
  :groups_(groups),result_(result),objects_(std::move(objects)),name_(std::move(name)){}
 bool execute() override {result_=groups_.group(objects_,name_);return static_cast<bool>(result_);}
 void undo() override {if(result_)groups_.ungroup(result_);result_={};}
 const char* name() const noexcept override{return "Group objects";}
private:GroupSystem& groups_;ObjectId& result_;std::vector<ObjectId> objects_;std::string name_;
};
}
