#pragma once
#include "../Core/ObjectId.h"
#include <algorithm>
#include <vector>
namespace nexus::editor {
class SelectionState {
public:
 [[nodiscard]] const std::vector<ObjectId>& ids()const noexcept{return ids_;}
 [[nodiscard]] std::size_t size()const noexcept{return ids_.size();}
 [[nodiscard]] bool empty()const noexcept{return ids_.empty();}
 [[nodiscard]] bool contains(ObjectId id)const noexcept{return std::find(ids_.begin(),ids_.end(),id)!=ids_.end();}
 [[nodiscard]] ObjectId primary()const noexcept{return primary_;}
 void clear()noexcept{ids_.clear();primary_={};}
 bool setPrimary(ObjectId id){if(!contains(id))return false;primary_=id;return true;}
 bool add(ObjectId id){if(!id||contains(id))return false;ids_.push_back(id);primary_=id;return true;}
 bool remove(ObjectId id){auto it=std::find(ids_.begin(),ids_.end(),id);if(it==ids_.end())return false;ids_.erase(it);if(primary_==id)primary_=ids_.empty()?ObjectId{}:ids_.back();return true;}
 void replace(std::vector<ObjectId> ids){clear();for(auto id:ids)add(id);}
 void toggle(ObjectId id){if(!remove(id))add(id);}
private:
 std::vector<ObjectId> ids_;
 ObjectId primary_{};
};
}
