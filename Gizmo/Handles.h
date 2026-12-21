#pragma once
#include "Core/Geometry.h"
#include <cstdint>
namespace nexus::editor {
enum class GizmoHandle : std::uint8_t {
    None, Move, TopLeft, Top, TopRight, Right, BottomRight, Bottom, BottomLeft, Left, Rotate, Pivot
};
struct HandleHit {
    GizmoHandle handle{GizmoHandle::None};
    Vec2 position{};
    [[nodiscard]] explicit operator bool() const noexcept { return handle != GizmoHandle::None; }
};
struct HandleSettings {
    float size{8.0f};
    float rotationOffset{28.0f};
    float hitPadding{4.0f};
};
[[nodiscard]] HandleHit hitTestHandles(const Rect& bounds, Vec2 point, const HandleSettings& settings = {}) noexcept;
[[nodiscard]] Vec2 handlePosition(const Rect& bounds, GizmoHandle handle, const HandleSettings& settings = {}) noexcept;
} // namespace nexus::editor
