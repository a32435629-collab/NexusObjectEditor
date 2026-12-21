#pragma once
#include "Command.h"
#include <cstddef>
#include <memory>
#include <vector>
namespace nexus::editor {
class UndoRedoSystem {
public:
    explicit UndoRedoSystem(std::size_t capacity = 256) noexcept : capacity_(capacity) {}
    bool execute(std::unique_ptr<ICommand> command);
    bool undo();
    bool redo();
    void clear() noexcept;
    [[nodiscard]] bool canUndo() const noexcept { return cursor_ > 0; }
    [[nodiscard]] bool canRedo() const noexcept { return cursor_ < commands_.size(); }
    [[nodiscard]] std::size_t size() const noexcept { return commands_.size(); }
    [[nodiscard]] std::size_t cursor() const noexcept { return cursor_; }
    [[nodiscard]] const char* undoName() const noexcept;
    [[nodiscard]] const char* redoName() const noexcept;
    void setCapacity(std::size_t capacity);
private:
    std::vector<std::unique_ptr<ICommand>> commands_;
    std::size_t cursor_{0};
    std::size_t capacity_{256};
};
} // namespace nexus::editor
