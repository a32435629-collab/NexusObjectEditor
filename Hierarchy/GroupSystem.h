#pragma once

#include "ParentSystem.h"

#include <string>
#include <vector>

namespace nexus::editor {

class GroupSystem {
public:
    GroupSystem(ObjectRegistry& registry, ParentSystem& parents) noexcept
        : registry_(registry), parents_(parents) {}

    // Groups two or more siblings. Their local transforms remain unchanged.
    [[nodiscard]] ObjectId group(const std::vector<ObjectId>& objects,
                                 std::string name = "Group");
    [[nodiscard]] bool ungroup(ObjectId group);
    [[nodiscard]] bool isGroup(ObjectId object) const noexcept;

private:
    ObjectRegistry& registry_;
    ParentSystem& parents_;
};

} // namespace nexus::editor
