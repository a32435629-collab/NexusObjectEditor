#include "Gizmo.h"
namespace nexus::editor {
HandleHit Gizmo::hitTest(const UIObject& o,Vec2 m,const HandleSettings& s) const noexcept {if(!o.isSelectable())return {};if(mode_==GizmoMode::Move)return {GizmoHandle::Move,o.bounds().center()};if(mode_==GizmoMode::Rotate)return {GizmoHandle::Rotate,handlePosition(o.bounds(),GizmoHandle::Rotate,s)};return hitTestHandles(o.bounds(),m,s);}
bool Gizmo::begin(UIObject& o,GizmoHandle h,Vec2 m) noexcept {if(!o.isSelectable()||h==GizmoHandle::None)return false;initial_=o.transform;handle_=h;startMouse_=m;active_=true;if(h==GizmoHandle::Rotate||mode_==GizmoMode::Rotate)rotate_.begin(o.transform,m);else if(h!=GizmoHandle::Move&&mode_!=GizmoMode::Move)resize_.begin(o.transform,h,m);return true;}
bool Gizmo::update(UIObject& o,Vec2 m,bool keep,float snap) noexcept {if(!active_||!o.isSelectable())return false;if(handle_==GizmoHandle::Move||mode_==GizmoMode::Move){o.transform=initial_;o.transform.translate(m-startMouse_);return true;}if(handle_==GizmoHandle::Rotate||mode_==GizmoMode::Rotate)return rotate_.update(o.transform,m,snap);return resize_.update(o.transform,m,keep);}
void Gizmo::end() noexcept {active_=false;handle_=GizmoHandle::None;}
void Gizmo::cancel(UIObject& o) noexcept {if(active_)o.transform=initial_;end();}
} // namespace nexus::editor
