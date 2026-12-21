#pragma once
#include "RenderContext.h"
namespace nexus::editor {
class ClipScope {
public:
 ClipScope(IRenderContext& context, const Rect& bounds) : context_(&context) { context_->pushClip(bounds); }
 ~ClipScope() { if (context_) context_->popClip(); }
 ClipScope(const ClipScope&) = delete;
 ClipScope& operator=(const ClipScope&) = delete;
 ClipScope(ClipScope&& other) noexcept : context_(other.context_) { other.context_ = nullptr; }
private:
 IRenderContext* context_;
};
} // namespace nexus::editor
