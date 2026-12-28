 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <vector>

namespace {

constexpr int kReduceHalfPct = 50;    

 
 
int e4_selected_skill_index(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return -1;
    }
    if (ctx->roundChoice[side][0] != 1  ) {
        return -1;
    }
    const int idx = ctx->roundChoice[side][1];
    const int count = static_cast<int>(
        ctx->seerRobot[side].elfPets[ctx->on_stage[side]].skills.size());
    return (idx >= 0 && idx < count) ? idx : -1;
}

 
 
EffectResult e4_category_reduce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int category = args.int_args[3];
    const int pct = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (category == 0 || category == 1) {
        const int idx = e4_selected_skill_index(ctx, opp);
        if (idx < 0) {
            return EffectResult::kOk;    
        }
        const SkillType type = ctx->getPet(opp).skills[static_cast<std::size_t>(idx)].type;
        const bool physical = (type == SkillType::Physical);
        if ((category == 0) != physical) {
            return EffectResult::kOk;    
        }
    }
    int(&slots)[2][4] = ctx->ws.damage_reduce_mul;
    for (int i = 0; i < 4; ++i) {
        if (slots[owner][i] == 0) {
            slots[owner][i] = pct;
            break;
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult e4_attack_reduce_half(BattleContext* ctx, const EffectArgs& args,
                                   int effect_id, int category) {
    EFFECT_ARG_GUARD(ctx != nullptr, effect_id, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, effect_id, args, "需要 [owner,占位,rounds]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, effect_id, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, effect_id, args, "rounds 应为正");
     
    if (!ctx->is_second_mover(owner)) {
        e4_category_reduce_tick(ctx, EffectArgs(std::vector<int>{
            owner, 1 - owner, rounds, category, kReduceHalfPct}));
    }
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, effect_id, rounds,
                          {owner, 1 - owner, rounds, category, kReduceHalfPct},
                          &e4_category_reduce_tick);
    return EffectResult::kOk;
}

EffectResult effect_50_physical_reduce_half(BattleContext* ctx, const EffectArgs& args) {
    return e4_attack_reduce_half(ctx, args, 50,  0);
}

EffectResult effect_44_special_reduce_half(BattleContext* ctx, const EffectArgs& args) {
    return e4_attack_reduce_half(ctx, args, 44,  1);
}

 
 
 
EffectResult effect_127_prob_reduce_half(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 127, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 127, args, "需要 [owner,占位,prob,rounds]");
    const int owner = args.int_args[0];
    const int prob = args.int_args[2];
    const int rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 127, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 127, args, "rounds 应为正");
    if (!roll_skill_percent(*ctx, 127, 0, owner, owner, prob)) {
        return EffectResult::kOk;    
    }
    if (!ctx->is_second_mover(owner)) {
        e4_category_reduce_tick(ctx, EffectArgs(std::vector<int>{
            owner, 1 - owner, rounds,  2, kReduceHalfPct}));
    }
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 127, rounds,
                          {owner, 1 - owner, rounds,  2, kReduceHalfPct},
                          &e4_category_reduce_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult e4_threshold_immune_window(BattleContext* ctx, const EffectArgs& args,
                                        int effect_id, bool below) {
    EFFECT_ARG_GUARD(ctx != nullptr, effect_id, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, effect_id, args, "需要 [owner,占位,rounds,threshold]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, effect_id, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, effect_id, args, "rounds 应为正");
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;

    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self, threshold, below, start, expire](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self) {
                return;    
            }
            if (!d.isRed || d.isDirect || d.final <= 0) {
                return;    
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            const bool qualify = below ? (d.final < threshold) : (d.final > threshold);
            if (!qualify) {
                return;    
            }
             
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
        });
    return EffectResult::kOk;
}

EffectResult effect_576_immune_below(BattleContext* ctx, const EffectArgs& args) {
    return e4_threshold_immune_window(ctx, args, 576,  true);
}

EffectResult effect_741_immune_above(BattleContext* ctx, const EffectArgs& args) {
    return e4_threshold_immune_window(ctx, args, 741,  false);
}

}   

SKILL_EFFECT(44, effect_44_special_reduce_half);
SKILL_EFFECT(50, effect_50_physical_reduce_half);
SKILL_EFFECT(127, effect_127_prob_reduce_half);
SKILL_EFFECT(576, effect_576_immune_below);
SKILL_EFFECT(741, effect_741_immune_above);
