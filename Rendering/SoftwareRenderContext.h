#pragma once

#include "RenderContext.h"

#include <cstdint>
#include <vector>

namespace nexus::editor {

// CPU framebuffer backend. Pixels are stored as 0xAARRGGBB.
class SoftwareRenderContext final : public IRenderContext {
public:
    SoftwareRenderContext(int width, int height, Color clear = {0.10f, 0.11f, 0.13f, 1.0f});

    void resize(int width, int height, Color clear = {0.10f, 0.11f, 0.13f});
    void clear(Color color) noexcept;
    [[nodiscard]] int width() const noexcept { return width_; }
    [[nodiscard]] int height() const noexcept { return height_; }
    [[nodiscard]] const std::vector<std::uint32_t>& pixels() const noexcept { return pixels_; }
    [[nodiscard]] std::vector<std::uint32_t>& pixels() noexcept { return pixels_; }
    [[nodiscard]] std::uint32_t pixel(int x, int y) const noexcept;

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
    struct Clip { int left, top, right, bottom; };
    [[nodiscard]] Clip clipped(const Rect&) const noexcept;
    void blendPixel(int x, int y, Color) noexcept;
    void fillPolygon(const Vec2* points, int count, Color);

    int width_{0};
    int height_{0};
    std::vector<std::uint32_t> pixels_;
    std::vector<Clip> clips_;
};

} // namespace nexus::editor
