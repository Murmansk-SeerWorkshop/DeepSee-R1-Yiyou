 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

#include <primitives/battle_primitives.h>

namespace {

 
int j116_semantic_to_engine(int semantic) {
    switch (semantic) {
        case 0: return 0;    
        case 1: return 2;    
        case 2: return 1;    
        case 3: return 3;    
        case 4: return 4;    
        case 5: return 5;    
        default: return -1;
    }
}

 
 
EffectResult effect_1068_lethal_residue_next_rounds(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1068, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1068, args,
                     "1068 布局=[owner,target,回合数,残留点数]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int residue = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1068, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && residue > 0, 1068, args, "需要 回合数>0 且 残留>0");
    if (!g_core || !g_core->register_death_interceptor) {
        return EffectResult::kOk;
    }
     
     
    const int start = ctx->roundCount + 1;
    const int expire = start + rounds;
    const int slot = ctx->on_stage[self];    
    DeathInterceptor ic;
    ic.source_effect_id = 1068;
    ic.owner = self;
    ic.sees_hp_consume = false;    
    ic.fn = [self, slot, start, expire, residue](BattleContext* c, int side, int die_slot,
                                                 int actor, DefeatCause cause) -> bool {
        (void)actor;    
        if (!c || side != self || die_slot != slot) {
            return false;
        }
        if (cause != DefeatCause::DAMAGE) {
            return false;    
        }
        if (c->roundCount < start || c->roundCount >= expire) {
            return false;    
        }
        c->seerRobot[side].elfPets[slot].hp = residue;    
        return true;
    };
    g_core->register_death_interceptor(ctx, ic);
    return EffectResult::kOk;
}

 
 
void j116_1259_roll_round(BattleContext* ctx, int owner, int opp, int chance,
                          const int (&drops)[6]) {
    if (!ctx || owner < 0 || owner > 1 || opp < 0 || opp > 1 || chance <= 0) {
        return;
    }
    if (roll_skill_percent(*ctx, 1259, 0, owner, owner, chance)) {
        ctx->rule_center_.grant_immune(
            owner, static_cast<int>(ImmunityType::DAMAGE), ~0ULL,  0,
             1, ctx->roundCount,  0,  false,
            EffectScope::ON_STAGE,  -1,  0,
             1259);
        return;
    }
    if (!g_core || !g_core->stat_drop) {
        return;
    }
    for (int i = 0; i < 6; ++i) {
        if (drops[i] != 0) {    
            (void)g_core->stat_drop(ctx, opp, j116_semantic_to_engine(i), -drops[i], owner);
        }
    }
}

 
EffectResult j116_1259_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8) {
        return EffectResult::kOk;
    }
    const int drops[6] = {args.int_args[4], args.int_args[5], args.int_args[6],
                          args.int_args[7], args.int_args[8], args.int_args[9]};
    j116_1259_roll_round(ctx, args.int_args[0], args.int_args[1], args.int_args[3], drops);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1259_chance_immune_or_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1259, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 10, 1259, args,
                     "1259 布局=[owner,target,回合,概率,语义序六槽×6]（int_count>=10）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1259, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0, 1259, args, "需要 回合/概率 > 0");
    const int drops[6] = {args.int_args[4], args.int_args[5], args.int_args[6],
                          args.int_args[7], args.int_args[8], args.int_args[9]};
     
    j116_1259_roll_round(ctx, owner, opp, chance, drops);
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1259, rounds - 1,
                                    {owner, opp, 0, chance, drops[0], drops[1], drops[2],
                                     drops[3], drops[4], drops[5]},
                                    &j116_1259_round_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_874_low_damage_immune_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 874, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 874, args,
                     "874 布局=[owner,target,回合数,阈值]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 874, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0, 874, args, "需要 回合数>0 且 阈值>0");
     
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, start, expire, threshold](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || d.attackerId < 0 || d.attackerId > 1) {
                return;    
            }
            if (!d.isRed || d.final <= 0) {
                return;    
            }
            if (d.final < threshold) {
                d.final = 0;    
            }
        });
    return EffectResult::kOk;
}

 
EffectResult j116_62_judge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->force_hp_to_zero) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int slot = args.int_args[2];
    const int last_round = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || ctx->roundCount != last_round) {
        return EffectResult::kOk;    
    }
     
    if (slot != ctx->on_stage[owner]) {
        return EffectResult::kOk;
    }
    if (ctx->seerRobot[owner].elfPets[slot].hp <= 0) {
        return EffectResult::kOk;    
    }
    const int opp_slot = ctx->on_stage[opp];
    if (ctx->seerRobot[opp].elfPets[opp_slot].hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->force_hp_to_zero(ctx, opp, owner);    
    return EffectResult::kOk;
}

 
 
EffectResult effect_62_defeat_promise_kill(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 62, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 62, args,
                     "62 布局=[owner,target,回合数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 62,
                     args, "需要 owner/target ∈ {0,1} 且对立");
    EFFECT_ARG_GUARD(rounds > 0, 62, args, "需要 回合数 > 0");
     
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 62, rounds,
                          {owner, opp, ctx->on_stage[owner], start + rounds - 1},
                          &j116_62_judge_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1068, effect_1068_lethal_residue_next_rounds);
SKILL_EFFECT(1259, effect_1259_chance_immune_or_drop);
SKILL_EFFECT(874, effect_874_low_damage_immune_window);
SKILL_EFFECT(62, effect_62_defeat_promise_kill);
