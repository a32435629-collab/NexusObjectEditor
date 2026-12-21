#include "Handles.h"
#include <array>
#include <cmath>
namespace nexus::editor {
Vec2 handlePosition(const Rect& r, GizmoHandle h, const HandleSettings& s) noexcept {
    const float cx=r.center().x, cy=r.center().y;
    switch(h) {
    case GizmoHandle::TopLeft: return r.min;
    case GizmoHandle::Top: return {cx,r.min.y};
    case GizmoHandle::TopRight: return {r.max.x,r.min.y};
    case GizmoHandle::Right: return {r.max.x,cy};
    case GizmoHandle::BottomRight: return r.max;
    case GizmoHandle::Bottom: return {cx,r.max.y};
    case GizmoHandle::BottomLeft: return {r.min.x,r.max.y};
    case GizmoHandle::Left: return {r.min.x,cy};
    case GizmoHandle::Rotate: return {cx,r.min.y-s.rotationOffset};
    default: return {cx,cy};
    }
}
HandleHit hitTestHandles(const Rect& r, Vec2 p, const HandleSettings& s) noexcept {
    constexpr std::array<GizmoHandle,9> handles{GizmoHandle::TopLeft,GizmoHandle::Top,GizmoHandle::TopRight,GizmoHandle::Right,GizmoHandle::BottomRight,GizmoHandle::Bottom,GizmoHandle::BottomLeft,GizmoHandle::Left,GizmoHandle::Rotate};
    const float radius=s.size*0.5f+s.hitPadding;
    for (auto h:handles) { const Vec2 c=handlePosition(r,h,s); if ((p-c).lengthSquared()<=radius*radius) return {h,c}; }
    return {};
}
} // namespace nexus::editor
