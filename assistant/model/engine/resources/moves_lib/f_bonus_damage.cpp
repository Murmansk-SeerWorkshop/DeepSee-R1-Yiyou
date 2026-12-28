#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "use_window.h"

namespace {

 
 
 
NumericalPropertyIndex stat_593_engine_slot(int official_code) {
    switch (official_code) {
        case 0: return NumericalPropertyIndex::PHYSICAL_ATTACK;
        case 1: return NumericalPropertyIndex::DEFENSE;
        case 2: return NumericalPropertyIndex::SPECIAL_ATTACK;
        case 3: return NumericalPropertyIndex::SPECIAL_DEFENSE;
        case 4: return NumericalPropertyIndex::SPEED;
        default: return NumericalPropertyIndex::HP;    
    }
}

 
 
 
EffectResult effect_593_percent_of_stat(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 593, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 593, args,
                     "需要 [owner,target,取值方,官方属性码,百分比]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int side_code = args.int_args[2];
    const int stat_code = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     593, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(side_code == 0 || side_code == 1, 593, args,
                     "取值方 {0}=自身 / {1}=对方（4399 口径）");
    EFFECT_ARG_GUARD(stat_code >= 0 && stat_code <= 4, 593, args,
                     "官方属性码 0攻/1防/2特攻/3特防/4速（4399 六载体交叉验证）");
    EFFECT_ARG_GUARD(pct > 0, 593, args, "需要 pct > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int stat_side = (side_code == 0) ? owner : opp;
    const int stat_value = ctx->getPet(stat_side)
        .numericalProperties[stat_593_engine_slot(stat_code)];
    const int amount = stat_value * pct / 100;
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
    g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_455_per_hp_lost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 455, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 455, args,
                     "需要 [owner,target,损失档,附加点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int step = args.int_args[2];
    const int per = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     455, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(step > 0 && per > 0, 455, args, "需要 损失档>0 且 附加点数>0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int lost = max_hp_of(ctx, owner) - ctx->getPet(owner).hp;
    if (lost <= 0) {
        return EffectResult::kOk;    
    }
    const int amount = lost / step * per;
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
    g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1004_round_tick(BattleContext* ctx, const EffectArgs& args) {
    const int self = args.int_args[0], opp = args.int_args[1];
    if (executed_skill_this_round(ctx, self)) {
        const int gain = args.int_args[2] * (ctx->getPet(self).hp > ctx->getPet(opp).hp ? 2 : 1);
        g_core->deal_pink_damage(ctx, opp, gain, DamageKind::FIXED, self);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1004_skill_bonus_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1004, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1004, args,
                     "需要 [owner,target,回合数,附加点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     1004, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0, 1004, args, "需要 回合数>0 且 附加点数>0");
    for (auto st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION})
        register_window_from_now(ctx,st,owner,1004,rounds,{owner,opp,amount},effect_1004_round_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1244_random_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1244, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1244, args,
                     "需要 [owner,target,下限,上限,下降档下限,下降档上限]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    const int lo_drop = args.int_args[4];
    const int hi_drop = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     1244, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(lo >= 0 && hi >= lo && lo_drop >= 0 && hi_drop >= lo_drop, 1244, args,
                     "需要 0 ≤ 下限 ≤ 上限（两档各自成立）");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    bool foe_dropped = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            foe_dropped = true;
            break;
        }
    }
    const int lo_use = foe_dropped ? lo_drop : lo;
    const int hi_use = foe_dropped ? hi_drop : hi;
    const int amount = choose_skill_range(*ctx, 1244, 0, owner, opp, lo_use, hi_use, ChanceSingleton::SkipDraw);
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, opp, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(593, effect_593_percent_of_stat)
SKILL_EFFECT(455, effect_455_per_hp_lost)
SKILL_EFFECT(1004, effect_1004_skill_bonus_fixed)
SKILL_EFFECT(1244, effect_1244_random_fixed)
