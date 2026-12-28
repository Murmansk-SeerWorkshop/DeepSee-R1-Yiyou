#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

constexpr int k1387ArmedBase = 990138700;    

 
 
EffectResult effect_1387_shield_break_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1387, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1387, args,
                     "1387 布局=[owner,target,盾点,固伤]");
    const int self = args.int_args[0];
    const int shield = args.int_args[2];
    const int fixed = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1387, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(shield > 0 && fixed > 0, 1387, args, "需要 盾点/固伤 > 0");
    ctx->getPet(self).shield_bank_.add( 0, shield,  1387,
                                        0);
    ctx->plugin_storage[k1387ArmedBase + self] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, self, ctx->roundCount,  0,
         false,
        [self, fixed](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->fixed_damage) {
                return;
            }
            const int key = k1387ArmedBase + self;
            const auto it = c->plugin_storage.find(key);
            if (it == c->plugin_storage.end() || any_int_or(it->second) != 1) {
                return;    
            }
            c->plugin_storage.erase(key);
            const int opp = 1 - self;
            if (c->getPet(opp).hp > 0) {
                (void)g_core->fixed_damage(c, opp, fixed);
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);   
    return EffectResult::kOk;
}

 
 
EffectResult effect_1659_rand_fixed_or_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1659, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1659, args,
                     "1659 布局=[owner,target,固低,固高,吸低,吸高]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int fix_lo = args.int_args[2];
    const int fix_hi = args.int_args[3];
    const int drain_lo = args.int_args[4];
    const int drain_hi = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1659, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fix_lo > 0 && fix_hi >= fix_lo && drain_lo > 0 && drain_hi >= drain_lo,
                     1659, args, "需要 区间合法（低>0、高≥低）");
    if (!g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int amount = choose_skill_range(*ctx, 1659, 0, owner, opp, fix_lo, fix_hi,
                                          ChanceSingleton::SkipDraw);
    if (ctx->crit_happened[owner]) {
         
         
        const int drain = choose_skill_range(*ctx, 1659, 1, owner, opp, drain_lo, drain_hi,
                                             ChanceSingleton::SkipDraw);
        (void)absorb_hp::take(ctx, owner, opp, drain, DamageKind::FIXED);
        return EffectResult::kOk;
    }
     
    g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1387, effect_1387_shield_break_fixed)
SKILL_EFFECT(1659, effect_1659_rand_fixed_or_drain)
