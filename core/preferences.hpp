#pragma once
#include <algorithm>
#include <cmath>
#include <string_view>
namespace hypermenu {
struct Preferences {
    int fps = 240;
    double speed = 1.0;
    bool practiceOnly = true;
    bool setFPS(int value) noexcept { fps = std::clamp(value,30,1000); return fps == value; }
    bool setSpeed(double value) noexcept {
        if (!std::isfinite(value)) return false;
        speed = std::clamp(value,0.1,5.0);
        return speed == value;
    }
};
inline bool validExtensionType(std::string_view type) noexcept {
    return type == "hud-label" || type == "theme" || type == "practice-preset";
}
inline bool validExtensionDraft(std::string_view name, std::string_view description,
                                std::string_view type) noexcept {
    return name.size() <= 40 && name.find_first_not_of(" \t\r\n") != name.npos &&
           description.size() <= 100 && description.find_first_not_of(" \t\r\n") != description.npos &&
           validExtensionType(type);
}
}
