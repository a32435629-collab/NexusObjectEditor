#include "Canvas.h"

#include "Rendering/ClipSystem.h"

#include <algorithm>
#include <cmath>

namespace nexus::editor {
namespace {

class CanvasTransformContext final : public IRenderContext {
public:
    CanvasTransformContext(IRenderContext& target, const CanvasInput& input)
        : target_(target), input_(input), scale_(input.zoom()) {}

    void fillRect(const Rect& r, Color c) override { target_.fillRect(map(r),c); }
    void strokeRect(const Rect& r, Color c, float w) override { target_.strokeRect(map(r),c,w*scale_); }
    void fillRoundedRect(const Rect& r,float radius,Color c) override { target_.fillRoundedRect(map(r),radius*scale_,c); }
    void strokeRoundedRect(const Rect& r,float radius,Color c,float w) override { target_.strokeRoundedRect(map(r),radius*scale_,c,w*scale_); }
    void fillEllipse(const Rect& r,Color c) override { target_.fillEllipse(map(r),c); }
    void strokeEllipse(const Rect& r,Color c,float w) override { target_.strokeEllipse(map(r),c,w*scale_); }
    void line(Vec2 a,Vec2 b,Color c,float w) override { target_.line(input_.canvasToScreen(a),input_.canvasToScreen(b),c,w*scale_); }
    void fillTriangle(Vec2 a,Vec2 b,Vec2 c,Color color) override {
        target_.fillTriangle(input_.canvasToScreen(a),input_.canvasToScreen(b),input_.canvasToScreen(c),color);
    }
    void pushClip(const Rect& r) override { target_.pushClip(map(r)); }
    void popClip() override { target_.popClip(); }

private:
    [[nodiscard]] Rect map(const Rect& r) const noexcept {
        return {input_.canvasToScreen(r.min),input_.canvasToScreen(r.max)};
    }
    IRenderContext& target_;
    const CanvasInput& input_;
    float scale_;
};

} // namespace

Canvas::Canvas(ObjectRegistry& registry) noexcept : registry_(registry), selection_(registry) {}

void Canvas::setBounds(Rect b) noexcept { input_.setCanvasBounds(b); }

void Canvas::drawGrid(IRenderContext& context) const {
    if (!style_.showGrid || style_.gridSpacing <= 0.0f) return;
    const Rect viewport = bounds();
    const Vec2 topLeft = input_.screenToCanvas(viewport.min);
    const Vec2 bottomRight = input_.screenToCanvas(viewport.max);
    const float spacing = style_.gridSpacing;
    const float firstX = std::floor(topLeft.x / spacing);
    const float lastX = std::ceil(bottomRight.x / spacing);
    const float firstY = std::floor(topLeft.y / spacing);
    const float lastY = std::ceil(bottomRight.y / spacing);

    const int maxLines = 2000;
    int count = 0;
    for (float i=firstX; i<=lastX && count<maxLines; i+=1.0f,++count) {
        const float x = i*spacing;
        const bool major = style_.majorGridEvery > 0 &&
            (static_cast<int>(std::llround(i)) % style_.majorGridEvery == 0);
        const Vec2 a=input_.canvasToScreen({x,topLeft.y});
        const Vec2 b=input_.canvasToScreen({x,bottomRight.y});
        context.line(a,b,major?style_.majorGrid:style_.grid,1.0f);
    }
    count=0;
    for (float i=firstY; i<=lastY && count<maxLines; i+=1.0f,++count) {
        const float y=i*spacing;
        const bool major = style_.majorGridEvery > 0 &&
            (static_cast<int>(std::llround(i)) % style_.majorGridEvery == 0);
        const Vec2 a=input_.canvasToScreen({topLeft.x,y});
        const Vec2 b=input_.canvasToScreen({bottomRight.x,y});
        context.line(a,b,major?style_.majorGrid:style_.grid,1.0f);
    }
}

void Canvas::render(IRenderContext& context) {
    const Rect viewport=bounds();
    if(viewport.isEmpty())return;
    context.fillRect(viewport,style_.background);
    {
        ClipScope clip(context,viewport);
        drawGrid(context);
        CanvasTransformContext transformed(context,input_);
        objects_.draw(registry_,transformed);
        selection_.prune();
        SelectionStyle selectedStyle;
        selectedStyle.handleSize=8.0f/input_.zoom();
        selectedStyle.outlineWidth=1.5f/input_.zoom();
        for(ObjectId id:selection_.selected()) {
            if(const UIObject* object=registry_.find(id))
                selectionRenderer_.draw(*object,transformed,selectedStyle);
        }
        for(const SnapGuide& guide:activeGuides_) {
            if(guide.axis==SnapAxis::X)
                transformed.line({guide.coordinate,guide.start},{guide.coordinate,guide.end},style_.snapGuide,1.0f/input_.zoom());
            else
                transformed.line({guide.start,guide.coordinate},{guide.end,guide.coordinate},style_.snapGuide,1.0f/input_.zoom());
        }
        const auto& marquee=selection_.marquee();
        if(marquee.active()) {
            const Rect r=marquee.bounds();
            transformed.fillRect(r,style_.marqueeFill);
            transformed.strokeRect(r,style_.marqueeOutline,1.0f/input_.zoom());
        }
    }
}

bool Canvas::pointerDown(const PointerEvent& event) {
    if(event.button==PointerButton::Middle && input_.contains(event.position)) {
        panning_=true;lastPointer_=event.position;return true;
    }
    if(event.button!=PointerButton::Left || !input_.contains(event.position))return false;
    const Vec2 p=input_.screenToCanvas(event.position);
    SelectionOperation op=SelectionOperation::Replace;
    if(hasModifier(event.modifiers,InputModifiers::Control))op=SelectionOperation::Toggle;
    else if(hasModifier(event.modifiers,InputModifiers::Shift))op=SelectionOperation::Add;
    const auto hit=selection_.hitTest(p);
    if(hit) {
        if(op!=SelectionOperation::Replace || !selection_.isSelected(*hit))
            selection_.select(*hit,op);
        if(selection_.isSelected(*hit)) {
            dragItems_.clear();
            for(ObjectId id:selection_.selected())
                if(UIObject* object=registry_.find(id))dragItems_.push_back({id,object->transform});
            if(!dragItems_.empty()) {
                dragStart_=p;
                if(const UIObject* primary=registry_.find(selection_.primary()))dragBounds_=primary->bounds();
                dragging_=true;
            }
        }
    } else {
        if(op==SelectionOperation::Replace)selection_.clear();
        MarqueeMode mode=MarqueeMode::Replace;
        if(op==SelectionOperation::Add)mode=MarqueeMode::Add;
        else if(op==SelectionOperation::Toggle)mode=MarqueeMode::Toggle;
        selection_.marquee().begin(p,mode);
    }
    lastPointer_=event.position;
    return true;
}

void Canvas::updateDrag(Vec2 p) {
    if(!dragging_||dragItems_.empty())return;
    Vec2 delta=p-dragStart_;
    std::vector<ObjectId> ids;
    ids.reserve(dragItems_.size());
    for(const auto& item:dragItems_)ids.push_back(item.id);
    const SnapResult snap=snapping_.snapTranslation(dragBounds_,delta,registry_,ids);
    activeGuides_=snap.guides;
    for(const auto& item:dragItems_) {
        if(UIObject* object=registry_.find(item.id)) {
            object->transform=item.initial;
            object->transform.translate(snap.delta);
        }
    }
}

bool Canvas::pointerMove(const PointerEvent& event) {
    if(panning_) {
        input_.panBy(event.position-lastPointer_);
        lastPointer_=event.position;
        return true;
    }
    if(dragging_) { updateDrag(input_.screenToCanvas(event.position));return true; }
    if(selection_.marquee().active()) {
        selection_.marquee().update(input_.screenToCanvas(event.position));
        return true;
    }
    return false;
}

bool Canvas::pointerUp(const PointerEvent& event) {
    if(event.button==PointerButton::Middle&&panning_){panning_=false;return true;}
    if(event.button!=PointerButton::Left)return false;
    if(dragging_){updateDrag(input_.screenToCanvas(event.position));dragging_=false;dragItems_.clear();activeGuides_.clear();return true;}
    if(selection_.marquee().active()){selection_.commitMarquee();return true;}
    return false;
}

void Canvas::pointerWheel(Vec2 p,float wheel) {
    if(!input_.contains(p)||!std::isfinite(wheel)||wheel==0.0f)return;
    input_.zoomAt(p,std::pow(1.12f,wheel));
}

void Canvas::cancelInteraction() noexcept {
    if(dragging_)for(const auto& item:dragItems_)
        if(UIObject* object=registry_.find(item.id))object->transform=item.initial;
    dragging_=false;panning_=false;dragItems_.clear();activeGuides_.clear();selection_.marquee().cancel();
}

} // namespace nexus::editor
