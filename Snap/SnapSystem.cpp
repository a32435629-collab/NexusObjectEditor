#include "SnapSystem.h"

namespace nexus::editor {

Vec2 SnapSystem::snapPosition(Vec2 position) const noexcept {
    if (!settings_.enabled || !settings_.gridEnabled) return position;
    return GridSnap::snapPoint(position, settings_.grid);
}

SnapResult SnapSystem::snapTranslation(const Rect& movingBounds,
                                       Vec2 proposedDelta,
                                       const ObjectRegistry& registry,
                                       const std::vector<ObjectId>& movingObjects) const {
    SnapResult result;
    result.delta = proposedDelta;
    if (!settings_.enabled) return result;

    if (settings_.gridEnabled) {
        const Vec2 gridDelta = GridSnap::snapDelta(movingBounds.min,
                                                   proposedDelta, settings_.grid);
        result.delta = gridDelta;
        result.snappedToGrid = !gridDelta.nearlyEquals(proposedDelta);
    }

    if (settings_.objectsEnabled) {
        const Rect proposedBounds{movingBounds.min + result.delta,
                                  movingBounds.max + result.delta};
        const ObjectSnapResult objectResult =
            ObjectSnap::calculate(proposedBounds, registry, movingObjects, settings_.objects);

        if (objectResult.snappedX) {
            result.delta.x += objectResult.delta.x;
            result.snappedToObjectX = true;
        }
        if (objectResult.snappedY) {
            result.delta.y += objectResult.delta.y;
            result.snappedToObjectY = true;
        }
        result.guides = objectResult.guides;
    }
    return result;
}

} // namespace nexus::editor
