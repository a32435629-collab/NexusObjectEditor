#pragma once

#include "Core/ObjectRegistry.h"
#include "Hierarchy/ParentSystem.h"

#include <algorithm>
#include <functional>
#include <optional>
#include <vector>

namespace nexus::editor {

template <typename T>
struct InspectedValue {
    bool hasValue{false};
    bool mixed{false};
    T value{};
};

class InspectorContext {
public:
    explicit InspectorContext(ObjectRegistry& registry, ParentSystem* parents = nullptr) noexcept
        : registry_(registry), parents_(parents) {}

    void setSelection(std::vector<ObjectId> ids) {
        selection_.clear();
        for (ObjectId id : ids) {
            if (registry_.contains(id) &&
                std::find(selection_.begin(), selection_.end(), id) == selection_.end())
                selection_.push_back(id);
        }
    }

    void setSelection(ObjectId id) { setSelection(id ? std::vector<ObjectId>{id} : std::vector<ObjectId>{}); }
    void clearSelection() noexcept { selection_.clear(); }
    [[nodiscard]] const std::vector<ObjectId>& selection() const noexcept { return selection_; }
    [[nodiscard]] std::size_t selectionSize() const noexcept { return selection_.size(); }
    [[nodiscard]] bool hasSelection() const noexcept { return !selection_.empty(); }
    [[nodiscard]] bool isSingleSelection() const noexcept { return selection_.size() == 1; }
    [[nodiscard]] ObjectRegistry& registry() noexcept { return registry_; }
    [[nodiscard]] const ObjectRegistry& registry() const noexcept { return registry_; }
    [[nodiscard]] ParentSystem* parents() noexcept { return parents_; }
    [[nodiscard]] const ParentSystem* parents() const noexcept { return parents_; }
    void setParentSystem(ParentSystem* parents) noexcept { parents_ = parents; }

    template <typename T, typename Getter, typename Equal = std::equal_to<T>>
    [[nodiscard]] InspectedValue<T> read(Getter getter, Equal equal = {}) const {
        InspectedValue<T> result;
        for (ObjectId id : selection_) {
            const UIObject* object = registry_.find(id);
            if (!object) continue;
            const T current = getter(*object);
            if (!result.hasValue) {
                result.hasValue = true;
                result.value = current;
            } else if (!equal(result.value, current)) {
                result.mixed = true;
            }
        }
        return result;
    }

    template <typename Mutator>
    std::size_t apply(Mutator mutator) {
        std::size_t changed = 0;
        for (ObjectId id : selection_) {
            if (UIObject* object = registry_.find(id)) {
                mutator(*object);
                ++changed;
            }
        }
        return changed;
    }

private:
    ObjectRegistry& registry_;
    ParentSystem* parents_{nullptr};
    std::vector<ObjectId> selection_;
};

} // namespace nexus::editor
