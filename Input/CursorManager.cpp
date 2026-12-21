#include "CursorManager.h"
namespace nexus::editor{void CursorManager::push(CursorType c)noexcept{previous_=current_;hasPrevious_=true;current_=c;}void CursorManager::pop()noexcept{if(hasPrevious_){current_=previous_;hasPrevious_=false;}}void CursorManager::reset()noexcept{current_=previous_=CursorType::Arrow;hasPrevious_=false;}}
