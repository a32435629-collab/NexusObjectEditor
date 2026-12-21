#include "ResizeTool.h"
#include <algorithm>
namespace nexus::editor {
void ResizeTool::begin(const Transform& t,GizmoHandle h,Vec2 m) noexcept { initial_=t; handle_=h; startMouse_=m; active_=h>=GizmoHandle::TopLeft&&h<=GizmoHandle::Left; }
bool ResizeTool::update(Transform& t,Vec2 m,bool keep) noexcept {
 if(!active_) return false;
 const Vec2 d=m-startMouse_; float left=initial_.position.x,top=initial_.position.y;
 float right=left+initial_.size.x*initial_.scale.x,bottom=top+initial_.size.y*initial_.scale.y;
 if(handle_==GizmoHandle::TopLeft||handle_==GizmoHandle::Left||handle_==GizmoHandle::BottomLeft) left+=d.x;
 if(handle_==GizmoHandle::TopRight||handle_==GizmoHandle::Right||handle_==GizmoHandle::BottomRight) right+=d.x;
 if(handle_==GizmoHandle::TopLeft||handle_==GizmoHandle::Top||handle_==GizmoHandle::TopRight) top+=d.y;
 if(handle_==GizmoHandle::BottomLeft||handle_==GizmoHandle::Bottom||handle_==GizmoHandle::BottomRight) bottom+=d.y;
 float w=std::max(1.0f,right-left),h=std::max(1.0f,bottom-top);
 if(keep){const float ratio=initial_.size.y*initial_.scale.y>0?initial_.size.x*initial_.scale.x/(initial_.size.y*initial_.scale.y):1.0f;if(w/h>ratio)h=w/ratio;else w=h*ratio;}
 t=initial_; t.position={left,top}; t.size={w,h}; t.scale={1,1}; return true;
}
void ResizeTool::cancel(Transform& t) const noexcept { if(active_) t=initial_; }
} // namespace nexus::editor
