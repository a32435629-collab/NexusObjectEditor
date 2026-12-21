#pragma once
#include "HitTesting.h"
#include "SelectionState.h"
namespace nexus::editor {
enum class MarqueeMode { Replace, Add, Toggle, Subtract };
class MarqueeSelection {
public:
 void begin(Vec2 start,MarqueeMode mode=MarqueeMode::Replace)noexcept;
 void update(Vec2 current)noexcept;
 void cancel()noexcept;
 [[nodiscard]] bool active()const noexcept{return active_;}
 [[nodiscard]] Rect bounds()const noexcept{return Rect::normalized(start_,current_);}
 [[nodiscard]] Vec2 start()const noexcept{return start_;}
 [[nodiscard]] Vec2 current()const noexcept{return current_;}
 [[nodiscard]] std::vector<ObjectId> query(const ObjectRegistry& registry,bool fullyContained=false)const;
 void commit(const ObjectRegistry& registry,SelectionState& selection,bool fullyContained=false)const;
private:
 Vec2 start_{},current_{};
 MarqueeMode mode_{MarqueeMode::Replace};
 bool active_{false};
};
}
