#include "ObjectSnap.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace nexus::editor {
namespace {

bool containsId(const std::vector<ObjectId>& ids, ObjectId id) {
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

struct Candidate {
    float distance{std::numeric_limits<float>::max()};
    float delta{0.0f};
    float coordinate{0.0f};
    float start{0.0f};
    float end{0.0f};
    ObjectId target{};
    bool valid{false};
};

void consider(Candidate& best, float moving, float target, float start,
              float end, ObjectId id, float threshold) {
    const float delta = target - moving;
    const float distance = std::fabs(delta);
    if (distance <= threshold && distance < best.distance) {
        best = {distance, delta, target, start, end, id, true};
    }
}

} // namespace

ObjectSnapResult ObjectSnap::calculate(const Rect& movingBounds,
                                       const ObjectRegistry& registry,
                                       const std::vector<ObjectId>& movingObjects,
                                       const ObjectSnapSettings& settings) {
    ObjectSnapResult result;
    if (!settings.enabled || settings.threshold < 0.0f) return result;

    Candidate bestX, bestY;
    const float movingX[] = {movingBounds.min.x, movingBounds.center().x, movingBounds.max.x};
    const float movingY[] = {movingBounds.min.y, movingBounds.center().y, movingBounds.max.y};

    for (const UIObject* object : registry.objects()) {
        if (!object || !object->visible || !object->enabled ||
            containsId(movingObjects, object->id)) continue;

        const Rect bounds = object->bounds();
        const float targetX[] = {bounds.min.x, bounds.center().x, bounds.max.x};
        const float targetY[] = {bounds.min.y, bounds.center().y, bounds.max.y};

        const int first = settings.snapEdges ? 0 : 1;
        const int last = settings.snapEdges ? 3 : 2;
        for (int i = first; i < last; ++i) {
            if (i == 1 && !settings.snapCenters) continue;
            for (int j = first; j < last; ++j) {
                if (j == 1 && !settings.snapCenters) continue;
                consider(bestX, movingX[i], targetX[j], bounds.min.y, bounds.max.y,
                         object->id, settings.threshold);
                consider(bestY, movingY[i], targetY[j], bounds.min.x, bounds.max.x,
                         object->id, settings.threshold);
            }
        }
    }

    if (bestX.valid) {
        result.delta.x = bestX.delta;
        result.snappedX = true;
        result.guides.push_back({SnapAxis::X, bestX.coordinate, bestX.start, bestX.end, bestX.target});
    }
    if (bestY.valid) {
        result.delta.y = bestY.delta;
        result.snappedY = true;
        result.guides.push_back({SnapAxis::Y, bestY.coordinate, bestY.start, bestY.end, bestY.target});
    }
    return result;
}

} // namespace nexus::editor
