#include "MarqueeSelection.h"
#include <algorithm>
namespace nexus::editor {
void MarqueeSelection::begin(Vec2 p,MarqueeMode m)noexcept{start_=current_=p;mode_=m;active_=true;}
void MarqueeSelection::update(Vec2 p)noexcept{if(active_)current_=p;}
void MarqueeSelection::cancel()noexcept{active_=false;start_=current_={};}
std::vector<ObjectId> MarqueeSelection::query(const ObjectRegistry&r,bool full)const{return active_?HitTesting::inRect(r,bounds(),full):std::vector<ObjectId>{};}
void MarqueeSelection::commit(const ObjectRegistry&r,SelectionState&s,bool full)const{
 if(!active_)return;const auto hits=query(r,full);
 switch(mode_){
 case MarqueeMode::Replace:s.replace(hits);break;
 case MarqueeMode::Add:for(auto id:hits)s.add(id);break;
 case MarqueeMode::Toggle:for(auto id:hits)s.toggle(id);break;
 case MarqueeMode::Subtract:for(auto id:hits)s.remove(id);break;
 }
}
}
