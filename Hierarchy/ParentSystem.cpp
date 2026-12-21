#include "ParentSystem.h"

#include <algorithm>

namespace nexus::editor {

bool ParentSystem::setParent(ObjectId child, ObjectId parent) {
    if (!child || !parent || child == parent ||
        !registry_.contains(child) || !registry_.contains(parent) ||
        isDescendant(parent, child)) {
        return false;
    }

    const auto current = parentByChild_.find(child);
    if (current != parentByChild_.end() && current->second == parent) {
        return true;
    }
    if (current != parentByChild_.end()) {
        removeChildLink(current->second, child);
        parentByChild_.erase(current);
    }

    parentByChild_[child] = parent;
    auto& children = childrenByParent_[parent];
    if (std::find(children.begin(), children.end(), child) == children.end()) {
        children.push_back(child);
    }
    return true;
}

bool ParentSystem::clearParent(ObjectId child) noexcept {
    const auto it = parentByChild_.find(child);
    if (it == parentByChild_.end()) {
        return false;
    }
    removeChildLink(it->second, child);
    parentByChild_.erase(it);
    return true;
}

ObjectId ParentSystem::parentOf(ObjectId child) const noexcept {
    const auto it = parentByChild_.find(child);
    return it == parentByChild_.end() ? ObjectId{} : it->second;
}

std::vector<ObjectId> ParentSystem::childrenOf(ObjectId parent) const {
    std::vector<ObjectId> result;
    const auto it = childrenByParent_.find(parent);
    if (it == childrenByParent_.end() || !registry_.contains(parent)) {
        return result;
    }
    result.reserve(it->second.size());
    for (const ObjectId child : it->second) {
        if (registry_.contains(child) && parentOf(child) == parent) {
            result.push_back(child);
        }
    }
    return result;
}

std::vector<ObjectId> ParentSystem::roots() const {
    std::vector<ObjectId> result;
    for (const ObjectId id : registry_.ids()) {
        const ObjectId parent = parentOf(id);
        if (!parent || !registry_.contains(parent)) {
            result.push_back(id);
        }
    }
    return result;
}

bool ParentSystem::hasParent(ObjectId child) const noexcept {
    return parentByChild_.find(child) != parentByChild_.end();
}

bool ParentSystem::isDescendant(ObjectId object, ObjectId ancestor) const noexcept {
    ObjectId current = parentOf(object);
    std::size_t visited = 0;
    while (current && visited++ <= parentByChild_.size()) {
        if (current == ancestor) {
            return true;
        }
        current = parentOf(current);
    }
    return false;
}

void ParentSystem::removeObject(ObjectId object) noexcept {
    clearParent(object);

    const auto children = childrenOf(object);
    for (const ObjectId child : children) {
        parentByChild_.erase(child);
    }
    childrenByParent_.erase(object);
}

void ParentSystem::clear() noexcept {
    parentByChild_.clear();
    childrenByParent_.clear();
}

void ParentSystem::removeChildLink(ObjectId parent, ObjectId child) noexcept {
    const auto it = childrenByParent_.find(parent);
    if (it == childrenByParent_.end()) {
        return;
    }
    auto& children = it->second;
    children.erase(std::remove(children.begin(), children.end(), child), children.end());
    if (children.empty()) {
        childrenByParent_.erase(it);
    }
}

} // namespace nexus::editor
