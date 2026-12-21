#include "PivotSystem.h"
#include <algorithm>
namespace nexus::editor {
Vec2 PivotSystem::worldPosition(const Transform& t) noexcept{return t.pivotPosition();}
void PivotSystem::setWorldPosition(Transform& t,Vec2 p) noexcept {t.pivot={t.size.x!=0?(p.x-t.position.x)/t.size.x:0.5f,t.size.y!=0?(p.y-t.position.y)/t.size.y:0.5f};}
void PivotSystem::setNormalized(Transform& t,Vec2 p) noexcept {t.pivot={std::clamp(p.x,0.0f,1.0f),std::clamp(p.y,0.0f,1.0f)};}
} // namespace nexus::editor
