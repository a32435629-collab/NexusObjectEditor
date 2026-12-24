#pragma once

#include "ObjectId.h"
#include "ObjectTypes.h"
#include "Transform.h"

#include <string>
#include <utility>

namespace nexus::editor {

struct UIObject {
    ObjectId id{};
    std::string name{"Object"};

    ObjectType type{ObjectType::Shape};
    ShapeType shape{ShapeType::Rectangle};
    int materialId{-1};
    Transform transform{};

    Color fillColor{0.25f, 0.55f, 0.95f, 1.0f};
    Color strokeColor{0.08f, 0.08f, 0.08f, 1.0f};
    float strokeWidth{0.0f};
    float opacity{1.0f};
    float cornerRadius{0.0f};
    std::string text{"Text"};
    Color textColor{0.95f, 0.96f, 1.0f, 1.0f};
    float textSize{18.0f};
    bool textCentered{true};
    std::string videoPath;
    bool videoMuted{true};
    bool displayScriptMode{true};
    std::string displayScript;
    std::string displayOutput;

    int zIndex{0};
    bool visible{true};
    bool locked{false};
    bool enabled{true};

    UIObject() = default;
    explicit UIObject(std::string objectName) : name(std::move(objectName)) {}

    [[nodiscard]] Rect bounds() const noexcept { return transform.bounds(); }
    [[nodiscard]] bool isSelectable() const noexcept {
        return visible && enabled && !locked;
    }
};

} // namespace nexus::editor
