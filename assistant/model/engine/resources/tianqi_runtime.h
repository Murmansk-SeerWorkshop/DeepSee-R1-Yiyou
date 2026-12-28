#ifndef TIANQI_RUNTIME_H
#define TIANQI_RUNTIME_H

 
 
 
 
#include <any>
#include <map>

struct TianqiRuntime {
    int dial = 0;              
    int shield_round = -1;     
    int re_star_at = -1;       
    bool returning = false;    
    bool pink_registered = false;   
    int watcher_id = 0;        
    int atk_immune_handle = 0;   
    int last_turn_round = -1;  
};

 
constexpr int kTianqiStorageKeyBase = 4677;

 
inline TianqiRuntime& tianqi_rt(std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kTianqiStorageKeyBase * 100 + side);
    if (it == storage.end()) {
        it = storage.emplace(kTianqiStorageKeyBase * 100 + side, TianqiRuntime{}).first;
    }
    return std::any_cast<TianqiRuntime&>(it->second);
}

inline const TianqiRuntime* tianqi_rt_find(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kTianqiStorageKeyBase * 100 + side);
    return it == storage.end() ? nullptr : std::any_cast<const TianqiRuntime*>(&it->second) != nullptr
                                            ? *std::any_cast<const TianqiRuntime*>(&it->second)
                                            : nullptr;
}

 
 
 
 
 
 
constexpr int kTianqiPubDialBase = 4677000;
constexpr int kTianqiPubReturningBase = 4677100;

inline void tianqi_publish(std::map<int, std::any>& storage, int side, int dial, bool returning) {
    storage[kTianqiPubDialBase + side] = dial;
    storage[kTianqiPubReturningBase + side] = returning ? 1 : 0;
}

inline int tianqi_pub_dial(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kTianqiPubDialBase + side);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline bool tianqi_pub_returning(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kTianqiPubReturningBase + side);
    return it != storage.end() && std::any_cast<int>(it->second) != 0;
}

#endif   
