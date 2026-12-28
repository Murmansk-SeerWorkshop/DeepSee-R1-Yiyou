 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include "../gaia_wudao_runtime.h"
#include "ade_fa7053b3_heal.h"
#include "round_guard.h"

#include <memory>

namespace {

 
 
 
 
constexpr int kWatcher2300 = kGaiaW2300HandleKey;    

 
 
inline int j11_stor(const BattleContext* ctx, int side, int key) {
    return gaia_pet_int(ctx, side, key);
}

inline int j11_stance(const BattleContext* ctx, int side) {
    return gaia_stance(ctx, side);
}

 
 
 
void j11_ensure_accounting(BattleContext* ctx, int self) {
    if (!ctx || j11_stor(ctx, self, kGaiaArmedKey) != 0) {
        return;
    }
    gaia_pet_set(ctx, self, kGaiaArmedKey, 1);
    auto pending = std::make_shared<int>(0);
     
     
    ctx->register_damage_effect(
        DamagePhase::CAP, self, DamageEffectCategory::AMP,
        [self, pending](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            *pending = (d.defenderId == self && d.isRed && !d.skip_routine_block
                        && d.final > 0)
                           ? d.final
                           : 0;
        });
     
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::AMP,
        [self, pending](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId == self && d.isRed && !d.skip_routine_block && *pending > 0
                && d.final <= 0 && j11_stance(c, self) == 0) {
                gaia_pet_set(c, self, kGaiaAccountKey,
                             j11_stor(c, self, kGaiaAccountKey) + *pending);   
            }
            *pending = 0;
        });
}

 
 
 
 
 
 
 
EffectResult effect_2294_evolve(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2294, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2294, args,
                     "2294 布局=[owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 2294, args, "需要 owner ∈ {0,1}");
    j11_ensure_accounting(ctx, self);
    (void)gaia_wudao_evolve(ctx, self,
                            g_core ? g_core->stat_change : nullptr,
                            g_core ? g_core->pp_restore : nullptr);
    return EffectResult::kOk;
}

 
EffectResult effect_2292_invert_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2292, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2292, args,
                     "2292 布局=[owner,target,上限%]");
    const int self = args.int_args[0];
    const int opp = 1 - self;
    const int cap_pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && cap_pct > 0, 2292, args, "需要 上限%>0");
    j11_ensure_accounting(ctx, self);
     
     
     
     
    gaia_pet_set(ctx, self, kGaiaStanceKey, 1);
    {
        const int way_now = gaia_way(ctx, self);
        const int rev[4] = {0, 2, 1, 0};
        int mapped = 0;
        for (int i = 0; i < 4; ++i) {
            if (rev[i] == way_now) {
                mapped = i;
                break;
            }
        }
        gaia_pet_set(ctx, self, kGaiaTrajPosKey, mapped);
    }
    const int account = j11_stor(ctx, self, kGaiaAccountKey);
    gaia_pet_set(ctx, self, kGaiaAccountKey, 0);    
    if (account <= 0 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int cap = max_hp_of(ctx, self) * cap_pct / 100;
    const int reflect = account < cap ? account : cap;
    if (reflect > 0) {
        (void)g_core->fixed_damage(ctx, opp, reflect);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2293_reset(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2293, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2293, args,
                     "2293 布局=[owner,target,次数]");
    const int self = args.int_args[0];
    const int times = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && times > 0, 2293, args, "需要 次数>0");
    j11_ensure_accounting(ctx, self);
     
     
    gaia_pet_set(ctx, self, kGaiaStanceKey, 0);
    gaia_pet_set(ctx, self, kGaiaTrajPosKey, gaia_way(ctx, self));
    gaia_pet_set(ctx, self, kGaiaEvolveKey, times);
    return EffectResult::kOk;
}

 
EffectResult effect_2291_stance_conditional(BattleContext* ctx, const EffectArgs& args) {
    if (args.int_count == 1) return EffectResult::kOk;  
    EFFECT_ARG_GUARD(ctx != nullptr, 2291, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2291, args,
                     "2291 布局=[owner,target,正转回合,逆转回合,逆转减伤%]");
    const int self = args.int_args[0];
    const int opp = 1 - self;
    const int rounds_forward = args.int_args[2];
    const int rounds_reverse = args.int_args[3];
    const int pct_reverse = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 2291, args, "需要 owner ∈ {0,1}");
    j11_ensure_accounting(ctx, self);
    if (j11_stance(ctx, self) == 0) {
         
        skill_heal::block(ctx, self, 2291, rounds_forward, 0);
        return EffectResult::kOk;
    }
    return round_guard::apply<2291>(ctx, EffectArgs(std::vector<int>{self, opp, rounds_reverse, pct_reverse}),
                                    &effect_2291_stance_conditional);
}

 
 
 
 
 
EffectResult effect_2298_cond_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2298, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2298, args,
                     "2298 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 2298, args, "需要 owner ∈ {0,1}");
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[self][i] > 0) {
            return EffectResult::kOk;    
        }
    }
    ctx->ws.preemptive_level[self] += 2;
    return EffectResult::kOk;
}

 
EffectResult effect_779_cond_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 779, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 779, args,
                     "779 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = 1 - self;
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 779, args, "需要 owner ∈ {0,1}");
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            ctx->ws.preemptive_level[self] += 2;    
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2300_limited_punish(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2300, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2300, args,
                     "2300 布局=[owner,target,概率,异常码]");
    const int self = args.int_args[0];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 2300, args, "需要 owner ∈ {0,1}");
     
     
    const int round = ctx->roundCount;
    ctx->register_damage_effect(DamagePhase::REDUCE_END, self, DamageEffectCategory::AMP,
        [self, round](BattleContext* b, int) {
            const auto& d = b->resolvedDamage;
            if (b->roundCount == round && d.attackerId == self && d.isRed)
                gaia_pet_set(b, self, kWatcher2300, d.final);
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    ctx->register_damage_effect(DamagePhase::BLOCK, self, DamageEffectCategory::AMP,
        [self, round, chance, anomaly](BattleContext* b, int) {
            const auto& d = b->resolvedDamage;
            if (b->roundCount != round || d.attackerId != self || !d.isRed) return;
            const int before = gaia_pet_int(b, self, kWatcher2300);
            gaia_pet_set(b, self, kWatcher2300, 0);
            if (d.final > 0 && d.final < before)
                g_core->apply_anomaly_checked(b, 1-self, anomaly, random_anomaly_duration(),
                                              self, chance, ChanceSource::Skill);
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

 
EffectResult effect_2301_attack_immune_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2301, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2301, args,
                     "2301 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 2301, args, "需要 回合>0");
    j11_ensure_accounting(ctx, self);
     
    g_core->seal_skill(ctx, self, 1 - self, 2301, false, true, 0, rounds,
                       true, -1, EffectScope::ON_STAGE, false, 100, false);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
 
 
 
EffectResult j2575_lock_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[0];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ctx->suppress_extra_action(target);
    return EffectResult::kOk;
}

EffectResult effect_2575_wudao_purge_weakness(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2575, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2575, args,
                     "2575 布局=[owner,target,衰弱回合,锁行动回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int weak_rounds = args.int_args[2];
    const int lock_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2575, args, "需要 owner/target ∈ {0,1} 且异侧");
     
    if(!gaia_side_has_wudao(ctx,self))return EffectResult::kOk;
    {
        bool had=gaia_side_has_wudao(ctx,opp);
        gaia_pet_set(ctx,opp,kGaiaActiveKey,0);
        gaia_pet_set(ctx,opp,kGaiaShengKey,0);
        gaia_side_set(ctx,opp,kGaiaBuWuKey,0);
        auto r=g_core->apply_anomaly(ctx,opp,int(AbnormalStatusId::Weakness),weak_rounds,self);
        if(had&&anomaly_triggered(r))return EffectResult::kOk;
    }
    int n=lock_rounds;
    if(acting_side_is_first(ctx)&&n>0){ctx->suppress_extra_action(opp);--n;}
    if(n>0)register_next_rounds_effect(ctx,State::BATTLE_ROUND_START,opp,2575,n,{opp},j2575_lock_tick);
    return EffectResult::kOk;
}

 
EffectResult j2574_shield_tick(BattleContext* c,const EffectArgs&){
    for(int s:{0,1})gaia_side_set(c,s,kGaiaShield2574Key,c->roundCount+1);
    return EffectResult::kOk;
}
EffectResult effect_2574_bench_target_shield(BattleContext* ctx,const EffectArgs& args){
    EFFECT_ARG_GUARD(args.int_args && args.int_count>=3,2574,args,"owner,target,回合");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 2574, args, "需要 回合>0");
    auto start=ctx->round_effect_start_round(self,rounds);
    if(start==ctx->roundCount)j2574_shield_tick(ctx,args);
    Effect e(2574,0,self,rounds,EffectArgs(std::vector<int>{self}),j2574_shield_tick);
    auto window=std::make_unique<ContinuousEffect>(e,State::BATTLE_ROUND_START,self,rounds,start);
    window->scope_=EffectScope::TEAM;
    window->source_id_=2574;
    ctx->register_skill_effect(State::BATTLE_ROUND_START,self,std::move(window));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2294, effect_2294_evolve)
SKILL_EFFECT(2292, effect_2292_invert_reflect)
SKILL_EFFECT(2293, effect_2293_reset)
SKILL_EFFECT(2291, effect_2291_stance_conditional)
SKILL_EFFECT(2298, effect_2298_cond_priority)
SKILL_EFFECT(779, effect_779_cond_priority)
SKILL_EFFECT(2300, effect_2300_limited_punish)
SKILL_EFFECT(2301, effect_2301_attack_immune_window)
SKILL_EFFECT(2574, effect_2574_bench_target_shield)
SKILL_EFFECT(2575, effect_2575_wudao_purge_weakness)
