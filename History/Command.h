#pragma once
#include <string>
namespace nexus::editor {
class ICommand {
public:
    virtual ~ICommand() = default;
    virtual bool execute() = 0;
    virtual void undo() = 0;
    virtual const char* name() const noexcept = 0;
};
} // namespace nexus::editor
