#include "HierarchyTree.h"

#include <algorithm>

namespace nexus::editor {

void HierarchyTree::rebuild(const ObjectRegistry& registry, const ParentSystem& parents) {
    entries_.clear();
    std::vector<ObjectId> path;
    for (const ObjectId root : parents.roots()) {
        appendBranch(root, 0, registry, parents, path);
    }
}

const HierarchyEntry* HierarchyTree::find(ObjectId id) const noexcept {
    const auto it = std::find_if(entries_.begin(), entries_.end(),
        [id](const HierarchyEntry& entry) { return entry.id == id; });
    return it == entries_.end() ? nullptr : &*it;
}

void HierarchyTree::appendBranch(ObjectId id, std::size_t depth,
                                 const ObjectRegistry& registry,
                                 const ParentSystem& parents,
                                 std::vector<ObjectId>& path) {
    const UIObject* object = registry.find(id);
    if (!object || std::find(path.begin(), path.end(), id) != path.end()) {
        return;
    }

    const auto children = parents.childrenOf(id);
    const auto index = entries_.size();
    entries_.push_back({id, parents.parentOf(id), depth, children.size(),
                        object->type == ObjectType::Container});

    path.push_back(id);
    for (const ObjectId child : children) {
        appendBranch(child, depth + 1, registry, parents, path);
    }
    path.pop_back();

    // Child count reflects live objects only.
    std::size_t liveChildren = 0;
    for (const ObjectId child : children) {
        if (registry.contains(child)) {
            ++liveChildren;
        }
    }
    entries_[index].childCount = liveChildren;
}

} // namespace nexus::editor
