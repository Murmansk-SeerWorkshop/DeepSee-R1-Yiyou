 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult j258_659_tick(BattleContext* ctx, const EffectArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    const int opp = a.int_args[1];
    const int cat = a.int_args[2];
    const int heal = a.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
    if (heal <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
     
    if (ctx->skill_use_seq[opp] <= ctx->ws.skill_use_seq_round_start[opp]) {
        return EffectResult::kOk;
    }
     
    int used_cat = -1;
    switch (ctx->ws.skill_type_view[opp]) {
        case static_cast<int>(SkillType::Physical):
            used_cat = 1;
            break;
        case static_cast<int>(SkillType::Special):
            used_cat = 2;
            break;
        case static_cast<int>(SkillType::Attribute):
            used_cat = 4;
            break;
        default:
            return EffectResult::kOk;
    }
    if (used_cat != cat) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, owner, heal);
    return EffectResult::kOk;
}

 
 
EffectResult effect_659_opponent_category_heal_window(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 659, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 659, args,
                     "659 布局=[owner,target,回合,cat,点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int cat = args.int_args[3];
    const int heal = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     659, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 659, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(cat == 1 || cat == 2 || cat == 4, 659, args,
                     "cat 须为 moves.category 码 1/2/4");
    EFFECT_ARG_GUARD(heal > 0, 659, args, "需要 恢复点数 > 0");
     
    Effect e(659, 0, owner, rounds, EffectArgs(std::vector<int>{owner, opp, cat, heal}), &j258_659_tick);
    constexpr auto st = State::BATTLE_ROUND_END;
    auto ce = std::make_unique<ContinuousEffect>(e, st, owner, rounds, ctx->roundCount);
    ce->source_id_ = 659;
    ctx->register_skill_effect(st, owner, std::move(ce));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(659, effect_659_opponent_category_heal_window)
