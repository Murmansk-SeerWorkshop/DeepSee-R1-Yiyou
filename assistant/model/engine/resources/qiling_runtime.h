#ifndef QILING_RUNTIME_H
#define QILING_RUNTIME_H

 
 
 
 
 
 
 
 
 
#include <map>

namespace qiling {

 
 
 
 
 
constexpr int kExilePublishBase = 15820000;    

inline int exile_mask(const std::map<int, std::any>& storage, int side) {
    const auto it = storage.find(kExilePublishBase + side);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void publish_exile_mask(std::map<int, std::any>& storage, int side, int mask) {
    storage[kExilePublishBase + side] = mask;
}

 
 
 
 
 
 
 
 
 
constexpr int kShenyinStacksPublishBase = 15830000;    

inline int shenyin_stacks(const std::map<int, std::any>& storage, int side) {
    const auto it = storage.find(kShenyinStacksPublishBase + side);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void publish_shenyin_stacks(std::map<int, std::any>& storage, int side, int stacks) {
    storage[kShenyinStacksPublishBase + side] = stacks;
}

}   

#endif   
