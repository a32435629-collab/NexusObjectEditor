#include "HitTesting.h"
#include <algorithm>
#include <cmath>
namespace nexus::editor {
bool HitTesting::containsPoint(const UIObject& o,Vec2 p)noexcept{
 if(!o.visible||!o.enabled||(!o.isSelectable()&&o.locked))return false;
 const auto& t=o.transform;
 const Vec2 pivot=t.pivotPosition();
 const float c=std::cos(-t.rotation),s=std::sin(-t.rotation);
 const Vec2 d=p-pivot;
 const Vec2 local{d.x*c-d.y*s+pivot.x,d.x*s+d.y*c+pivot.y};
 const float left=t.position.x,top=t.position.y;
 const float right=left+t.size.x*t.scale.x,bottom=top+t.size.y*t.scale.y;
 return local.x>=std::min(left,right)&&local.x<=std::max(left,right)&&local.y>=std::min(top,bottom)&&local.y<=std::max(top,bottom);
}
std::optional<ObjectId> HitTesting::topmost(const ObjectRegistry& r,Vec2 p,bool includeLocked)noexcept{
 const UIObject* best=nullptr;
 for(const UIObject* o:r.objects()){
  if(!o||!o->visible||!o->enabled||(!includeLocked&&o->locked)||!containsPoint(*o,p))continue;
  if(!best||o->zIndex>best->zIndex||(o->zIndex==best->zIndex&&o->id.value()>best->id.value()))best=o;
 }
 return best?std::optional<ObjectId>{best->id}:std::nullopt;
}
std::vector<ObjectId> HitTesting::inRect(const ObjectRegistry& r,const Rect& area,bool full,bool includeLocked){
 const Rect selection=Rect::normalized(area.min,area.max);
 std::vector<const UIObject*> found;
 for(const UIObject* o:r.objects()){
  if(!o||!o->visible||!o->enabled||(!includeLocked&&o->locked))continue;
  const Rect b=o->transform.bounds();
  const bool match=full?(selection.contains(b.min)&&selection.contains(b.max)):selection.intersects(b);
  if(match)found.push_back(o);
 }
 std::stable_sort(found.begin(),found.end(),[](const UIObject*a,const UIObject*b){return a->zIndex<b->zIndex;});
 std::vector<ObjectId> ids;ids.reserve(found.size());for(auto*o:found)ids.push_back(o->id);return ids;
}
}
