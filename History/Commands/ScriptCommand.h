#pragma once
#include "History/Command.h"
#include <functional>
#include <string>
#include <utility>
namespace nexus::editor {
class ScriptCommand final : public ICommand {
public:
 ScriptCommand(std::string label,std::function<bool()> apply,std::function<void()> revert)
  :label_(std::move(label)),apply_(std::move(apply)),revert_(std::move(revert)){}
 bool execute() override{return apply_&&apply_();}
 void undo() override{if(revert_)revert_();}
 const char* name() const noexcept override{return label_.c_str();}
private:std::string label_;std::function<bool()> apply_;std::function<void()> revert_;
};
}
