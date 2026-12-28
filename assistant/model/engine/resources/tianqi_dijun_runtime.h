#ifndef TIANQI_DIJUN_RUNTIME_H
#define TIANQI_DIJUN_RUNTIME_H

 
 
 
 
#include <any>
#include <map>

 
 
 
 
 
 
 
struct TianqiDijunRuntime {
    int entry_count = 0;                
    bool next_entry_no_decay = false;   
     
    bool battle_start_done = false;     
    bool deploy_stamped = false;        
    bool watchers_registered = false;   
};

constexpr int kDijunStorageKey = 1128;

 
inline TianqiDijunRuntime& dijun_rt(std::map<int, std::any>& storage) {
    auto it = storage.find(kDijunStorageKey);
    if (it == storage.end()) {
        it = storage.emplace(kDijunStorageKey, TianqiDijunRuntime{}).first;
    }
    return std::any_cast<TianqiDijunRuntime&>(it->second);
}

inline const TianqiDijunRuntime* dijun_rt_find(const std::map<int, std::any>& storage) {
    auto it = storage.find(kDijunStorageKey);
    if (it == storage.end()) {
        return nullptr;
    }
     
    return std::any_cast<TianqiDijunRuntime>(&it->second);
}

 
 
 
 
struct DijunAidStamp {
    int round = -1;       
    bool full_hp = false;   
};

inline void dijun_stamp_entry(std::map<int, std::any>& on_stage_storage, int round, bool full_hp) {
    on_stage_storage[kDijunStorageKey] = DijunAidStamp{round, full_hp};
}

inline const DijunAidStamp* dijun_stamp_find(const std::map<int, std::any>& on_stage_storage) {
    auto it = on_stage_storage.find(kDijunStorageKey);
    if (it == on_stage_storage.end()) {
        return nullptr;
    }
    return std::any_cast<DijunAidStamp>(&it->second);
}

#endif   
