#pragma once

#include "Rendering/RenderContext.h"
#include <imgui.h>

namespace nexus::editor {

class ImGuiDrawListContext final : public IRenderContext {
public:
    explicit ImGuiDrawListContext(ImDrawList* drawList) noexcept : drawList_(drawList) {}
    void fillRect(const Rect&, Color) override;
    void strokeRect(const Rect&, Color, float) override;
    void fillRoundedRect(const Rect&, float, Color) override;
    void strokeRoundedRect(const Rect&, float, Color, float) override;
    void fillEllipse(const Rect&, Color) override;
    void strokeEllipse(const Rect&, Color, float) override;
    void line(Vec2, Vec2, Color, float) override;
    void fillTriangle(Vec2, Vec2, Vec2, Color) override;
    void pushClip(const Rect&) override;
    void popClip() override;
private:
    static ImU32 pack(Color) noexcept;
    ImDrawList* drawList_{nullptr};
};

} // namespace nexus::editor
