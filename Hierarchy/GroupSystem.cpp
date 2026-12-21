#include "GroupSystem.h"

#include <algorithm>
#include <limits>
#include <unordered_set>
#include <utility>

namespace nexus::editor {

ObjectId GroupSystem::group(const std::vector<ObjectId>& objects, std::string name) {
    std::vector<ObjectId> unique;
    unique.reserve(objects.size());
    std::unordered_set<ObjectId> seen;

    for (const ObjectId id : objects) {
        if (!id || !registry_.contains(id) || !seen.insert(id).second) {
            continue;
        }
        unique.push_back(id);
    }
    if (unique.size() < 2) {
        return {};
    }

    const ObjectId commonParent = parents_.parentOf(unique.front());
    for (const ObjectId id : unique) {
        if (parents_.parentOf(id) != commonParent) {
            return {};
        }
    }

    float left = std::numeric_limits<float>::max();
    float top = std::numeric_limits<float>::max();
    float right = std::numeric_limits<float>::lowest();
    float bottom = std::numeric_limits<float>::lowest();
    for (const ObjectId id : unique) {
        const UIObject* object = registry_.find(id);
        const Rect bounds = object->bounds();
        left = std::min(left, bounds.min.x);
        top = std::min(top, bounds.min.y);
        right = std::max(right, bounds.max.x);
        bottom = std::max(bottom, bounds.max.y);
    }

    UIObject groupObject{std::move(name)};
    groupObject.type = ObjectType::Container;
    groupObject.shape = ShapeType::None;
    groupObject.transform.position = {left, top};
    groupObject.transform.setSize({right - left, bottom - top});
    const ObjectId groupId = registry_.insert(std::move(groupObject));
    if (!groupId) {
        return {};
    }

    if (commonParent && !parents_.setParent(groupId, commonParent)) {
        registry_.erase(groupId);
        return {};
    }

    for (const ObjectId id : unique) {
        if (!parents_.setParent(id, groupId)) {
            parents_.removeObject(groupId);
            registry_.erase(groupId);
            return {};
        }
    }
    return groupId;
}

bool GroupSystem::ungroup(ObjectId group) {
    if (!isGroup(group)) {
        return false;
    }

    const ObjectId parent = parents_.parentOf(group);
    const auto children = parents_.childrenOf(group);
    for (const ObjectId child : children) {
        if (parent && !parents_.setParent(child, parent)) {
            return false;
        }
        if (!parent) {
            parents_.clearParent(child);
        }
    }

    parents_.removeObject(group);
    return registry_.erase(group);
}

bool GroupSystem::isGroup(ObjectId object) const noexcept {
    const UIObject* item = registry_.find(object);
    return item && item->type == ObjectType::Container;
}

} // namespace nexus::editor
