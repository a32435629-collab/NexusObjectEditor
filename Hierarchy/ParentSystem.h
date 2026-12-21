#pragma once

#include "Core/ObjectRegistry.h"

#include <unordered_map>
#include <vector>

namespace nexus::editor {

// Maintains the parent/child graph independently from object storage.
class ParentSystem {
public:
    explicit ParentSystem(ObjectRegistry& registry) noexcept : registry_(registry) {}

    [[nodiscard]] bool setParent(ObjectId child, ObjectId parent);
    [[nodiscard]] bool clearParent(ObjectId child) noexcept;
    [[nodiscard]] ObjectId parentOf(ObjectId child) const noexcept;
    [[nodiscard]] std::vector<ObjectId> childrenOf(ObjectId parent) const;
    [[nodiscard]] std::vector<ObjectId> roots() const;
    [[nodiscard]] bool hasParent(ObjectId child) const noexcept;
    [[nodiscard]] bool isDescendant(ObjectId object, ObjectId ancestor) const noexcept;

    // Detaches the object and all of its children from the hierarchy.
    void removeObject(ObjectId object) noexcept;
    void clear() noexcept;

private:
    void removeChildLink(ObjectId parent, ObjectId child) noexcept;

    ObjectRegistry& registry_;
    std::unordered_map<ObjectId, ObjectId> parentByChild_;
    std::unordered_map<ObjectId, std::vector<ObjectId>> childrenByParent_;
};

} // namespace nexus::editor
