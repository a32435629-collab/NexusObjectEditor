#include "Core/ObjectRegistry.h"
#include "Hierarchy/ParentSystem.h"
#include "Selection/SelectionSystem.h"
#include "Snap/SnapSystem.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace nexus::editor;
namespace {
int passed=0, failed=0;
void check(bool ok,const char* name){if(ok){++passed;std::cout<<"[PASS] "<<name<<'\n';}else{++failed;std::cerr<<"[FAIL] "<<name<<'\n';}}
bool near(float a,float b){return std::fabs(a-b)<=0.001f;}
void registryTests(){
 ObjectRegistry r; auto a=r.create("A"); auto b=r.create("B");
 check(a&&b&&a!=b,"registry creates unique IDs");
 check(r.size()==2&&r.contains(a)&&r.find(a)->name=="A","registry stores and finds objects");
 check(r.erase(a)&&!r.contains(a),"registry removes objects");
}
void gridTests(){
 GridSnapSettings s; s.spacing={10,20}; s.origin={5,-5};
 auto p=GridSnap::snapPoint({17,7},s);
 check(near(p.x,15)&&near(p.y,15),"grid snap rounds both axes");
 auto d=GridSnap::snapDelta({5,5},{8,8},s);
 check(near(d.x,10)&&near(d.y,10),"grid snap calculates delta");
 s.enabled=false; p=GridSnap::snapPoint({13,17},s);
 check(near(p.x,13)&&near(p.y,17),"disabled grid leaves point unchanged");
}
void objectSnapTests(){
 ObjectRegistry r; auto id=r.create("Target");
 r.find(id)->transform.position={100,100}; r.find(id)->transform.size={50,50};
 ObjectSnapSettings s; s.threshold=10;
 auto result=ObjectSnap::calculate(Rect{{40,105},{90,145}},r,{},s);
 check(result.snappedX&&near(result.delta.x,10),"object snap aligns nearby edges");
 check(!result.guides.empty()&&result.guides.front().target==id,"object snap emits guide target");
 auto excluded=ObjectSnap::calculate(Rect{{40,105},{90,145}},r,{id},s);
 check(!excluded.snappedX&&!excluded.snappedY,"object snap excludes moving objects");
}
void snapSystemTests(){
 ObjectRegistry r; SnapSystem snap; SnapSettings s;
 s.grid.spacing={10,10}; s.objectsEnabled=false; snap.setSettings(s);
 auto result=snap.snapTranslation(Rect{{1,1},{21,21}},{6,6},r);
 check(near(result.delta.x,9)&&near(result.delta.y,9)&&result.snappedToGrid,"snap system applies grid translation");
 snap.setEnabled(false);
 result=snap.snapTranslation(Rect{{1,1},{21,21}},{6,6},r);
 check(near(result.delta.x,6)&&near(result.delta.y,6),"disabled snap system preserves translation");
}
void selectionTests(){
 ObjectRegistry r; auto a=r.create("A"); auto b=r.create("B");
 r.find(a)->transform.position={0,0}; r.find(a)->transform.size={30,30};
 r.find(b)->transform.position={100,0}; r.find(b)->transform.size={30,30};
 SelectionSystem s(r);
 check(s.select(a)&&s.primary()==a&&s.isSelected(a),"selection stores primary object");
 check(s.select(b,SelectionOperation::Add)&&s.selected().size()==2,"selection supports multi-select");
 s.select(b,SelectionOperation::Toggle);
 check(!s.isSelected(b),"selection toggles object");
 auto hit=s.hitTest({10,10}); check(hit&&*hit==a,"selection hit testing finds object");
 s.marquee().begin({-5,-5}); s.marquee().update({40,40}); s.commitMarquee();
 check(s.isSelected(a),"marquee selects objects in rectangle");
}
void hierarchyTests(){
 ObjectRegistry r; auto parent=r.create("Parent"); auto child=r.create("Child"); ParentSystem h(r);
 check(h.setParent(child,parent),"hierarchy assigns parent");
 check(h.parentOf(child)==parent&&h.isDescendant(child,parent),"hierarchy resolves parent relationship");
 check(h.childrenOf(parent).size()==1,"hierarchy lists children");
 check(h.clearParent(child)&&!h.hasParent(child),"hierarchy detaches child");
}
}
int main(){
 registryTests(); gridTests(); objectSnapTests(); snapSystemTests(); selectionTests(); hierarchyTests();
 std::cout<<"\nTests: "<<passed<<" passed, "<<failed<<" failed\n";
 return failed==0?EXIT_SUCCESS:EXIT_FAILURE;
}
