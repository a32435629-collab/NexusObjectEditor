#include "Inspector.h"
#include <utility>
namespace nexus::editor {
Inspector::Inspector(ObjectRegistry& r,ParentSystem* p)noexcept
 :context_(r,p),transform_(context_),appearance_(context_),shape_(context_),layer_(context_),parent_(context_){}
void Inspector::setSelection(std::vector<ObjectId> ids){context_.setSelection(std::move(ids));}
void Inspector::setSelection(ObjectId id){context_.setSelection(id);}
void Inspector::clearSelection()noexcept{context_.clearSelection();}
const std::vector<ObjectId>& Inspector::selection()const noexcept{return context_.selection();}
std::size_t Inspector::selectionSize()const noexcept{return context_.selectionSize();}
bool Inspector::hasSelection()const noexcept{return context_.hasSelection();}
bool Inspector::isSingleSelection()const noexcept{return context_.isSingleSelection();}
}
