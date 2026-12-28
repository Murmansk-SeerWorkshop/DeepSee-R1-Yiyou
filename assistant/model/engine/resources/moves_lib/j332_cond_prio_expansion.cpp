 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include "../wuji_shengwu_runtime.h"

namespace {

 
constexpr int k2436ChainArmed = 1024360000;    
constexpr int k2436SnapPrio   = 1024360001;    
constexpr int k2436SnapPetId  = 1024360002;    
constexpr int k2436SnapRound  = 1024360003;    
constexpr int k2436BonusAudit = 1024360004;    

 
constexpr int k2345Audit = 1023450001;    
constexpr int k2346Audit = 1023460100;    
constexpr int k2347Audit = 1023470001;    

 
 
constexpr int kMove2345Carrier = 38086;    
constexpr int kMove2346Carrier = 29149;    
constexpr int kMove2347Carrier = 29150;    

 
int j332_wuji_layers(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const int slot = ctx->find_pet_with_soulmark(side, kWujiMarkId);
    if (slot < 0) {
        return 0;    
    }
    const auto& pet = ctx->seerRobot[side].elfPets[slot];
    const auto it = pet.soulmark_storage.find(kWujiYaoltKey);
    return it == pet.soulmark_storage.end() ? 0 : any_int_or(it->second, 0);
}

int j332_audit(const BattleContext* ctx, int key) {
    if (!ctx) {
        return -999;
    }
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return -999;
    }
    return any_int_or(it->second, -999);
}

 
 
EffectResult j332_2436_round_end_snapshot(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int side = args.int_args[0];
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    if (j332_audit(ctx, k2436SnapRound + side) == ctx->roundCount) {
        return EffectResult::kOk;    
    }
    const int slot = ctx->on_stage[side];
    ctx->plugin_storage[k2436SnapPrio + side] = ctx->ws.preemptive_level[side];
    ctx->plugin_storage[k2436SnapPetId + side] =
        ctx->seerRobot[side].elfPets[slot].id;
    ctx->plugin_storage[k2436SnapRound + side] = ctx->roundCount;
    return EffectResult::kOk;
}

 
void j332_arm_snapshot_chain(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    if (ctx->plugin_storage.count(k2436ChainArmed + side)) {
        return;
    }
    ctx->plugin_storage[k2436ChainArmed + side] = 1;
    const EffectArgs chain_args(std::vector<int>{side});
    Effect wrapper(2436, 0, side,  -1, chain_args,
                   &j332_2436_round_end_snapshot);
    auto ce = std::make_unique<ContinuousEffect>(
        wrapper, State::BATTLE_ROUND_END, side,  -1, ctx->roundCount);
    ce->scope_ = EffectScope::TEAM;    
    ctx->register_skill_effect(State::BATTLE_ROUND_END, side, std::move(ce));
}

 
void arm_2436(BattleContext* c, int side, int, int) {
    j332_arm_snapshot_chain(c,side);
}
CARRY_EFFECT(2436,arm_2436)
}   

 
 
EffectResult effect_2436_last_round_prio_bonus(BattleContext* ctx,
                                               const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2436, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2436, args,
                     "2436 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2436, args, "需要 owner/target ∈ {0,1} 且互异");
    (void)opp;
    j332_arm_snapshot_chain(ctx, self);    
     
     
    const int snap_round = j332_audit(ctx, k2436SnapRound + self);
    const int snap_pet = j332_audit(ctx, k2436SnapPetId + self);
    const int cur_pet = ctx->seerRobot[self].elfPets[ctx->on_stage[self]].id;
    if (snap_round < 0 || snap_round != ctx->roundCount - 1 || snap_pet != cur_pet) {
        return EffectResult::kOk;    
    }
    const int prio = j332_audit(ctx, k2436SnapPrio + self);
    const int bonus = std::min(3, std::max(0, prio));
    if (bonus <= 0) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += bonus;
    ctx->plugin_storage[k2436BonusAudit + self] = bonus;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2345_wuji_cond_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2345, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2345, args,
                     "2345 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2345, args, "需要 owner/target ∈ {0,1} 且互异");
    (void)opp;
    if (j332_wuji_layers(ctx, self) < 3) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += 1;
    ctx->plugin_storage[k2345Audit + self] = 1;
    return EffectResult::kOk;
}

 
 
EffectResult effect_2346_wuji_cond_dispel(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2346, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2346, args,
                     "2346 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2346, args, "需要 owner/target ∈ {0,1} 且互异");
    (void)opp;
    if (j332_wuji_layers(ctx, self) < 3) {
        return EffectResult::kOk;    
    }
    int dispelled = -1;
    if (g_core && g_core->dispel_active_anomalies) {
        dispelled = g_core->dispel_active_anomalies(ctx, self);
    }
    ctx->plugin_storage[k2346Audit + self] = dispelled;
    return EffectResult::kOk;
}

 
EffectResult effect_2347_wuji_cond_break_round(BattleContext* ctx,
                                               const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2347, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2347, args,
                     "2347 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     2347, args, "需要 owner/target ∈ {0,1} 且互异");
    (void)opp;
    if (j332_wuji_layers(ctx, self) < 3) {
        return EffectResult::kOk;    
    }
    int code = -1;
    if (g_core && g_core->break_round_effects) {
        const BreakResult r = g_core->break_round_effects(ctx, self);
        code = (r == BreakResult::SUCCESS) ? 1
             : (r == BreakResult::NO_EFFECTS) ? 0 : 2;    
    }
    ctx->plugin_storage[k2347Audit + self] = code;
    return EffectResult::kOk;
}

 
SKILL_EFFECT(2436, effect_2436_last_round_prio_bonus)
SKILL_EFFECT(2345, effect_2345_wuji_cond_prio)
SKILL_EFFECT(2346, effect_2346_wuji_cond_dispel)
SKILL_EFFECT(2347, effect_2347_wuji_cond_break_round)
