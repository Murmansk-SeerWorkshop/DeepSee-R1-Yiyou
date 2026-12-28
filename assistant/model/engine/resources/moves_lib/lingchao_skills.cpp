 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../lingchao_layers.h"

#include "common.h"
#include "limited_skill.h"
#include "official_levels.h"

namespace {

 
 
constexpr int kLingchaoMarkId = 2193;

 
 
 
EffectResult effect_1164_reverse_or_clear(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_boost_reversal) {
        return EffectResult::kOk;
    }
    if (g_core->stat_boost_reversal(ctx, target) == StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
    if (g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts(ctx, target);
    }
    if (g_core->break_round_effects) {
        g_core->break_round_effects(ctx, target);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1686_first_move_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int extra = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
    int total = pct;
    if (ctx->getPet(target).hp > ctx->getPet(owner).hp) {
        total += extra;    
    }
    if (total > 0) {
        ctx->ws.damage_add_pct[owner] += total;
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1581_low_hp_target_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2] > 0 ? args.int_args[2] : 2;
    const int pct = (args.int_count >= 4) ? args.int_args[3] : 200;
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp * denom < max_hp_of(ctx, target)) {
        ctx->ws.damage_add_pct[owner] += pct;
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_933_next_attacks_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) return EffectResult::kOk;
    const int owner = args.int_args[0];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || counts <= 0 || ctx->getPet(1 - owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const int key = 990933001 + owner;
    ctx->plugin_storage[key] = counts;
    limited_skill::watch(ctx, owner, 933, EventType::EVENT_BEFORE_SKILL_HIT, WatcherScope::TEAM, 0,
        [owner](BattleContext* c, const BattleEvent&) {
            if (selected_skill_is_attack(c, owner)) c->ws.must_crit[owner] = true;
            return false;
        });
    limited_skill::watch(ctx, owner, 933, EventType::EVENT_SKILL_USED, WatcherScope::TEAM, 0,
        [owner, key](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner || ev.used_attribute) return false;
            const int left = any_int_or(c->plugin_storage[key]) - 1;
            if (left > 0) {
                c->plugin_storage[key] = left;
                return false;
            }
            c->plugin_storage.erase(key);
            limited_skill::cancel(c, owner, 933, EventType::EVENT_BEFORE_SKILL_HIT);
            return true;
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_452_attack_lifesteal(BattleContext* ctx,const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count>=3 && args.int_args[2]>0,452,args,"rounds");
    int s=args.int_args[0];
    limited_skill::during(ctx,s,452,EventType::EVENT_ATTACK_RESOLVED,args.int_args[2],
        [s](BattleContext* c,const BattleEvent& e){
            const auto& d=c->resolvedDamage;
            if(e.actor==s && d.attackerId==s && d.final>0)
                g_core->heal_amount(c,s,d.final);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_712_zero_stat_tick(BattleContext* ctx,const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count>=9,712,args,"rounds + six flags");
    int t=args.int_args[1];
    for(int i=0;i<6;++i){
        if(!args.int_args[3+i])continue;
        int stat=official_levels::slot[i],lv=ctx->ability_level(t,stat);
        if(lv>0)g_core->stat_change(ctx,t,stat,-lv);
    }
    return EffectResult::kOk;
}

EffectResult effect_712_zero_stat(BattleContext* ctx,const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count>=9,712,args,"rounds + six flags");
    int owner=args.int_args[0],rounds=args.int_args[2];
    int start=ctx->round_effect_start_round(owner,rounds,EffectWindowKind::InRounds);
    if(start==ctx->roundCount)effect_712_zero_stat_tick(ctx,args);
    Effect wrapper(712,0,owner,-1,EffectArgs(std::vector<int>(args.int_args,args.int_args+9)),
                   &effect_712_zero_stat_tick);
    auto ce=std::make_unique<ContinuousEffect>(wrapper,State::BATTLE_ROUND_START,owner,rounds,start);
    ce->source_id_ = 712;
    ce->scope_ = EffectScope::ON_STAGE;
    ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2106_add_mingqi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int self_slot = lingchao_find_slot(ctx, owner, kLingchaoMarkId);
    if (self_slot < 0) {
        return EffectResult::kOk;    
    }
    const int mingqi = lingchao_layers(ctx, owner, self_slot, kLingchaoMingqiKey);
    int new_mingqi = mingqi + 1;
    if (new_mingqi > kLingchaoLayerSum) {
        new_mingqi = kLingchaoLayerSum;
    }
    lingchao_set_layers(ctx, owner, self_slot, new_mingqi, kLingchaoLayerSum - new_mingqi);

    if (new_mingqi <= kLingchaoLayerSum - new_mingqi) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int amount = max_hp_of(ctx, owner) / denom;
    const int before = ctx->getPet(owner).hp;
    g_core->heal_amount(ctx, owner, amount);
    const int healed = ctx->getPet(owner).hp - before;    
    if (healed > 0) {
        g_core->deal_pink_damage(ctx, target, healed, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2107_add_hunluo(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int points = args.int_args[2] > 0 ? args.int_args[2] : 200;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int self_slot = lingchao_find_slot(ctx, owner, kLingchaoMarkId);
    if (self_slot < 0) {
        return EffectResult::kOk;
    }
    const int hunluo = lingchao_layers(ctx, owner, self_slot, kLingchaoHunluoKey);
    int new_hunluo = hunluo + 1;
    if (new_hunluo > kLingchaoLayerSum) {
        new_hunluo = kLingchaoLayerSum;
    }
    lingchao_set_layers(ctx, owner, self_slot, kLingchaoLayerSum - new_hunluo, new_hunluo);

    if (new_hunluo <= kLingchaoLayerSum - new_hunluo) {
        return EffectResult::kOk;    
    }
    if (!g_core) {
        return EffectResult::kOk;
    }
    int vanished = 0;
    if (g_core->vanish_spirit) {
        for (int slot = 0; slot < 6; ++slot) {
            if (slot == ctx->on_stage[target]) {
                continue;    
            }
            const ElfPet& pet = ctx->seerRobot[target].elfPets[slot];
            if (pet.hp <= 0 && !ctx->is_vanished(target, slot)
                && g_core->vanish_spirit(ctx, target, slot, owner) == VanishResult::VANISHED) {
                ++vanished;
            }
        }
    }
    if (vanished == 0 && g_core->deal_attribute_damage) {
         
        const int cycle_elem[2] = {224, 0};   
        g_core->deal_attribute_damage(ctx, target, points, cycle_elem, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1952_ignore_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    bool had_boost = false;
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {
        if (ctx->ability_level(target, stat) > 0) {
            had_boost = true;
            break;
        }
    }
    if (!had_boost) {
        return EffectResult::kOk;    
    }
    ctx->ws.boost_pierced[target] = true;
    if (g_core->apply_anomaly && is_valid_abnormal_status_id(anomaly)
        && roll_skill_percent(*ctx, 1952, 0, owner, target, pct)) {
         
        const auto phase = ctx->is_second_mover(owner) ? State::BATTLE_SECOND_SKILL_EFFECT
                                                       : State::BATTLE_FIRST_SKILL_EFFECT;
        Effect effect(1952, 0, owner, 0, EffectArgs(std::vector<int>{owner,target,anomaly}),
            [](BattleContext* c, const EffectArgs& a) {
                g_core->apply_anomaly(c, a.int_args[1], a.int_args[2], random_anomaly_duration(), a.int_args[0]);
                return EffectResult::kOk;
            });
        auto pending = std::make_unique<ContinuousEffect>(effect, phase, owner, 1, ctx->roundCount);
        pending->once_ = true;
        ctx->register_skill_effect(phase, owner, std::move(pending));
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2079_priority_vs_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).shield_bank_.total() <= 0) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += 1;
    ctx->ws.ignore_shield[owner] = true;
    return EffectResult::kOk;
}

}   

 
 

    SKILL_EFFECT(1164, effect_1164_reverse_or_clear);         
    SKILL_EFFECT(1686, effect_1686_first_move_boost);         
    SKILL_EFFECT(1581, effect_1581_low_hp_target_boost);      
    SKILL_EFFECT(452, effect_452_attack_lifesteal);           
    SKILL_EFFECT(933, effect_933_next_attacks_crit);          
    SKILL_EFFECT(712, effect_712_zero_stat);                  
    SKILL_EFFECT(2106, effect_2106_add_mingqi);               
    SKILL_EFFECT(2107, effect_2107_add_hunluo);               
    SKILL_EFFECT(1952, effect_1952_ignore_boosts);            
    SKILL_EFFECT(2079, effect_2079_priority_vs_shield);       
