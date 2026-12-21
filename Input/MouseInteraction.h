#pragma once
#include "../Core/Geometry.h"
#include <cstdint>
namespace nexus::editor{enum class MouseButton:std::uint8_t{None,Left,Right,Middle,X1,X2};struct MouseState{Vec2 position{},previousPosition{},pressPosition{},dragDelta{};MouseButton button{MouseButton::None};bool pressed{false},down{false},released{false},dragging{false};float wheelDelta{0};};class MouseInteraction{public:void beginFrame()noexcept;void move(Vec2)noexcept;void press(MouseButton,Vec2)noexcept;void release(MouseButton,Vec2)noexcept;void setWheel(float d)noexcept{state_.wheelDelta+=d;}const MouseState&state()const noexcept{return state_;}bool isClick(float=4)const noexcept;bool isDragging(float=4)const noexcept;private:MouseState state_{};};}
