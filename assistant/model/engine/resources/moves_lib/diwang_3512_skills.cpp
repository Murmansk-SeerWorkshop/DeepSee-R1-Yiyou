#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 
constexpr int kVoucherChargesKey = 35120100;    
constexpr int kVoucherArmedKey = 35120104;      
constexpr int kVoucherWiredKey = 35120102;      

 
int bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
EffectResult diwang_voucher_move_right(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1275, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 1, 1275, args, "需要 [owner]");
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    auto charges = ctx->plugin_storage.find(kVoucherChargesKey + owner);
    if (charges == ctx->plugin_storage.end()
        || any_int_or(charges->second) <= 0) {
        return EffectResult::kOk;    
    }
    if (!used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    ctx->ws.guaranteed_first[owner] = 1;       
    ctx->ws.must_crit[owner] = true;           
    ctx->ws.accuracy_fix_grant[owner] = true;  
     
    const int hit_level = ctx->ws.view_levels[owner][kAbilityLevelIndexHit]
                        + ctx->ws.hit_level_extra[owner];
    bool clean = hit_level >= 0 && ctx->ws.hit_rate_mod[owner] >= 1.0f;
    if (clean && g_core && g_core->has_active_anomaly) {
        if (g_core->has_active_anomaly(ctx, owner, static_cast<int>(AbnormalStatusId::Confusion))
            || g_core->has_active_anomaly(ctx, owner,
                                          static_cast<int>(AbnormalStatusId::Flammable))) {
            clean = false;
        }
    }
    if (clean) {
        ctx->ws.must_hit_grant[owner] = true;
    }
    ctx->plugin_storage[kVoucherArmedKey + owner] = ctx->roundCount;
    return EffectResult::kOk;
}

 
EffectResult diwang_voucher_after_action(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1275, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 1, 1275, args, "需要 [owner]");
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    auto armed = ctx->plugin_storage.find(kVoucherArmedKey + owner);
    if (armed == ctx->plugin_storage.end()
        || any_int_or(armed->second) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.erase(armed);
    if (!used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    auto charges = ctx->plugin_storage.find(kVoucherChargesKey + owner);
    if (charges != ctx->plugin_storage.end()) {
        const int left = any_int_or(charges->second);
        if (left > 0) {
            charges->second = left - 1;
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
void register_voucher_ticks(BattleContext* ctx, int owner) {
    {
        Effect e(1275, 0, owner,  -1, EffectArgs(std::vector<int>{owner}),
                 &diwang_voucher_move_right);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT, owner,
                                                     -1, ctx->roundCount);
        ce->source_id_ = 1275;
        ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
    }
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1275, 0, owner,  -1, EffectArgs(std::vector<int>{owner}),
                 &diwang_voucher_after_action);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner, -1, ctx->roundCount);
        ce->source_id_ = 1275;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
}

void ensure_voucher_wiring(BattleContext* ctx, int owner) {
    if (!ctx || ctx->plugin_storage.count(kVoucherWiredKey + owner)) {
        return;
    }
    ctx->plugin_storage.emplace(kVoucherWiredKey + owner, 1);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (c && ev.actor == owner) {
                register_voucher_ticks(c, owner);
            }
        },
        WatcherScope::TEAM);
    register_voucher_ticks(ctx, owner);    
}

 
void self_destruct_hp_consume(BattleContext* ctx, int owner, int actor) {
    if (!g_core || !g_core->defeat_pet) {
        return;
    }
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp <= 0) {
        return;    
    }
    self.hp = 0;
    g_core->defeat_pet(ctx, owner, slot, actor, DefeatCause::HP_CONSUME);
}

}   

 
 
 
 
 
 
 
 
 
 
