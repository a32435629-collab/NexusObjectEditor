#include "SoftwareRenderContext.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace nexus::editor {
namespace {
std::uint8_t channel(float v) noexcept {
    return static_cast<std::uint8_t>(std::lround(std::clamp(v, 0.0f, 1.0f) * 255.0f));
}
std::uint32_t pack(Color c) noexcept {
    c = c.clamped();
    return (static_cast<std::uint32_t>(channel(c.a)) << 24) |
           (static_cast<std::uint32_t>(channel(c.r)) << 16) |
           (static_cast<std::uint32_t>(channel(c.g)) << 8) | channel(c.b);
}
}

SoftwareRenderContext::SoftwareRenderContext(int w, int h, Color c) { resize(w, h, c); }

void SoftwareRenderContext::resize(int w, int h, Color c) {
    width_ = std::max(0, w);
    height_ = std::max(0, h);
    pixels_.assign(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_), pack(c));
    clips_.clear();
    clips_.push_back({0, 0, width_, height_});
}

void SoftwareRenderContext::clear(Color c) noexcept {
    std::fill(pixels_.begin(), pixels_.end(), pack(c));
}

std::uint32_t SoftwareRenderContext::pixel(int x, int y) const noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return 0;
    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

SoftwareRenderContext::Clip SoftwareRenderContext::clipped(const Rect& r) const noexcept {
    const Clip base = clips_.empty() ? Clip{0, 0, width_, height_} : clips_.back();
    const int l = std::max(base.left, static_cast<int>(std::floor(r.min.x)));
    const int t = std::max(base.top, static_cast<int>(std::floor(r.min.y)));
    const int rr = std::min(base.right, static_cast<int>(std::ceil(r.max.x)));
    const int bb = std::min(base.bottom, static_cast<int>(std::ceil(r.max.y)));
    return {std::clamp(l, 0, width_), std::clamp(t, 0, height_),
            std::clamp(rr, 0, width_), std::clamp(bb, 0, height_)};
}

void SoftwareRenderContext::blendPixel(int x, int y, Color c) noexcept {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
    const Clip clip = clips_.empty() ? Clip{0, 0, width_, height_} : clips_.back();
    if (x < clip.left || x >= clip.right || y < clip.top || y >= clip.bottom) return;
    c = c.clamped();
    if (c.a <= 0.0f) return;
    auto& dst = pixels_[static_cast<std::size_t>(y) * width_ + x];
    const float da = static_cast<float>((dst >> 24) & 255) / 255.0f;
    const float dr = static_cast<float>((dst >> 16) & 255) / 255.0f;
    const float dg = static_cast<float>((dst >> 8) & 255) / 255.0f;
    const float db = static_cast<float>(dst & 255) / 255.0f;
    const float outA = c.a + da * (1.0f - c.a);
    if (outA <= 0.0f) { dst = 0; return; }
    const float k = da * (1.0f - c.a);
    dst = (static_cast<std::uint32_t>(channel(outA)) << 24) |
          (static_cast<std::uint32_t>(channel((c.r*c.a + dr*k)/outA)) << 16) |
          (static_cast<std::uint32_t>(channel((c.g*c.a + dg*k)/outA)) << 8) |
          channel((c.b*c.a + db*k)/outA);
}

void SoftwareRenderContext::fillRect(const Rect& r, Color c) {
    const Clip a = clipped(r);
    for (int y=a.top; y<a.bottom; ++y) for (int x=a.left; x<a.right; ++x) blendPixel(x,y,c);
}

void SoftwareRenderContext::strokeRect(const Rect& r, Color c, float w) {
    w = std::max(1.0f, w);
    fillRect({r.min, {r.max.x, std::min(r.max.y, r.min.y+w)}}, c);
    fillRect({{r.min.x, std::max(r.min.y, r.max.y-w)}, r.max}, c);
    fillRect({r.min, {std::min(r.max.x, r.min.x+w), r.max.y}}, c);
    fillRect({{std::max(r.min.x, r.max.x-w), r.min.y}, r.max}, c);
}

void SoftwareRenderContext::fillRoundedRect(const Rect& r, float radius, Color c) {
    radius = std::clamp(radius, 0.0f, std::min(r.width(), r.height())*0.5f);
    if (radius <= 0.0f) { fillRect(r,c); return; }
    const Clip a = clipped(r);
    const float rr = radius*radius;
    for (int y=a.top; y<a.bottom; ++y) for (int x=a.left; x<a.right; ++x) {
        const float cx = std::clamp(static_cast<float>(x)+0.5f, r.min.x+radius, r.max.x-radius);
        const float cy = std::clamp(static_cast<float>(y)+0.5f, r.min.y+radius, r.max.y-radius);
        const float dx = static_cast<float>(x)+0.5f-cx, dy = static_cast<float>(y)+0.5f-cy;
        if (dx*dx+dy*dy <= rr) blendPixel(x,y,c);
    }
}

