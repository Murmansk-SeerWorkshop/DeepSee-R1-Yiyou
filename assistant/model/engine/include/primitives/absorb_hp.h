#pragma once
#include <algorithm>
#include <fsm/battleContext.h>

 
 
 
namespace absorb_hp {
struct Result {
    int lost = 0;          
    bool immune = false;   
    bool down = false;     
};
template <class Hurt, class Heal>
Result settle(BattleContext* ctx, int target, int recover, Hurt&& hurt, Heal&& heal) {
    Result out;
    const auto& foe = ctx->getPet(target);
    if (foe.hp > 0) {
        const auto saved = ctx->resolvedPink;
        ctx->resolvedPink = PinkDamageResolved{};
        const int before = foe.hp;
        hurt();
        out.lost = std::max(0, before - foe.hp);
        const auto& r = ctx->resolvedPink;
        if (r.raw <= 0) ctx->resolvedPink = saved;    
        else out.immune = !out.lost && r.target == target && r.final <= 0
                          && r.absorbed <= 0 && r.true_damage <= 0;
    } else {
         
        const int slot = ctx->on_stage[target];
        if (foe.id < 0 || slot < 0 || slot >= 6 || ctx->pet_death_notified[target][slot]
            || ctx->is_vanished(target, slot)) {
            out.down = true;
            return out;
        }
    }
    if (recover > 0) heal(recover);
    return out;
}
}   
