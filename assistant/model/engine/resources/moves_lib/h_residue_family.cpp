 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

#include <primitives/battle_primitives.h>

namespace {

 
 
EffectResult effect_506_lethal_residue_next_round(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 506, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 506, args,
                     "506 布局=[owner,target,残留点数]（int_count>=3）");
    const int self = args.int_args[0];
    const int residue = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 506, args, "owner 越界");
    EFFECT_ARG_GUARD(residue > 0, 506, args, "需要 残留点数 > 0");
    if (!g_core || !g_core->register_death_interceptor) {
        return EffectResult::kOk;
    }
     
    const int start = ctx->roundCount + 1;
    const int expire = start + 1;
    const int slot = ctx->on_stage[self];    
    DeathInterceptor ic;
    ic.source_effect_id = 506;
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
        if (c->roundCount != start) {
            return false;    
        }
        c->seerRobot[side].elfPets[slot].hp = residue;    
        return true;
    };
    g_core->register_death_interceptor(ctx, ic);
    return EffectResult::kOk;
}

 
 
EffectResult effect_508_next_hit_flat_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 508, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 508, args,
                     "508 布局=[owner,target,减免点数]（int_count>=3）");
    const int self = args.int_args[0];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 508, args, "owner 越界");
    EFFECT_ARG_GUARD(amount > 0, 508, args, "需要 减免点数 > 0");
     
    auto consumed = std::make_shared<bool>(false);
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, self, DamageEffectCategory::MITIGATE,
        [self, amount, consumed](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self || *consumed) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;
            }
            *consumed = true;    
            d.final = std::max(0, d.final - amount);    
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_135_damage_floor(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 135, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 135, args,
                     "135 布局=[owner,target,下限点数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int floor_value = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 135, args, "owner 越界");
    EFFECT_ARG_GUARD(floor_value > 0, 135, args, "需要 下限点数 > 0");
    ctx->ws.damage_floor[owner] = floor_value;    
    return EffectResult::kOk;
}

 
 
EffectResult effect_545_high_damage_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 545, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 545, args,
                     "545 布局=[owner,target,回合数,阈值,官方异常码]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 545, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0, 545, args, "需要 回合数>0 且 阈值>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 545, args, "官方异常码越界");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, start, rounds,  false,
        [self, opp, threshold, anomaly, start, epoch = ctx->round_effect_valid_id[self]](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->roundCount < start || c->round_effect_valid_id[self] != epoch || ev.target != self || ev.amount <= threshold) {
                return;    
            }
            if (!g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            (void)g_core->apply_anomaly_checked(c, opp, anomaly, random_anomaly_duration(),
                                                self,  100, ChanceSource::Skill);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self], 545);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(506, effect_506_lethal_residue_next_round);
SKILL_EFFECT(508, effect_508_next_hit_flat_reduce);
SKILL_EFFECT(135, effect_135_damage_floor);
SKILL_EFFECT(545, effect_545_high_damage_anomaly_window);
