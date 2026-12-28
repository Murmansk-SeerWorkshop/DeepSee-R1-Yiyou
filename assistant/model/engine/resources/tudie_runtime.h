#ifndef TUDIE_RUNTIME_H
#define TUDIE_RUNTIME_H

 
 
 
 
 
 
 
 
 
 

#include <any>
#include <map>
#include <string>

namespace tudie {

 
 
 
constexpr int kWuMu   = -1;   
constexpr int kWhite  = 0;    
constexpr int kRed    = 1;    
constexpr int kYellow = 2;    
constexpr int kBlue   = 3;    
constexpr int kBlack  = 4;    

 
constexpr int kCurtainColorBase = 48610000;
 
 
 
constexpr int kChangeRoundKey = 48610100;
constexpr int kNoChange = -1;
 
 
constexpr int kCurtainSeenBase = 48610200;
 
constexpr int kArmedFlagBase = 48610300;

 
inline int curtain_color(const std::map<int, std::any>& storage, int side) {
    const auto it = storage.find(kCurtainColorBase + side);
    return it == storage.end() ? kWuMu : std::any_cast<int>(it->second);
}

 
inline int seen_colors(const std::map<int, std::any>& storage, int side) {
    const auto it = storage.find(kCurtainSeenBase + side);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

 
inline int change_round(const std::map<int, std::any>& storage) {
    const auto it = storage.find(kChangeRoundKey);
    return it == storage.end() ? kNoChange : std::any_cast<int>(it->second);
}

 
 
inline int name_color(const std::string& name) {
    if (name.find("赤") != std::string::npos || name.find("红") != std::string::npos) {
        return kRed;
    }
    if (name.find("黄") != std::string::npos) {
        return kYellow;
    }
    if (name.find("蓝") != std::string::npos) {
        return kBlue;
    }
    if (name.find("黑") != std::string::npos) {
        return kBlack;
    }
    return kWhite;
}

 
 
 
 
inline bool dye_curtain(std::map<int, std::any>& storage, int side, int color, int round) {
    const int old = curtain_color(storage, side);
    storage[kCurtainColorBase + side] = color;
    if (color > kWhite) {
        storage[kCurtainSeenBase + side] = seen_colors(storage, side) | (1 << color);
    }
    if (old != color && (old > kWhite || color > kWhite)) {
        storage[kChangeRoundKey] = round;
        return true;
    }
    return false;
}

 
 
inline void grant_white(std::map<int, std::any>& storage, int side) {
    dye_curtain(storage, side, kWhite, kNoChange);
}

}   

#endif   
