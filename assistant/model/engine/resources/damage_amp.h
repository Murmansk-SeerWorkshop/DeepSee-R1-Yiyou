#pragma once
#include <fsm/battleContext.h>

 
 
inline void amp_extra(BattleContext* ctx, int owner, int pct) {
    int(&slots)[4] = ctx->ws.damage_add_extra_mul[owner];
    for (int& slot : slots) {
        if (slot == 0) {
            slot = pct;
            return;
        }
    }
    slots[3] = (100 + slots[3]) * (100 + pct) / 100 - 100;    
}
