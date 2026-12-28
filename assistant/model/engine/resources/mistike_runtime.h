#ifndef MISTIKE_RUNTIME_H
#define MISTIKE_RUNTIME_H

 
 
 
 
 
 
#include <any>
#include <map>
#include <string>

#include <fsm/battleContext.h>

 
inline const char* mistike_lock_name() {
    return "蚩庸之锁";
}
constexpr int kMistikeLockCap = 3;    

 
 
constexpr int kMistikeMarkId = 2268;
constexpr int kMistikeFatigueId = 7;  

 
 
constexpr int kMistikePubLockBase = 4676000;
 
 
constexpr int kMistikePubLockSlotBase = 4676500;

inline void mistike_publish_locks(std::map<int, std::any>& storage, int side, int locks) {
    storage[kMistikePubLockBase + side] = locks;
}

inline int mistike_pub_locks(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kMistikePubLockBase + side);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void mistike_publish_lock_slot(std::map<int, std::any>& storage, int side, int slot) {
    storage[kMistikePubLockSlotBase + side] = slot;
}

inline int mistike_pub_lock_slot(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kMistikePubLockSlotBase + side);
    return it == storage.end() ? -1 : std::any_cast<int>(it->second);
}

 
 
inline void mistike_sync_hit_level(BattleContext* ctx, int opp) {
    const int side = 1 - opp;
    const int host = ctx->find_pet_with_soulmark(side, kMistikeMarkId);    
    int locks = 0;
    if (host >= 0 && ctx->on_stage[side] == host) {
        for (const Mark& mark : ctx->getPet(opp).marks) {
            if (mark.name == mistike_lock_name()) {
                locks = mark.count;
            }
        }
    }
    ctx->ws.hit_level_extra[opp] = -locks;
}

#endif   
