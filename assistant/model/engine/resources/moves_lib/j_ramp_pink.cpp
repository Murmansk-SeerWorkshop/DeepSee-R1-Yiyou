#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "ramp_uses.h"

namespace {

constexpr int k1366PctBase = 990136600;    

 
 
EffectResult effect_1366_ramp_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1366, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1366, args,
                     "1366 布局=[owner,target,pct0,step,cap]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct0 = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1366, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct0 > 0 && step > 0 && cap >= pct0, 1366, args,
                     "需要 pct0>0 step>0 cap>=pct0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    auto& store = ctx->getPet(owner).on_stage_storage;
    auto& cell = store[k1366PctBase];
    if (!cell.has_value()) {
        ctx->register_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner, target](BattleContext* c, int bucket_owner) {
                if (bucket_owner != owner) return;
                const auto& d = c->resolvedDamage;
                if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) return;
                auto& data = c->getPet(owner).on_stage_storage[k1366PctBase];
                const auto* use = std::any_cast<std::pair<int,int>>(&data);
                if (!use || use->first != c->skill_use_seq[owner]) return;
                g_core->deal_pink_damage(c, target, d.final * use->second / 100,
                                         DamageKind::PERCENT_VALUE, owner);
            });
    }
    const int uses = any_int_or(store[1366]);
    const int pct = std::min(cap, pct0 + std::max(0, uses - 1) * step);
    cell = std::make_pair(int(ctx->skill_use_seq[owner]), pct);
    return EffectResult::kOk;
}

 
 
EffectResult effect_903_highhp_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 903, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 903, args,
                     "903 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     903, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 903, args, "需要 pct > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= ctx->getPet(opp).hp) {
        return EffectResult::kOk;    
    }
    const int pink = max_hp_of(ctx, owner) * pct / 100;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

}   

CARRY_EFFECT(1366, watch_ramp_uses)
SKILL_EFFECT(1366, effect_1366_ramp_pink)
SKILL_EFFECT(903, effect_903_highhp_pink)