void SoftwareRenderContext::strokeRoundedRect(const Rect& r, float radius, Color c, float w) {
    w = std::max(1.0f,w);
    radius = std::clamp(radius, 0.0f, std::min(r.width(), r.height())*0.5f);
    const Rect inner{{r.min.x+w,r.min.y+w},{r.max.x-w,r.max.y-w}};
    const float innerRadius=std::max(0.0f,radius-w);
    const Clip area=clipped(r);
    const float outerRadius2=radius*radius;
    const float innerRadius2=innerRadius*innerRadius;
    for(int y=area.top;y<area.bottom;++y) for(int x=area.left;x<area.right;++x) {
        const float px=static_cast<float>(x)+0.5f, py=static_cast<float>(y)+0.5f;
        const float ocx=std::clamp(px,r.min.x+radius,r.max.x-radius);
        const float ocy=std::clamp(py,r.min.y+radius,r.max.y-radius);
        const float odx=px-ocx, ody=py-ocy;
        if(odx*odx+ody*ody>outerRadius2) continue;
        bool insideInner=false;
        if(!inner.isEmpty()) {
            const float icx=std::clamp(px,inner.min.x+innerRadius,inner.max.x-innerRadius);
            const float icy=std::clamp(py,inner.min.y+innerRadius,inner.max.y-innerRadius);
            const float idx=px-icx, idy=py-icy;
            insideInner=idx*idx+idy*idy<=innerRadius2 &&
                px>=inner.min.x && px<inner.max.x && py>=inner.min.y && py<inner.max.y;
        }
        if(!insideInner) blendPixel(x,y,c);
    }
}

void SoftwareRenderContext::fillEllipse(const Rect& r, Color c) {
    if (r.isEmpty()) return;
    const Vec2 center=r.center();
    const float rx=r.width()*0.5f, ry=r.height()*0.5f;
    const Clip a=clipped(r);
    for(int y=a.top;y<a.bottom;++y) for(int x=a.left;x<a.right;++x) {
        const float dx=(x+0.5f-center.x)/rx, dy=(y+0.5f-center.y)/ry;
        if(dx*dx+dy*dy<=1.0f) blendPixel(x,y,c);
    }
}

void SoftwareRenderContext::strokeEllipse(const Rect& r, Color c, float w) {
    if (r.isEmpty()) return;
    const Vec2 center=r.center();
    const float rx=r.width()*0.5f, ry=r.height()*0.5f;
    const float innerX=std::max(0.0f,rx-std::max(1.0f,w));
    const float innerY=std::max(0.0f,ry-std::max(1.0f,w));
    const Clip a=clipped(r);
    for(int y=a.top;y<a.bottom;++y) for(int x=a.left;x<a.right;++x) {
        const float dx=(x+0.5f-center.x)/rx, dy=(y+0.5f-center.y)/ry;
        const float outer=dx*dx+dy*dy;
        const float ix=innerX>0? (x+0.5f-center.x)/innerX:2.0f;
        const float iy=innerY>0? (y+0.5f-center.y)/innerY:2.0f;
        if(outer<=1.0f && ix*ix+iy*iy>=1.0f) blendPixel(x,y,c);
    }
}

void SoftwareRenderContext::line(Vec2 a, Vec2 b, Color c, float w) {
    const float radius=std::max(0.5f,w*0.5f);
    const Rect bounds{{std::min(a.x,b.x)-radius,std::min(a.y,b.y)-radius},
                      {std::max(a.x,b.x)+radius+1,std::max(a.y,b.y)+radius+1}};
    const Clip area=clipped(bounds);
    const Vec2 d=b-a;
    const float len2=d.lengthSquared();
    for(int y=area.top;y<area.bottom;++y) for(int x=area.left;x<area.right;++x) {
        const Vec2 p{static_cast<float>(x)+0.5f,static_cast<float>(y)+0.5f};
        const float t=len2>0?std::clamp(((p-a).x*d.x+(p-a).y*d.y)/len2,0.0f,1.0f):0.0f;
        if((p-(a+d*t)).lengthSquared()<=radius*radius) blendPixel(x,y,c);
    }
}

void SoftwareRenderContext::fillPolygon(const Vec2* p, int n, Color c) {
    if(n<3)return;
    float minX=p[0].x,maxX=p[0].x,minY=p[0].y,maxY=p[0].y;
    for(int i=1;i<n;++i){minX=std::min(minX,p[i].x);maxX=std::max(maxX,p[i].x);minY=std::min(minY,p[i].y);maxY=std::max(maxY,p[i].y);}
    const Clip a=clipped({{minX,minY},{maxX+1,maxY+1}});
    for(int y=a.top;y<a.bottom;++y)for(int x=a.left;x<a.right;++x){
        const Vec2 q{static_cast<float>(x)+0.5f,static_cast<float>(y)+0.5f}; bool inside=false;
        for(int i=0,j=n-1;i<n;j=i++){
            const bool cross=((p[i].y>q.y)!=(p[j].y>q.y)) &&
                (q.x<(p[j].x-p[i].x)*(q.y-p[i].y)/(p[j].y-p[i].y)+p[i].x);
            if(cross)inside=!inside;
        }
        if(inside)blendPixel(x,y,c);
    }
}

void SoftwareRenderContext::fillTriangle(Vec2 a, Vec2 b, Vec2 c, Color color) {
    const Vec2 points[]{a,b,c}; fillPolygon(points,3,color);
}

void SoftwareRenderContext::pushClip(const Rect& r) {
    const Clip parent=clips_.empty()?Clip{0,0,width_,height_}:clips_.back();
    const Clip next=clipped(r);
    clips_.push_back({std::max(parent.left,next.left),std::max(parent.top,next.top),
                      std::min(parent.right,next.right),std::min(parent.bottom,next.bottom)});
}
void SoftwareRenderContext::popClip() {
    if(clips_.size()>1)clips_.pop_back();
}

} // namespace nexus::editor
