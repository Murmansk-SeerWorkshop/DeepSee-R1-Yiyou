#ifndef FUTURE_LINK_H
#define FUTURE_LINK_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <any>
#include <map>

#include <fsm/battleContext.h>

 
constexpr int kFutureLinkLevelKey = 990219701;
 
constexpr int kFutureLinkMaxLevel = 3;

 
inline int future_link_level(const BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return 0;
    }
    auto& storage = ctx->seerRobot[side].elfPets[slot].soulmark_storage;
    auto it = storage.find(kFutureLinkLevelKey);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

 
inline void future_link_set_level(BattleContext* ctx, int side, int slot, int level) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return;
    }
    ctx->seerRobot[side].elfPets[slot].soulmark_storage[kFutureLinkLevelKey] = level;
}

#endif   
