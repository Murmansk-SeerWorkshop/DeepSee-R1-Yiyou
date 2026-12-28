 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

#include <any>
#include <cstdio>
#include <memory>
#include <vector>

namespace {

 
constexpr int kMarkSideKey = 990474511;
constexpr int kMarkSlotKey = 990474512;
constexpr int kHuntSoulKey = 990474501;
 
 
void mark_target(BattleContext* ctx, int self, int mark_side, int mark_slot) {
    auto& storage = ctx->getPet(self).soulmark_storage;
    if (storage.count(kMarkSlotKey) && any_int_or(storage.at(kMarkSlotKey),-1)==mark_slot
        && storage.count(kMarkSideKey) && any_int_or(storage.at(kMarkSideKey),-1)==mark_side)
        return;
    storage[kMarkSideKey] = mark_side;
    storage[kMarkSlotKey] = mark_slot;
    auto& prey=ctx->getPet(mark_side);
    const int before=max_hp_of(ctx,mark_side);
    const int after=g_core->reduce_max_hp_pct(ctx,mark_side,mark_slot,60,1);
    if (after>0 && after<before) {
        constexpr auto st=State::BATTLE_OLD_ROUND_END_1;
        Effect e(1850007+mark_slot,0,self,-1,
            EffectArgs(std::vector<int>{mark_side,mark_slot,before-after}),
            [](BattleContext* c,const EffectArgs& a) {
                g_core->raise_max_hp_flat(c,a.int_args[0],a.int_args[1],a.int_args[2]);
                return EffectResult::kOk;
            });
        auto once=std::make_unique<ContinuousEffect>(e,st,self,-1,ctx->roundCount);
        once->scope_=EffectScope::TEAM;
        once->source_id_=2275;
        once->once_=true;
        ctx->register_skill_effect(st,self,std::move(once));
    }
    prey.shield_bank_.erase_source(474501);
    prey.hood_bank_.erase_source(474502);
    prey.shield_bank_.add(ShieldBank::kSoulShieldPriority,prey.hp,474501,0);
    prey.hood_bank_.add(ShieldBank::kSoulShieldPriority,prey.hp,474502,0);
}

int hunt_soul_of(BattleContext* ctx, int self) {
    auto& storage = ctx->seerRobot[self].elfPets[ctx->on_stage[self]].soulmark_storage;
    auto it = storage.find(kHuntSoulKey);
    if (it == storage.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

void register_after_action_bridge(BattleContext* ctx, int owner, int effect_id,
                                  std::vector<int> ints, EffectFn fn) {
    const auto st = ctx->is_second_mover(owner) ? State::BATTLE_SECOND_AFTER_ACTION
                                               : State::BATTLE_FIRST_AFTER_ACTION;
    Effect e(effect_id,0,owner,0,EffectArgs(std::move(ints)),fn);
    auto ce=std::make_unique<ContinuousEffect>(e,st,owner,1,ctx->roundCount);
    ce->source_id_=effect_id;
    ce->once_=true;
    ctx->register_skill_effect(st,owner,std::move(ce));
}

 
EffectResult effect_2275_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    mark_target(ctx, self, opp, ctx->on_stage[opp]);
    return EffectResult::kOk;
}

EffectResult effect_2275_mark_on_undeath(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    register_after_action_bridge(ctx, self, 2275, {self, opp}, &effect_2275_bridge);
    return EffectResult::kOk;
}

 
EffectResult effect_2279_kill_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int bonus_per_stack = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || bonus_per_stack <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp > 0) {
        return EffectResult::kOk;    
    }
     
    auto& storage = ctx->seerRobot[self].elfPets[ctx->on_stage[self]].soulmark_storage;
    const auto sit = storage.find(kMarkSideKey);
    const auto lit = storage.find(kMarkSlotKey);
    if (sit == storage.end() || lit == storage.end()) {
        return EffectResult::kOk;    
    }
    const int* side_v = std::any_cast<int>(&sit->second);
    const int* slot_v = std::any_cast<int>(&lit->second);
    if (!side_v || !slot_v || *side_v != opp || *slot_v != ctx->on_stage[opp]) {
        return EffectResult::kOk;    
    }
     
    limited_skill::watch(ctx,self,2279,EventType::EVENT_ENTER_STAGE,WatcherScope::ON_STAGE,0,
        [self,opp,slot=ctx->on_stage[opp]](BattleContext* c,const BattleEvent& ev) {
            if (ev.actor!=opp) return false;
            if (c->prev_on_stage_slot[opp]==slot) mark_target(c,self,opp,c->on_stage[opp]);
            return true;
        });
     
    const int stacks = hunt_soul_of(ctx, self);
    if (stacks > 0) {
        ctx->grant_attack_boost(self, 2279,  1, bonus_per_stack * stacks);
    }
    return EffectResult::kOk;
}

EffectResult effect_2279_seal_mark_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int bonus = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    Effect e(2279, 0, self, 1, EffectArgs(std::vector<int>{self, opp, bonus}),
             &effect_2279_kill_probe);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OPPONENT_DEFEAT_STATUS,
                                                 self,  1, ctx->roundCount);
    ce->source_id_ = 2279;
    ctx->register_skill_effect(State::BATTLE_OPPONENT_DEFEAT_STATUS, self, std::move(ce));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2275, effect_2275_mark_on_undeath);
SKILL_EFFECT(2279, effect_2279_seal_mark_on_kill);