EffectResult effect_1275_shouyu_bafang(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1275, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1275, args, "需要 [owner, target, charges]");
    const int owner = args.int_args[0];
    const int charges = args.int_args[2];
    if (owner < 0 || owner > 1 || charges <= 0) {
        return EffectResult::kOk;
    }
    ensure_voucher_wiring(ctx, owner);
    ctx->plugin_storage[kVoucherChargesKey + owner] = charges;
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp > 0) {
        self.hp = 0;    
         
        ctx->plugin_storage[35120208 + owner] = 1;
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_753_shengming_yongheng(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 753, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 753, args, "需要 [owner, target, rounds]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->seal_skill) {
         
         
         
        g_core->seal_skill(ctx,  owner,  target,
                            753,  true,  false,
                            0,  rounds,  true,
                            -1, EffectScope::TEAM,  true,
                            100,  false);
    }
    self_destruct_hp_consume(ctx, owner, target);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1276_soulwing(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1276, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1276, args, "需要 [owner, target, denom]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
     
    const int consumed = self.hp;
    self.hp = 0;
    if (g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, consumed / denom, DamageKind::PERCENT_VALUE, owner);
    }
    if (g_core && g_core->defeat_pet) {
        g_core->defeat_pet(ctx, owner, slot, target, DefeatCause::HP_CONSUME);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_995_huaguang_xili(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 995, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 995, args, "需要 [owner, target, denom]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0 || !g_core) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_boosts || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int cleared = g_core->clear_stat_boosts(ctx, target);
    if (cleared > 0) {
        g_core->drain_hp(ctx,  owner, target, denom);    
    }
    return EffectResult::kOk;
}

 
 
 
void shenyu_damage(BattleContext* ctx, int owner, int target, int amount) {
    constexpr int key = 35120110;
    auto& state = ctx->getPet(target).on_stage_storage;
    if (state.emplace(key, 0).second) {
        ctx->register_pink_damage_effect(PinkDamagePhase::FINAL, target,
            [](BattleContext* b, int side) {
                auto& p = b->getPet(side);
                auto& d = b->resolvedPink;
                auto it = p.on_stage_storage.find(35120110);
                if (d.target != side || d.actor != 1-side || d.tier != PinkDamageTier::FIXED
                    || it == p.on_stage_storage.end() || !any_int_or(it->second)) return;
                it->second = 0;
                d.final = std::min(d.final, std::max(0, p.hp - 1));
            }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    }
    state[key] = 1;
    g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    state[key] = 0;
}

 
 
EffectResult effect_1277_shenyu_dizuiqu(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1277, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 2, 1277, args, "需要 [owner, target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[owner];
    ElfPet& self = ctx->seerRobot[owner].elfPets[slot];
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& opp = ctx->seerRobot[target].elfPets[ctx->on_stage[target]];
    if (self.hp > opp.hp) {
         
        self.hp = 1;
        if (g_core->deal_pink_damage) {
            shenyu_damage(ctx, owner, target, choose_skill_range(*ctx, 1277, 0, owner, target, 350, 550));
        }
        return EffectResult::kOk;
    }
     
    if (self.hp == opp.hp) return EffectResult::kOk;
     
    const int consumed = self.hp;
    self.hp = 0;
    if (g_core->deal_pink_damage) {
        shenyu_damage(ctx, owner, target, consumed);
    }
    if (g_core->apply_anomaly_checked) {
        g_core->apply_anomaly_checked(ctx, target, static_cast<int>(AbnormalStatusId::Crippled),
                                       2, owner,  100,
                                      ChanceSource::Skill);
    }
    if (g_core->defeat_pet) {
        g_core->defeat_pet(ctx, owner, slot, target, DefeatCause::HP_CONSUME);
    }
    return EffectResult::kOk;
}

 
SKILL_EFFECT(1275, effect_1275_shouyu_bafang)
SKILL_EFFECT(753, effect_753_shengming_yongheng)
SKILL_EFFECT(1276, effect_1276_soulwing)
SKILL_EFFECT(995, effect_995_huaguang_xili)
SKILL_EFFECT(1277, effect_1277_shenyu_dizuiqu)
