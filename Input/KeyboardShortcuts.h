#pragma once
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
namespace nexus::editor{enum class KeyModifier:std::uint8_t{None=0,Shift=1,Control=2,Alt=4,Super=8};constexpr KeyModifier operator|(KeyModifier a,KeyModifier b)noexcept{return static_cast<KeyModifier>(static_cast<unsigned>(a)|static_cast<unsigned>(b));}struct Shortcut{int key{0};KeyModifier modifiers{KeyModifier::None};bool operator==(const Shortcut&o)const noexcept{return key==o.key&&modifiers==o.modifiers;}};class KeyboardShortcuts{public:using Callback=std::function<void()>;bool bind(std::string,Shortcut,Callback);bool unbind(const std::string&);bool trigger(Shortcut)const;bool triggerAction(const std::string&)const;bool contains(const std::string&)const;void clear()noexcept;private:struct Binding{Shortcut shortcut;Callback callback;};std::unordered_map<std::string,Binding> bindings_;};}
