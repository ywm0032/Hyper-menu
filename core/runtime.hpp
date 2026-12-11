#pragma once
#include "preferences.hpp"
#include <array>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
namespace hypermenu {
struct Stats {
    std::uint64_t attempts = 0, resets = 0, completions = 0;
    static void increment(std::uint64_t& value) { if(value < std::numeric_limits<std::uint64_t>::max()) ++value; }
    void attempt() { increment(attempts); }
    void reset() { increment(resets); attempt(); }
    void complete() { increment(completions); }
};
struct LabelValues { std::uint64_t attempts=0, resets=0, completions=0; };
inline std::string formatLabel(std::string_view pattern, LabelValues values) {
    std::string out;
    for(std::size_t i=0;i<pattern.size() && i<120;) {
        bool matched=false;
        for(auto [token,value]: std::array<std::pair<std::string_view,std::uint64_t>,3>{{{"{attempts}",values.attempts},{"{resets}",values.resets},{"{completions}",values.completions}}}) {
            if(pattern.substr(i,token.size())==token){out+=std::to_string(value);i+=token.size();matched=true;break;}
        }
        if(!matched) {char c=pattern[i++];if(c>=32 && c!=127) out+=c;}
    }
    return out;
}
inline double effectivePracticeSpeed(Preferences const& p,bool practice,bool enabled) {return practice && enabled && std::isfinite(p.speed) ? std::clamp(p.speed,0.1,5.0) : 1.0;}
struct Feature {std::string_view id,name,description;};
inline constexpr std::array<Feature,4> nativeFeatures{{{"hud","Attempt HUD","Show locally observed retry count"},{"compact","Compact HUD","Reduce label size"},{"fps-display","FPS display","Toggle Cocos diagnostic FPS display"},{"motion","Reduced motion","Skip popup, page and swipe animations"}}};
}
