 
 
 
#include "common.h"
#include "life119.hpp"
#include "../moves_lib/ade_d43d5761_carrier.h"

namespace {

constexpr int kUndyingMarkId = 1067;
struct UndyingRuntime {
    int watcher_epoch = 0;          
    int protected_round = -1;      
    bool consumed = false;          
    bool high_hp_pending = false;   
};

 
UndyingRuntime& undying_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kUndyingMarkId)) {
        storage[kUndyingMarkId] = UndyingRuntime{};
    }
    auto& state = std::any_cast<UndyingRuntime&>(storage[kUndyingMarkId]);
    if (auto flag = life119::take_spent(storage)) {
        state.consumed = *flag;
        state.protected_round = -1;
    }
    return state;
}

 
 
EffectResult fire_before_damage(BattleContext* ctx, const EffectArgs& args) {
    const int owner = args.int_args[0], attacker = 1 - owner;
    if (ctx->watcher_valid_id[owner] != args.int_args[1] ||
        ctx->getPet(owner).hp <= 0 || ctx->getPet(attacker).hp <= 0 ||
        ctx->ws.skill_type_view[attacker] == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;
    }
    auto& pending = undying_runtime(ctx, owner).high_hp_pending;
    if (!pending) return EffectResult::kOk;
    pending = false;
    const auto result = g_core->apply_anomaly(ctx, attacker,
        static_cast<int>(AbnormalStatusId::Incinerate), 2, owner);
    if (!anomaly_triggered(result)) g_core->break_round_effects(ctx, attacker);
    return EffectResult::kOk;
}

 
EffectResult soulmark_1067_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    ElfPet& opp = ctx->getPet(ctx->opponent(owner));
    UndyingRuntime& rt = undying_runtime(ctx, owner);
    rt.high_hp_pending = self.hp > 0 && opp.hp > 0 && self.hp > opp.hp;
    if (rt.high_hp_pending) {
         
        const int attacker = 1 - owner;
        for (auto st : {State::BATTLE_FIRST_ATTACK_DAMAGE, State::BATTLE_SECOND_ATTACK_DAMAGE}) {
            Effect fx(kUndyingMarkId, 0, attacker, 0,
                      EffectArgs(std::vector<int>{owner, ctx->watcher_valid_id[owner]}), fire_before_damage);
            auto node = std::make_unique<ContinuousEffect>(fx, st, attacker, 1, ctx->roundCount);
            node->source_id_ = kUndyingMarkId;
            node->scope_ = EffectScope::TEAM;
            node->once_ = true;
            ctx->register_soulmark_effect(st, attacker, std::move(node));
        }
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_1067_arm_undying(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    UndyingRuntime& rt = undying_runtime(ctx, owner);
    if (rt.watcher_epoch == ctx->watcher_valid_id[owner]) {
        return EffectResult::kOk;
    }
    rt.watcher_epoch = ctx->watcher_valid_id[owner];
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (ev.target != owner || wctx->currentState > State::BATTLE_ROUND_END) {
                return;   
            }
            ElfPet& self = wctx->getPet(owner);
            UndyingRuntime& und = undying_runtime(wctx, owner);
            if (self.hp == 0 && und.protected_round == wctx->roundCount) {
                self.hp = 1;
                return;
            }
            if (ev.actor != 1 - owner) return;
             
            if (self.hp == 0 && !und.consumed) {
                und.protected_round = wctx->roundCount;
                und.consumed = true;    
                self.hp = 1;            
                const int opp = wctx->opponent(owner);
                g_core->clear_stat_boosts_as(wctx, owner, owner);
                g_core->clear_stat_boosts(wctx, opp);
                g_core->break_round_effects(wctx, owner);
                g_core->break_round_effects(wctx, opp);
                g_core->apply_anomaly(wctx, opp, static_cast<int>(AbnormalStatusId::Burn),
                                       2, owner);
            }
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], kUndyingMarkId);
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_1067_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    ElfPet& opp = ctx->getPet(ctx->opponent(owner));
    UndyingRuntime& rt = undying_runtime(ctx, owner);
    if (rt.high_hp_pending) {
        rt.high_hp_pending = false;
        g_core->break_round_effects(ctx, ctx->opponent(owner));
    }
    if (self.hp > 0 && opp.hp > 0 && self.hp < opp.hp) {   
        const int max_hp = self.numericalBase[NumericalPropertyIndex::HP];
        const int lost = max_hp > 0 ? max_hp - self.hp : 0;
        if (lost > 0) {
            g_core->heal_amount(ctx, owner, lost / 2);
        }
    }
    return EffectResult::kOk;
}

 
     
     
    SOUL_PROGRAM(kUndyingMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1067_arm_undying,
                          false,  false, SoulScope::STAGE, true),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1067_round_start,
                          false,  false, SoulScope::STAGE, true),
         SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1067_round_end,
                          false,  false, SoulScope::STAGE, true)});

}   
