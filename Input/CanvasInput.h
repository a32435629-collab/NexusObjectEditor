#pragma once
#include "../Core/Geometry.h"
#include "../Core/ObjectRegistry.h"
#include <optional>
namespace nexus::editor {
enum class PointerButton { None, Left, Right, Middle, X1, X2 };
enum class InputModifiers : unsigned { None=0, Shift=1, Control=2, Alt=4, Super=8 };
constexpr InputModifiers operator|(InputModifiers a,InputModifiers b) noexcept{return static_cast<InputModifiers>(static_cast<unsigned>(a)|static_cast<unsigned>(b));}
constexpr bool hasModifier(InputModifiers a,InputModifiers b) noexcept{return (static_cast<unsigned>(a)&static_cast<unsigned>(b))!=0;}
struct PointerEvent {Vec2 position{},delta{};PointerButton button{PointerButton::None};InputModifiers modifiers{InputModifiers::None};float wheel{0};};
class CanvasInput {public:void setCanvasBounds(Rect)noexcept;Rect canvasBounds()const noexcept{return bounds_;}bool contains(Vec2)const noexcept;Vec2 screenToCanvas(Vec2)const noexcept;Vec2 canvasToScreen(Vec2)const noexcept;void setView(Vec2,float)noexcept;Vec2 pan()const noexcept{return pan_;}float zoom()const noexcept{return zoom_;}void panBy(Vec2)noexcept;void zoomAt(Vec2,float,float=0.05f,float=32.0f)noexcept;void resetView()noexcept;std::optional<ObjectId> hitTest(const ObjectRegistry&,Vec2,bool=false)const noexcept;private:Rect bounds_{};Vec2 pan_{};float zoom_{1};};
}
