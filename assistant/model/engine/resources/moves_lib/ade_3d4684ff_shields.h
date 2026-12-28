#pragma once
#include "limited_skill.h"

 
 
namespace self_shield {
 
 
inline void renew(ShieldBank& bank, int source, int amount) {
    if (bank.quantity_of(source) > 0) bank.refresh_source(source, amount);
    else bank.add(0, amount, source, 0);
}
inline void expire_on_leave(BattleContext* ctx, int owner, int effect, int source,
                            bool hood = false) {
    limited_skill::watch(ctx, owner, effect, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 0,
        [owner, slot = ctx->on_stage[owner], source, hood](BattleContext* c, const BattleEvent& e) {
            if (e.actor != owner) return false;
            auto& pet = c->seerRobot[owner].elfPets[slot];
            if (hood) pet.hood_bank_.erase_source(source);
            else pet.shield_bank_.erase_source(source);
            return true;
        });
}
}  
