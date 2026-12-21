#pragma once

#include "Core/ObjectRegistry.h"
#include "Input/CanvasInput.h"
#include "Selection/SelectionSystem.h"
#include "Snap/SnapSystem.h"
#include "Rendering/ObjectRenderer.h"
#include "Rendering/SelectionRenderer.h"

#include <unordered_map>

namespace nexus::editor {

struct CanvasStyle {
    Color background{0.105f, 0.115f, 0.135f, 1.0f};
    Color grid{0.19f, 0.205f, 0.23f, 0.65f};
    Color majorGrid{0.25f, 0.27f, 0.30f, 0.8f};
    Color marqueeFill{0.20f, 0.48f, 0.95f, 0.16f};
    Color marqueeOutline{0.30f, 0.60f, 1.0f, 0.95f};
    Color snapGuide{1.0f, 0.30f, 0.32f, 0.95f};
    float gridSpacing{20.0f};
    int majorGridEvery{5};
    bool showGrid{true};
};

class Canvas {
public:
    explicit Canvas(ObjectRegistry& registry) noexcept;

    void setBounds(Rect bounds) noexcept;
    [[nodiscard]] Rect bounds() const noexcept { return input_.canvasBounds(); }
    [[nodiscard]] CanvasInput& input() noexcept { return input_; }
    [[nodiscard]] const CanvasInput& input() const noexcept { return input_; }
    [[nodiscard]] SelectionSystem& selection() noexcept { return selection_; }
    [[nodiscard]] const SelectionSystem& selection() const noexcept { return selection_; }
    [[nodiscard]] SnapSystem& snapping() noexcept { return snapping_; }
    [[nodiscard]] const SnapSystem& snapping() const noexcept { return snapping_; }

    void setStyle(const CanvasStyle& style) noexcept { style_ = style; }
    [[nodiscard]] const CanvasStyle& style() const noexcept { return style_; }
    void render(IRenderContext& context);

    bool pointerDown(const PointerEvent& event);
    bool pointerMove(const PointerEvent& event);
    bool pointerUp(const PointerEvent& event);
    void pointerWheel(Vec2 screenPosition, float wheel);
    void cancelInteraction() noexcept;

private:
    struct DragItem { ObjectId id{}; Transform initial{}; };
    void drawGrid(IRenderContext& context) const;
    void updateDrag(Vec2 canvasPosition);

    ObjectRegistry& registry_;
    CanvasInput input_;
    SelectionSystem selection_;
    SnapSystem snapping_;
    ObjectRenderer objects_;
    SelectionRenderer selectionRenderer_;
    CanvasStyle style_{};
    std::vector<DragItem> dragItems_;
    Vec2 dragStart_{};
    Rect dragBounds_{};
    std::vector<SnapGuide> activeGuides_;
    bool dragging_{false};
    bool panning_{false};
    Vec2 lastPointer_{};
};

} // namespace nexus::editor
