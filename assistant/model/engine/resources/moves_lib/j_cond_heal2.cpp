 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
int j125_official_slot_to_engine(int official) {
    switch (official) {
        case 0: return 0;
        case 1: return 2;
        case 2: return 1;
        case 3: return 3;
        case 4: return 4;
        case 5: return 5;
        default: return -1;
    }
}

 
EffectResult j125_round_stat_up_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int slot = args.int_args[1];
    const int delta = args.int_args[2];
    if (owner < 0 || owner > 1 || slot < 0 || slot >= BattleContext::kAbilityLevelSlotCount
        || delta == 0) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_change(ctx, owner, slot, delta);
    return EffectResult::kOk;
}

 
 
EffectResult effect_407_round_stat_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 407, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 407, args,
                     "407 布局=[owner,target,槽,增量,回合]");
    const int owner = args.int_args[0];
    const int official_slot = args.int_args[2];
    const int delta = args.int_args[3];
    const int rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0 && delta > 0, 407, args,
                     "需要 owner∈{0,1} 增量/回合>0");
    const int slot = j125_official_slot_to_engine(official_slot);
    EFFECT_ARG_GUARD(slot >= 0, 407, args, "407 {0} 槽码超出官方码序（0-4）");
    (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 407, rounds,
                                      std::vector<int>{owner, slot, delta},
                                      &j125_round_stat_up_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_404_heal_both_full(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 404, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 404, args,
                     "404 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     404, args, "需要 owner/target ∈ {0,1}");
    (void)heal_max_hp_fraction(ctx, owner, 1);
    (void)heal_max_hp_fraction(ctx, opp, 1);
    return EffectResult::kOk;
}

 
 
EffectResult effect_541_low_damage_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 541, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 541, args,
                     "541 布局=[owner,target,阈值,回复]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int heal = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     541, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && heal > 0, 541, args, "需要 阈值/回复 > 0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, heal](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) {
                return;    
            }
            if (d.final >= threshold) {
                return;    
            }
            (void)g_core->heal_amount(c, owner, heal);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(407, effect_407_round_stat_up)
SKILL_EFFECT(404, effect_404_heal_both_full)
SKILL_EFFECT(541, effect_541_low_damage_heal)
