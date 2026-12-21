#include "ImGuiDrawListContext.h"
#include <algorithm>
#include <cmath>

namespace nexus::editor {
ImU32 ImGuiDrawListContext::pack(Color c) noexcept {
    c=c.clamped();
    return IM_COL32(static_cast<int>(c.r*255.0f),static_cast<int>(c.g*255.0f),
                    static_cast<int>(c.b*255.0f),static_cast<int>(c.a*255.0f));
}
void ImGuiDrawListContext::fillRect(const Rect& r,Color c){if(drawList_)drawList_->AddRectFilled({r.min.x,r.min.y},{r.max.x,r.max.y},pack(c));}
void ImGuiDrawListContext::strokeRect(const Rect& r,Color c,float w){if(drawList_)drawList_->AddRect({r.min.x,r.min.y},{r.max.x,r.max.y},pack(c),0.0f,0,w);}
void ImGuiDrawListContext::fillRoundedRect(const Rect& r,float radius,Color c){if(drawList_)drawList_->AddRectFilled({r.min.x,r.min.y},{r.max.x,r.max.y},pack(c),std::max(0.0f,radius));}
void ImGuiDrawListContext::strokeRoundedRect(const Rect& r,float radius,Color c,float w){if(drawList_)drawList_->AddRect({r.min.x,r.min.y},{r.max.x,r.max.y},pack(c),std::max(0.0f,radius),0,w);}
void ImGuiDrawListContext::fillEllipse(const Rect& r,Color c){if(drawList_)drawList_->AddEllipseFilled({(r.min.x+r.max.x)*0.5f,(r.min.y+r.max.y)*0.5f},{std::fabs(r.width())*0.5f,std::fabs(r.height())*0.5f},pack(c));}
void ImGuiDrawListContext::strokeEllipse(const Rect& r,Color c,float w){if(drawList_)drawList_->AddEllipse({(r.min.x+r.max.x)*0.5f,(r.min.y+r.max.y)*0.5f},{std::fabs(r.width())*0.5f,std::fabs(r.height())*0.5f},pack(c),0,0,w);}
void ImGuiDrawListContext::line(Vec2 a,Vec2 b,Color c,float w){if(drawList_)drawList_->AddLine({a.x,a.y},{b.x,b.y},pack(c),w);}
void ImGuiDrawListContext::fillTriangle(Vec2 a,Vec2 b,Vec2 c,Color color){if(drawList_)drawList_->AddTriangleFilled({a.x,a.y},{b.x,b.y},{c.x,c.y},pack(color));}
void ImGuiDrawListContext::pushClip(const Rect& r){if(drawList_)drawList_->PushClipRect({r.min.x,r.min.y},{r.max.x,r.max.y},true);}
void ImGuiDrawListContext::popClip(){if(drawList_)drawList_->PopClipRect();}
} // namespace nexus::editor
