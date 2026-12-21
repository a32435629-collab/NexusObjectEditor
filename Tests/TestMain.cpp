#include "Core/ObjectRegistry.h"
#include "Canvas/Canvas.h"
#include "Gizmo/Gizmo.h"
#include "Inspector/Inspector.h"
#include "Rendering/SoftwareRenderContext.h"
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

void renderingTests(){
 SoftwareRenderContext context(32,32,{0,0,0,1});
 context.fillRect({4,4,12,10},{1,0,0,1});
 check(context.pixel(6,6)==0xFFFF0000u,"software backend rasterizes filled rectangles");
 check(context.pixel(1,1)==0xFF000000u,"software backend preserves untouched pixels");
 context.pushClip({{8,8},{16,16}});
 context.fillRect({0,0,32,32},{0,1,0,1});
 context.popClip();
 check(context.pixel(9,9)==0xFF00FF00u&&context.pixel(20,20)==0xFF000000u,
       "software backend clips drawing");
 SoftwareRenderContext rounded(40,40,{0,0,0,1});
 rounded.fillRoundedRect({5,5,20,20},8.0f,{1,0,0,1});
 check(rounded.pixel(5,5)==0xFF000000u&&rounded.pixel(15,15)==0xFFFF0000u,
       "software backend rasterizes rounded rectangle corners");
}
void canvasTests(){
 ObjectRegistry registry;
 const auto id=registry.create("Canvas object");
 UIObject* object=registry.find(id);
 object->transform.position={20,20};object->transform.size={30,30};
 Canvas canvas(registry);canvas.setBounds({0,0,100,100});
 SoftwareRenderContext context(100,100,{0,0,0,1});
 canvas.render(context);
 check(context.pixel(25,25)!=context.pixel(5,5),"canvas renders registered objects over its background");
 PointerEvent down;down.position={25,25};down.button=PointerButton::Left;
 PointerEvent move;move.position={35,35};move.button=PointerButton::Left;
 PointerEvent up=move;
 check(canvas.pointerDown(down)&&canvas.selection().isSelected(id),"canvas selects objects from pointer input");
 check(canvas.pointerMove(move)&&canvas.pointerUp(up),"canvas completes pointer drag interaction");
 check(near(registry.find(id)->transform.position.x,30)&&near(registry.find(id)->transform.position.y,30),
       "canvas drag moves selected object");
}
void gizmoTests(){
 UIObject object("Gizmo target");
 object.transform.position={10,10};object.transform.size={20,20};
 Gizmo move;move.setMode(GizmoMode::Move);
 check(move.begin(object,GizmoHandle::Move,{20,20}),"move gizmo begins on selected object");
 check(move.update(object,{30,35})&&near(object.transform.position.x,20)&&near(object.transform.position.y,25),
       "move gizmo translates object from drag delta");
 move.end();
 Gizmo resize;resize.setMode(GizmoMode::Resize);
 check(resize.begin(object,GizmoHandle::TopLeft,{10,10}),"resize gizmo begins from corner handle");
 check(resize.update(object,{5,5})&&near(object.transform.position.x,15)&&near(object.transform.position.y,20),
       "resize gizmo updates object geometry");
 resize.cancel(object);
 check(near(object.transform.position.x,20)&&near(object.transform.position.y,25),
       "resize gizmo cancel restores initial transform");
 Gizmo rotate;rotate.setMode(GizmoMode::Rotate);
 const Vec2 center=object.transform.pivotPosition();
 check(rotate.begin(object,GizmoHandle::Rotate,{center.x+10,center.y}),"rotate gizmo begins");
 check(rotate.update(object,{center.x,center.y+10})&&near(object.transform.rotation,1.5707963f),
       "rotate gizmo updates rotation around pivot");
 rotate.end();
}
void roundedRectangleInspectorTests(){
 ObjectRegistry registry;
 const auto id=registry.create("Rounded");
 UIObject* object=registry.find(id);
 object->shape=ShapeType::RoundedRectangle;
 object->transform.size={100,60};
 Inspector inspector(registry);
 inspector.setSelection(id);
 check(inspector.shape().setCornerRadius(80.0f)==1&&near(object->cornerRadius,30.0f),
       "shape inspector clamps rounded rectangle radius to half the shortest side");
 const auto radius=inspector.shape().cornerRadius();
 check(radius.hasValue&&!radius.mixed&&near(radius.value,30.0f),
       "shape inspector reads rounded rectangle radius");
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
 registryTests(); gridTests(); objectSnapTests(); snapSystemTests(); selectionTests(); renderingTests(); canvasTests(); gizmoTests(); roundedRectangleInspectorTests(); hierarchyTests();
 std::cout<<"\nTests: "<<passed<<" passed, "<<failed<<" failed\n";
 return failed==0?EXIT_SUCCESS:EXIT_FAILURE;
}
