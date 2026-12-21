#pragma once

#include "Core/ObjectRegistry.h"

#include <string>
#include <vector>

namespace nexus::editor {

class SelectionSystem;

class ObjectExplorer {
public:
    explicit ObjectExplorer(ObjectRegistry& registry) noexcept;

    [[nodiscard]] std::vector<ObjectId> visibleObjects() const;
    [[nodiscard]] UIObject* find(ObjectId id) noexcept;
    [[nodiscard]] const UIObject* find(ObjectId id) const noexcept;

    bool select(ObjectId id);
    bool rename(ObjectId id, std::string name);
    bool setVisible(ObjectId id, bool visible);
    bool setLocked(ObjectId id, bool locked);
    bool remove(ObjectId id);

private:
    ObjectRegistry& registry_;
    ObjectId selected_{};
};

} // namespace nexus::editor
