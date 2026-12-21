#pragma once
#include <cstdint>
namespace nexus::editor {enum class CursorType:std::uint8_t{Arrow,Hand,Crosshair,Move,Text,ResizeHorizontal,ResizeVertical,ResizeDiagonalNWSE,ResizeDiagonalNESW,Rotate,NotAllowed,Hidden};class CursorManager{public:void set(CursorType c)noexcept{current_=c;}CursorType current()const noexcept{return current_;}CursorType previous()const noexcept{return previous_;}void push(CursorType)noexcept;void pop()noexcept;void reset()noexcept;private:CursorType current_{CursorType::Arrow},previous_{CursorType::Arrow};bool hasPrevious_{false};};}
