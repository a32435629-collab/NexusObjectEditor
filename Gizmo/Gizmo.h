#pragma once
#include "Core/UIObject.h"
#include "Handles.h"
#include "ResizeTool.h"
#include "RotateTool.h"
#include "PivotSystem.h"
namespace nexus::editor {
enum class GizmoMode { Select, Move, Resize, Rotate, Pivot };
class Gizmo {
public:
 void setMode(GizmoMode mode) noexcept {mode_=mode;}
 [[nodiscard]] GizmoMode mode() const noexcept{return mode_;}
 [[nodiscard]] HandleHit hitTest(const UIObject& object,Vec2 mouse,const HandleSettings& settings={}) const noexcept;
 bool begin(UIObject& object,GizmoHandle handle,Vec2 mouse) noexcept;
 bool update(UIObject& object,Vec2 mouse,bool keepAspect=false,float rotationSnap=0.0f) noexcept;
 void end() noexcept;
 void cancel(UIObject& object) noexcept;
 [[nodiscard]] bool active() const noexcept{return active_;}
private:
 GizmoMode mode_{GizmoMode::Select}; GizmoHandle handle_{GizmoHandle::None};
 Transform initial_{}; Vec2 startMouse_{}; bool active_{false};
 ResizeTool resize_; RotateTool rotate_;
};
} // namespace nexus::editor
