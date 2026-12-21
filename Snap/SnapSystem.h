#pragma once

#include "GridSnap.h"
#include "ObjectSnap.h"

namespace nexus::editor {

struct SnapSettings {
    bool enabled{true};
    bool gridEnabled{true};
    bool objectsEnabled{true};
    GridSnapSettings grid{};
    ObjectSnapSettings objects{};
};

struct SnapResult {
    Vec2 delta{};
    bool snappedToGrid{false};
    bool snappedToObjectX{false};
    bool snappedToObjectY{false};
    std::vector<SnapGuide> guides;
};

class SnapSystem {
public:
    void setSettings(const SnapSettings& settings) noexcept { settings_ = settings; }
    [[nodiscard]] const SnapSettings& settings() const noexcept { return settings_; }
    void setEnabled(bool enabled) noexcept { settings_.enabled = enabled; }

    [[nodiscard]] SnapResult snapTranslation(
        const Rect& movingBounds,
        Vec2 proposedDelta,
        const ObjectRegistry& registry,
        const std::vector<ObjectId>& movingObjects = {}) const;

    [[nodiscard]] Vec2 snapPosition(Vec2 position) const noexcept;

private:
    SnapSettings settings_{};
};

} // namespace nexus::editor
