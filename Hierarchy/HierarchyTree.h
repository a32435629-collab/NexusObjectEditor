#pragma once

#include "ParentSystem.h"

#include <cstddef>
#include <vector>

namespace nexus::editor {

struct HierarchyEntry {
    ObjectId id{};
    ObjectId parent{};
    std::size_t depth{0};
    std::size_t childCount{0};
    bool isGroup{false};
};

class HierarchyTree {
public:
    // Rebuilds a stable preorder snapshot. Invalid/stale graph references are skipped.
    void rebuild(const ObjectRegistry& registry, const ParentSystem& parents);

    [[nodiscard]] const std::vector<HierarchyEntry>& entries() const noexcept {
        return entries_;
    }
    [[nodiscard]] const HierarchyEntry* find(ObjectId id) const noexcept;
    [[nodiscard]] std::size_t size() const noexcept { return entries_.size(); }
    [[nodiscard]] bool empty() const noexcept { return entries_.empty(); }
    void clear() noexcept { entries_.clear(); }

private:
    void appendBranch(ObjectId id, std::size_t depth,
                      const ObjectRegistry& registry,
                      const ParentSystem& parents,
                      std::vector<ObjectId>& path);

    std::vector<HierarchyEntry> entries_;
};

} // namespace nexus::editor
