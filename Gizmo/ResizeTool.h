#pragma once
#include "Core/Transform.h"
#include "Handles.h"
namespace nexus::editor {
class ResizeTool {
public:
    void begin(const Transform& transform, GizmoHandle handle, Vec2 mouse) noexcept;
    [[nodiscard]] bool update(Transform& transform, Vec2 mouse, bool keepAspect = false) noexcept;
    void cancel(Transform& transform) const noexcept;
    [[nodiscard]] bool active() const noexcept { return active_; }
private:
    Transform initial_{};
    GizmoHandle handle_{GizmoHandle::None};
    Vec2 startMouse_{};
    bool active_{false};
};
} // namespace nexus::editor
