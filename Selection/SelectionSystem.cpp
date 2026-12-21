#include "SelectionSystem.h"
namespace nexus::editor {
bool SelectionSystem::select(ObjectId id,SelectionOperation op){
 if(!registry_.contains(id))return false;
 switch(op){
 case SelectionOperation::Replace:state_.replace({id});return true;
 case SelectionOperation::Add:return state_.add(id)||state_.contains(id);
 case SelectionOperation::Toggle:state_.toggle(id);return true;
 case SelectionOperation::Remove:return state_.remove(id);
 }
 return false;
}
std::size_t SelectionSystem::select(const std::vector<ObjectId>& ids,SelectionOperation op){
 if(op==SelectionOperation::Replace){std::vector<ObjectId> valid;for(auto id:ids)if(registry_.contains(id))valid.push_back(id);state_.replace(std::move(valid));return state_.size();}
 std::size_t changed=0;for(auto id:ids)if(registry_.contains(id)&&select(id,op))++changed;return changed;
}
std::optional<ObjectId> SelectionSystem::hitTest(Vec2 p,bool locked)const noexcept{return HitTesting::topmost(registry_,p,locked);}
bool SelectionSystem::selectAt(Vec2 p,SelectionOperation op,bool locked){const auto id=hitTest(p,locked);if(!id){if(op==SelectionOperation::Replace)clear();return false;}return select(*id,op);}
void SelectionSystem::prune(){std::vector<ObjectId> valid;for(auto id:state_.ids())if(registry_.contains(id))valid.push_back(id);state_.replace(std::move(valid));}
void SelectionSystem::commitMarquee(bool full){marquee_.commit(registry_,state_,full);marquee_.cancel();}
}
