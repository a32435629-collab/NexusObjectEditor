#include "UndoRedoSystem.h"
#include <algorithm>
namespace nexus::editor {
bool UndoRedoSystem::execute(std::unique_ptr<ICommand> command) {
    if (!command || !command->execute()) return false;
    commands_.erase(commands_.begin() + static_cast<std::ptrdiff_t>(cursor_), commands_.end());
    if (capacity_ == 0) return true;
    commands_.push_back(std::move(command));
    ++cursor_;
    if (commands_.size() > capacity_) {
        commands_.erase(commands_.begin());
        --cursor_;
    }
    return true;
}
bool UndoRedoSystem::undo() {
    if (!canUndo()) return false;
    commands_[--cursor_]->undo();
    return true;
}
bool UndoRedoSystem::redo() {
    if (!canRedo()) return false;
    if (!commands_[cursor_]->execute()) return false;
    ++cursor_;
    return true;
}
void UndoRedoSystem::clear() noexcept { commands_.clear(); cursor_ = 0; }
const char* UndoRedoSystem::undoName() const noexcept { return canUndo() ? commands_[cursor_-1]->name() : ""; }
const char* UndoRedoSystem::redoName() const noexcept { return canRedo() ? commands_[cursor_]->name() : ""; }
void UndoRedoSystem::setCapacity(std::size_t capacity) {
    capacity_ = capacity;
    if (commands_.size() > capacity_) {
        const auto remove = commands_.size() - capacity_;
        commands_.erase(commands_.begin(), commands_.begin() + static_cast<std::ptrdiff_t>(remove));
        cursor_ = cursor_ > remove ? cursor_ - remove : 0;
    }
}
} // namespace nexus::editor
