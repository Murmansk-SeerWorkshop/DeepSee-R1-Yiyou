 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

EffectResult soulmark_damage_guard_sorensen(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int chance = a.row_or(0, 30);

    if (!roll_soul_percent(*ctx, 9901001, 0, owner, owner, chance)) {
        return EffectResult::kOk;
    }

    try_block_current_red_damage(ctx, owner);
    return EffectResult::kOk;
}

EffectResult soulmark_damage_guard_lancelot_crit_reflect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }

    const int owner = resolve_owner_from_args(ctx, args);
    const int attacker = resolve_target_from_args(ctx, args, owner);
    DamageSnapshot& damage = ctx->resolvedDamage;

    if (damage.defenderId != owner || !damage.isRed || !damage.isCrit || damage.final <= 0) {
        return EffectResult::kOk;
    }

    const int reflected = damage.final;
    if (try_block_current_red_damage(ctx, owner)) {
        reflect_damage_to_attacker(ctx, attacker, reflected);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kSarikaMarkId = 1217;

bool onstage_has_sarika_mark(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    const ElfPet& pet = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    return pet.soulMark.id == kSarikaMarkId;
}

struct SarikaRuntime {
    bool watcher_armed = false;
};

SarikaRuntime& sarika_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    constexpr int kSlotKey = kSarikaMarkId * 100 + 91;    
    if (!storage.count(kSlotKey)) {
        storage[kSlotKey] = SarikaRuntime{};
    }
    return std::any_cast<SarikaRuntime&>(storage[kSlotKey]);
}

EffectResult soulmark_1217_arm_sarika(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    SarikaRuntime& rt = sarika_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;    
    }
    rt.watcher_armed = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.actor == owner) {
                return;    
            }
            if (!onstage_has_sarika_mark(wctx, owner)) {
                return;    
            }
             
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            const int chain_head = wctx->ws.guard_detect_damage[owner];
            const ElfPet& host = wctx->seerRobot[owner].elfPets[wctx->on_stage[owner]];
             
            if (host.hp <= 0 || ev.damage_kind != int(DamageKind::NORMAL)) return;
            const std::vector<int>& db = host.soulMark.args.owned_int_args;
            const int high_threshold = db.size() > 2 ? db[2] : 0;
            const int low_threshold = db.size() > 3 ? db[3] : 0;
            const int pct = db.size() > 4 ? db[4] : 0;
            if (high_threshold <= 0 || low_threshold <= 0 || pct <= 0) {
                throw std::runtime_error("萨瑞卡魂印 1217 缺官方行参（effect_icon.args 第 3-5 位），行参个数="
                                         + std::to_string(db.size()));
            }
            if (chain_head > high_threshold) {
                 
                if (g_core && g_core->heal_amount) {
                    g_core->heal_amount(wctx, owner, resolve_pet_max_hp(wctx->getPet(owner)));
                }
            } else if (chain_head > 0 && chain_head < low_threshold) {
                 
                if (g_core && g_core->deal_pink_damage) {
                    g_core->deal_pink_damage(wctx, ev.actor, ev.amount * pct / 100,
                                             DamageKind::PERCENT_VALUE, owner);
                }
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
EffectResult soulmark_1217_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_sarika_mark(ctx, owner)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (g_core && g_core->stat_change) {
        g_core->stat_change(ctx, owner,  2, +1);
        g_core->stat_change(ctx, owner,  3, +1);
        g_core->stat_change(ctx, owner,  4, +1);
    }
    if (g_core && g_core->stat_drop) {
        (void)g_core->stat_drop(ctx, opp,  2,  1, owner);
        (void)g_core->stat_drop(ctx, opp,  3,  1, owner);
        (void)g_core->stat_drop(ctx, opp,  4,  1, owner);
    }
    return EffectResult::kOk;
}

 
     
     
     
     
     
     
     
    SOUL_MARK_TYPED(9901001, soulmark_damage_guard_sorensen);
    SOUL_MARK(9901002, soulmark_damage_guard_lancelot_crit_reflect);
     
     
     
     
     
     
    SOUL_PROGRAM(1217, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1217_arm_sarika,
                          false,  false),
                        SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1217_round_start)});

}   
