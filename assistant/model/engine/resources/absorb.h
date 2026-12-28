#pragma once
#include <primitives/absorb_hp.h>

 
 
namespace absorb_hp {
inline Result take(BattleContext* ctx, int actor, int target, int amount, DamageKind kind,
                   int recover = -1) {
    if (!ctx || !g_core || actor < 0 || actor > 1 || target != 1 - actor || amount <= 0) return {};
    return settle(ctx, target, recover < 0 ? amount : recover,
        [&] {
            if (kind == DamageKind::TRUE_DMG) g_core->deal_true_damage(ctx, target, amount, actor);
            else g_core->deal_pink_damage(ctx, target, amount, kind, actor);
        },
        [&](int n) { g_core->heal_amount(ctx, actor, n); });
}
}   
