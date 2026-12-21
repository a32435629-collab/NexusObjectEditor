#include "ObjectRegistry.h"

#include <limits>
#include <utility>

namespace nexus::editor {

ObjectId ObjectRegistry::allocateId() noexcept {
    while (nextId_ != 0 && objects_.find(ObjectId{nextId_}) != objects_.end()) {
        if (nextId_ == std::numeric_limits<ObjectId::ValueType>::max()) {
            return {};
        }
        ++nextId_;
    }

    if (nextId_ == 0) {
        return {};
    }

    const ObjectId result{nextId_};
    if (nextId_ == std::numeric_limits<ObjectId::ValueType>::max()) {
        nextId_ = 0;
    } else {
        ++nextId_;
    }
    return result;
}

ObjectId ObjectRegistry::create(std::string name, ObjectType type) {
    UIObject object{std::move(name)};
    object.type = type;
    return insert(std::move(object));
}

ObjectId ObjectRegistry::insert(UIObject object) {
    if (!object.id || objects_.find(object.id) != objects_.end()) {
        object.id = allocateId();
    }

    if (!object.id) {
        return {};
    }

    const ObjectId id = object.id;
    objects_.emplace(id, std::move(object));

    if (id.value() >= nextId_) {
        nextId_ = id.value() == std::numeric_limits<ObjectId::ValueType>::max()
            ? 0
            : id.value() + 1;
    }

    return id;
}

bool ObjectRegistry::erase(ObjectId id) {
    return objects_.erase(id) != 0;
}

void ObjectRegistry::clear() noexcept {
    objects_.clear();
    nextId_ = 1;
}

UIObject* ObjectRegistry::find(ObjectId id) noexcept {
    const auto it = objects_.find(id);
    return it == objects_.end() ? nullptr : &it->second;
}

const UIObject* ObjectRegistry::find(ObjectId id) const noexcept {
    const auto it = objects_.find(id);
    return it == objects_.end() ? nullptr : &it->second;
}

bool ObjectRegistry::contains(ObjectId id) const noexcept {
    return objects_.find(id) != objects_.end();
}

std::vector<ObjectId> ObjectRegistry::ids() const {
    std::vector<ObjectId> result;
    result.reserve(objects_.size());
    for (const auto& entry : objects_) {
        result.push_back(entry.first);
    }
    return result;
}

std::vector<UIObject*> ObjectRegistry::objects() {
    std::vector<UIObject*> result;
    result.reserve(objects_.size());
    for (auto& entry : objects_) {
        result.push_back(&entry.second);
    }
    return result;
}

std::vector<const UIObject*> ObjectRegistry::objects() const {
    std::vector<const UIObject*> result;
    result.reserve(objects_.size());
    for (const auto& entry : objects_) {
        result.push_back(&entry.second);
    }
    return result;
}

} // namespace nexus::editor
