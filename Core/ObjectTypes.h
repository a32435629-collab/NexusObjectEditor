#pragma once

#include <cstdint>

namespace nexus::editor {

enum class ObjectType : std::uint8_t {
    Shape,
    Text,
    Image,
    Container,
    Custom,
    Button,
    Display
};

enum class ShapeType : std::uint8_t {
    None,
    Rectangle,
    RoundedRectangle,
    Ellipse,
    Triangle,
    Line,
    Polygon
};

enum class HorizontalAlignment : std::uint8_t {
    Left,
    Center,
    Right
};

enum class VerticalAlignment : std::uint8_t {
    Top,
    Center,
    Bottom
};

} // namespace nexus::editor
