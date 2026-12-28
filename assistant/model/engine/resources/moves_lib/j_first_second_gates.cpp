 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool has_any_stat_drop(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1247_first_heal_block(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1247, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1247, args,
                     "1247 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1247,
                     args, "需要 owner/target ∈ {0,1}");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_immunity(opp, ImmunityType::HEAL_BLOCK, coverage_all(),  0,
                         1,  1247,
                         false, EffectScope::ON_STAGE,
                         0,  1247);
    return EffectResult::kOk;
}

 
 
EffectResult effect_969_second_flat_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 969, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 969, args,
                     "969 布局=[owner,target,点数]");
    const int self = args.int_args[0];
    const int reduce = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     969, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(reduce > 0, 969, args, "需要 点数 > 0");
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    using Win = std::pair<int, int>;    
    const int key = 969000 + self;
    const int start = ctx->round_effect_start_round(self,  1,
                                                    EffectWindowKind::NextRounds);
    auto win = std::make_shared<Win>(start, start + 1);
    if (ctx->plugin_storage.count(key)) {
        *std::any_cast<std::shared_ptr<Win>>(ctx->plugin_storage[key]) = *win;
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[key] = win;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, self, DamageEffectCategory::MITIGATE,
        [self, reduce, win](BattleContext* c, int owner) {
            if (!c || owner != self) {
                return;
            }
            const int rc = c->roundCount;
            if (rc < win->first || rc >= win->second) {
                return;    
            }
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.defenderId != self || !damage.isRed || damage.final <= 0) {
                return;    
            }
            damage.final = std::max(0, damage.final - reduce);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1439_drop_cond_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1439, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1439, args,
                     "1439 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1439, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 1439, args, "需要 pct > 0");
    if (has_any_stat_drop(ctx, target)) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1616_counter_force_involve(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1616, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1616, args,
                     "1616 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1616, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->restraint_multiplier) {
        return EffectResult::kOk;
    }
     
    const int idx = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (idx < 0 || idx >= static_cast<int>(skills.size())) {
        return EffectResult::kOk;
    }
    const int* atk_elem = skills[static_cast<std::size_t>(idx)].element;
    if (g_core->restraint_multiplier(atk_elem, ctx->ws.view_elementalAttributes[target]) > 1.0) {
        ctx->ws.force_involve[owner] = true;    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1247, effect_1247_first_heal_block)
SKILL_EFFECT(969, effect_969_second_flat_reduce)
SKILL_EFFECT(1439, effect_1439_drop_cond_amp)
SKILL_EFFECT(1616, effect_1616_counter_force_involve)
