#include "RotateTool.h"
#include <cmath>
namespace nexus::editor {
void RotateTool::begin(const Transform& t,Vec2 m) noexcept {initial_=t;center_=t.pivotPosition();startAngle_=std::atan2(m.y-center_.y,m.x-center_.x);active_=true;}
bool RotateTool::update(Transform& t,Vec2 m,float snap) noexcept {if(!active_)return false;float a=initial_.rotation+std::atan2(m.y-center_.y,m.x-center_.x)-startAngle_;if(snap>0)a=std::round(a/snap)*snap;t=initial_;t.rotation=a;return true;}
void RotateTool::cancel(Transform& t) const noexcept {if(active_)t=initial_;}
} // namespace nexus::editor
