#include "ObjectExplorer.h"

#include <utility>

namespace nexus::editor {

ObjectExplorer::ObjectExplorer(ObjectRegistry& registry) noexcept
    : registry_(registry) {}

std::vector<ObjectId> ObjectExplorer::visibleObjects() const {
    std::vector<ObjectId> result;
    result.reserve(registry_.size());

    for (const ObjectId id : registry_.ids()) {
        const UIObject* object = registry_.find(id);
        if (object != nullptr && object->visible) {
            result.push_back(id);
        }
    }

    return result;
}

UIObject* ObjectExplorer::find(ObjectId id) noexcept {
    return registry_.find(id);
}

const UIObject* ObjectExplorer::find(ObjectId id) const noexcept {
    return registry_.find(id);
}

bool ObjectExplorer::select(ObjectId id) {
    const UIObject* object = registry_.find(id);
    if (object == nullptr || !object->isSelectable()) {
        return false;
    }

    selected_ = id;
    return true;
}

bool ObjectExplorer::rename(ObjectId id, std::string name) {
    UIObject* object = registry_.find(id);
    if (object == nullptr || name.empty()) {
        return false;
    }

    object->name = std::move(name);
    return true;
}

bool ObjectExplorer::setVisible(ObjectId id, bool visible) {
    UIObject* object = registry_.find(id);
    if (object == nullptr) {
        return false;
    }

    object->visible = visible;
    return true;
}

bool ObjectExplorer::setLocked(ObjectId id, bool locked) {
    UIObject* object = registry_.find(id);
    if (object == nullptr) {
        return false;
    }

    object->locked = locked;
    return true;
}

bool ObjectExplorer::remove(ObjectId id) {
    if (!registry_.erase(id)) {
        return false;
    }

    if (selected_ == id) {
        selected_ = {};
    }

    return true;
}

} // namespace nexus::editor
