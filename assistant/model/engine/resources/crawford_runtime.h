#ifndef CRAWFORD_RUNTIME_H
#define CRAWFORD_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <any>
#include <map>

 
 
 
struct CrawfordRuntime {
    bool excited_snapshot = false;   
    int snapshot_count = 0;          
    bool pp_restore_pending = false;   
    bool view_clamped = false;   
    int clamped_self[6]{};       
    int clamped_opp[6]{};        
};

 
 
 
struct CrawfordMovesState {
    int break_watch_until = -1;       
    bool break_watch_up = false;      
    bool pink_1475_up = false;        
    int pink_1475_until = -1;         
    int swap_watch_until = -1;        
    bool swap_watch_up = false;       
    int tune_1574_pct = 10;           
};

 
 
constexpr int kCrawfordOnStageRuntimeKey = 4644;      
constexpr int kCrawfordOnStageConstructsKey = 4645;   
 
constexpr int kCrawfordMovesKeyBase = 4645;           
constexpr int kCrawfordPubOppReduceBase = 4644100;    
                                                      
                                                      

 
inline int crawford_constructs(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kCrawfordOnStageConstructsKey);
    return it == pet.on_stage_storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void crawford_set_constructs(ElfPet& pet, int bitfield) {
    pet.on_stage_storage[kCrawfordOnStageConstructsKey] = bitfield;
}

 
inline CrawfordRuntime& crawford_rt(ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kCrawfordOnStageRuntimeKey);
    if (it == pet.on_stage_storage.end()) {
        it = pet.on_stage_storage.emplace(kCrawfordOnStageRuntimeKey, CrawfordRuntime{}).first;
    }
    return std::any_cast<CrawfordRuntime&>(it->second);
}

 
inline CrawfordMovesState& crawford_moves_rt(std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kCrawfordMovesKeyBase * 100 + side);
    if (it == storage.end()) {
        it = storage.emplace(kCrawfordMovesKeyBase * 100 + side, CrawfordMovesState{}).first;
    }
    return std::any_cast<CrawfordMovesState&>(it->second);
}

 
inline void crawford_pub_opp_reduce(std::map<int, std::any>& storage, int side, bool pending) {
    storage[kCrawfordPubOppReduceBase + side] = pending ? 1 : 0;
}

inline bool crawford_pub_opp_reduce(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kCrawfordPubOppReduceBase + side);
    return it != storage.end() && std::any_cast<int>(it->second) != 0;
}

inline int crawford_count_constructs(int bitfield) {
    int n = 0;
    while (bitfield) {
        n += bitfield & 1;
        bitfield >>= 1;
    }
    return n;
}

#endif   
