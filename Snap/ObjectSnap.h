#pragma once

#include "Core/Geometry.h"
#include "Core/ObjectId.h"
#include "Core/ObjectRegistry.h"

#include <vector>

namespace nexus::editor {

enum class SnapAxis { X, Y };
enum class SnapFeature { Minimum, Center, Maximum };

struct SnapGuide {
    SnapAxis axis{SnapAxis::X};
    float coordinate{0.0f};
    float start{0.0f};
    float end{0.0f};
    ObjectId target{};
};

struct ObjectSnapSettings {
    bool enabled{true};
    float threshold{6.0f};
    bool snapEdges{true};
    bool snapCenters{true};
};

struct ObjectSnapResult {
    Vec2 delta{};
    bool snappedX{false};
    bool snappedY{false};
    std::vector<SnapGuide> guides;
};

class ObjectSnap {
public:
    [[nodiscard]] static ObjectSnapResult calculate(
        const Rect& movingBounds,
        const ObjectRegistry& registry,
        const std::vector<ObjectId>& movingObjects = {},
        const ObjectSnapSettings& settings = {});
};

} // namespace nexus::editor
