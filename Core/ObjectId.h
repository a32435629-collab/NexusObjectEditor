#pragma once

#include <cstdint>
#include <functional>

namespace nexus::editor {

class ObjectId {
public:
    using ValueType = std::uint64_t;

    constexpr ObjectId() noexcept = default;
    explicit constexpr ObjectId(ValueType value) noexcept : value_(value) {}

    [[nodiscard]] constexpr ValueType value() const noexcept { return value_; }
    [[nodiscard]] constexpr bool isValid() const noexcept { return value_ != 0; }
    explicit constexpr operator bool() const noexcept { return isValid(); }

    friend constexpr bool operator==(ObjectId lhs, ObjectId rhs) noexcept {
        return lhs.value_ == rhs.value_;
    }
    friend constexpr bool operator!=(ObjectId lhs, ObjectId rhs) noexcept {
        return !(lhs == rhs);
    }
    friend constexpr bool operator<(ObjectId lhs, ObjectId rhs) noexcept {
        return lhs.value_ < rhs.value_;
    }

private:
    ValueType value_{0}; // Zero is reserved as an invalid ID.
};

} // namespace nexus::editor

namespace std {
template <>
struct hash<nexus::editor::ObjectId> {
    size_t operator()(nexus::editor::ObjectId id) const noexcept {
        return hash<nexus::editor::ObjectId::ValueType>{}(id.value());
    }
};
} // namespace std
