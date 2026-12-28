 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../ade_3d4684ff_marks.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int k1206StorageBase = 990120600;    

 
inline int j7_pink_amount(BattleContext* ctx, int owner, int pct) {
    return max_hp_of(ctx, owner) * pct / 100;
}

}   

 
EffectResult effect_831_selfhp_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 831, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 831, args,
                     "831 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 831, args,
                     "需要 owner/target ∈ {0,1}");
    if (pct > 0 && g_core->deal_pink_damage && ctx->getPet(opp).hp > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, j7_pink_amount(ctx, owner, pct),
                                       DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_839_selfhp_pink_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 839, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 839, args,
                     "839 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 839, args,
                     "需要 owner/target ∈ {0,1}");
    const int amount = j7_pink_amount(ctx, owner, pct);
    if (amount <= 0 || !g_core->deal_pink_damage || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    if (g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, amount);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_852_selfhp_pink_heal_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 852, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 852, args,
                     "852 布局=[owner,target,pct,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 852, args,
                     "需要 owner/target ∈ {0,1}");
    if (pct <= 0 || !g_core->deal_pink_damage || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
     
    bool doubled = false;
    if (denom > 0) {
        doubled = 1LL * ctx->getPet(owner).hp * denom < max_hp_of(ctx, owner);
    }
     
     
    const int amount =
        max_hp_of(ctx, owner) * pct * (doubled ? 2 : 1) / 100;
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    if (g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, amount);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1206_growing_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1206, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1206, args,
                     "1206 布局=[owner,target,base,growth,cap]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int base = args.int_args[2];
    const int growth = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1206, args,
                     "需要 owner/target ∈ {0,1}");
    if (base <= 0 || !g_core->deal_pink_damage || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
     
    auto& counter=ctx->getPet(owner).on_stage_storage[k1206StorageBase];
    int uses=any_int_or(counter);
    int pct = base + growth * uses;
    if (cap > 0 && pct > cap) {
        pct = cap;
    }
    counter = uses + 1;
    (void)g_core->deal_pink_damage(ctx, opp, j7_pink_amount(ctx, owner, pct),
                                   DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1697_pink_or_true(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1697, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1697, args,
                     "1697 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1697, args,
                     "需要 owner/target ∈ {0,1}");
    if (pct <= 0 || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    const int amount = j7_pink_amount(ctx, owner, pct);
    if (ctx->is_immune(opp, ImmunityType::PINK_DAMAGE, ctx->currentState)) {
         
        if (g_core->deal_true_damage) {
            (void)g_core->deal_true_damage(ctx, opp, amount, owner);
        }
        return EffectResult::kOk;
    }
    if (g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult j7_pink_heal_mark_cond(BattleContext* ctx, const EffectArgs& args, int effect_id) {
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int amount = j7_pink_amount(ctx, owner, pct);
    if (amount <= 0 || !g_core->deal_pink_damage || ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    const auto mark = ctx->plugin_storage.find(4694010 + 6 * opp + ctx->on_stage[opp]);
    if ((effect_id == 1648 && fatal07::cracks(ctx->getPet(opp)) > 0) ||
        (effect_id == 1765 && mark != ctx->plugin_storage.end() && any_int_or(mark->second) > 0))
        (void)g_core->deal_true_damage(ctx, opp, amount, owner);
    else
        (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    if (g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, amount);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1648_pink_heal_crack(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1648, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1648, args,
                     "1648 布局=[owner,target,pct]");
    EFFECT_ARG_GUARD(args.int_args[0] >= 0 && args.int_args[0] <= 1 && args.int_args[1] >= 0
                         && args.int_args[1] <= 1,
                     1648, args, "需要 owner/target ∈ {0,1}");
    return j7_pink_heal_mark_cond(ctx, args, 1648);
}

 
EffectResult effect_1765_pink_heal_mark(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1765, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1765, args,
                     "1765 布局=[owner,target,pct]");
    EFFECT_ARG_GUARD(args.int_args[0] >= 0 && args.int_args[0] <= 1 && args.int_args[1] >= 0
                         && args.int_args[1] <= 1,
                     1765, args, "需要 owner/target ∈ {0,1}");
    return j7_pink_heal_mark_cond(ctx, args, 1765);
}

SKILL_EFFECT(831, effect_831_selfhp_pink);
SKILL_EFFECT(839, effect_839_selfhp_pink_heal);
SKILL_EFFECT(852, effect_852_selfhp_pink_heal_double);
SKILL_EFFECT(1206, effect_1206_growing_pink);
SKILL_EFFECT(1697, effect_1697_pink_or_true);
SKILL_EFFECT(1648, effect_1648_pink_heal_crack);
SKILL_EFFECT(1765, effect_1765_pink_heal_mark);
