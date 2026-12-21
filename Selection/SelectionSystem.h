#pragma once
#include "HitTesting.h"
#include "MarqueeSelection.h"
#include "SelectionState.h"
namespace nexus::editor {
enum class SelectionOperation { Replace, Add, Toggle, Remove };
class SelectionSystem {
public:
 explicit SelectionSystem(ObjectRegistry& registry)noexcept:registry_(registry){}
 [[nodiscard]] const SelectionState& state()const noexcept{return state_;}
 [[nodiscard]] SelectionState& state()noexcept{return state_;}
 [[nodiscard]] const std::vector<ObjectId>& selected()const noexcept{return state_.ids();}
 [[nodiscard]] ObjectId primary()const noexcept{return state_.primary();}
 [[nodiscard]] bool isSelected(ObjectId id)const noexcept{return state_.contains(id);}
 void clear()noexcept{state_.clear();}
 bool select(ObjectId id,SelectionOperation operation=SelectionOperation::Replace);
 std::size_t select(const std::vector<ObjectId>& ids,SelectionOperation operation=SelectionOperation::Replace);
 [[nodiscard]] std::optional<ObjectId> hitTest(Vec2 point,bool includeLocked=false)const noexcept;
 bool selectAt(Vec2 point,SelectionOperation operation=SelectionOperation::Replace,bool includeLocked=false);
 void prune();
 [[nodiscard]] MarqueeSelection& marquee()noexcept{return marquee_;}
 [[nodiscard]] const MarqueeSelection& marquee()const noexcept{return marquee_;}
 void commitMarquee(bool fullyContained=false);
private:
 ObjectRegistry& registry_;
 SelectionState state_;
 MarqueeSelection marquee_;
};
}
