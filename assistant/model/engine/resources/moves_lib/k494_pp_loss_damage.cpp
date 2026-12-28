 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <limits>
#include <numerical-calculation/calculation.h>

namespace {

long long current_pp_loss(const ElfPet& pet) {
    long long lost = 0;
    for (const auto& skill : pet.skills) {
        if (skill.id <= 0 || skill.maxPP <= 0 || skill.pp < 0) {
            continue;
        }
        lost += std::max(0, skill.maxPP - skill.pp);
    }
    return lost;
}

EffectResult effect_2024_current_pp_loss_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2024, args, "需要ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2024, args,
                     "2024布局=[owner,target,倍数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int multiplier = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner < 2 && target >= 0 && target < 2 && owner != target,
                     2024, args, "需要不同的双方");
    EFFECT_ARG_GUARD(multiplier >= 0 && multiplier <= std::numeric_limits<int>::max() / 100,
                     2024, args, "倍数非负且可转为安全百分比乘区");
    if (multiplier == 0 || ctx->getPet(owner).hp <= 0 || ctx->getPet(target).hp <= 0
        || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const long long lost = current_pp_loss(ctx->getPet(owner))
                         + current_pp_loss(ctx->getPet(target));
    EFFECT_ARG_GUARD(lost <= std::numeric_limits<int>::max(), 2024, args, "PP缺额总和超int");
    const int amount = checked_pct_mul(static_cast<int>(lost), multiplier * 100 - 100,
                                       "2024 PP缺额倍率");
    if (amount > 0) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2024, effect_2024_current_pp_loss_damage)
