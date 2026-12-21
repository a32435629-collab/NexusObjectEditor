#pragma once

#include "UIObject.h"

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace nexus::editor {

// Owns UIObject instances. Object addresses remain stable until that object is erased.
class ObjectRegistry {
public:
    ObjectRegistry() = default;

    ObjectRegistry(const ObjectRegistry&) = delete;
    ObjectRegistry& operator=(const ObjectRegistry&) = delete;

    [[nodiscard]] ObjectId create(std::string name = "Object",
                                  ObjectType type = ObjectType::Shape);
    [[nodiscard]] ObjectId insert(UIObject object);
    [[nodiscard]] bool erase(ObjectId id);
    void clear() noexcept;

    [[nodiscard]] UIObject* find(ObjectId id) noexcept;
    [[nodiscard]] const UIObject* find(ObjectId id) const noexcept;
    [[nodiscard]] bool contains(ObjectId id) const noexcept;
    [[nodiscard]] std::size_t size() const noexcept { return objects_.size(); }
    [[nodiscard]] bool empty() const noexcept { return objects_.empty(); }

    [[nodiscard]] std::vector<ObjectId> ids() const;
    [[nodiscard]] std::vector<UIObject*> objects();
    [[nodiscard]] std::vector<const UIObject*> objects() const;

private:
    [[nodiscard]] ObjectId allocateId() noexcept;

    std::map<ObjectId, UIObject> objects_;
    ObjectId::ValueType nextId_{1};
};

} // namespace nexus::editor
