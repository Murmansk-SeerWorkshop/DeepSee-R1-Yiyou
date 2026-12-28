 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kSuitChenxi = 447;
constexpr int kNodeInstall = 0;    
constexpr int kNodeRoundStart = 1;
constexpr int kNodeAtkDmg = 2;     

inline bool hp_above_half(const ElfPet& pet) {
    const int max_hp = resolve_pet_max_hp(pet);
    return max_hp > 0 && pet.hp * 2 > max_hp;
}
inline bool hp_below_half(const ElfPet& pet) {
    const int max_hp = resolve_pet_max_hp(pet);
    return max_hp <= 0 || pet.hp * 2 < max_hp;
}

 
EffectResult chenxi_install(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kSuitChenxi * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[key] = true;

     
     
     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT,
        owner,
        DamageEffectCategory::MITIGATE,
        [](BattleContext* pctx, int bucket_owner) {
            if (!pctx) {
                return;
            }
            const DamageSnapshot& damage = pctx->resolvedDamage;
            if (damage.defenderId != bucket_owner || !damage.isRed || damage.final <= 0) {
                return;    
            }
            ElfPet& defender = on_stage_pet(pctx, bucket_owner);
            const int reduce = hp_below_half(defender) ? 20 : 10;
            pctx->resolvedDamage.reduce_general(reduce);    
        },
        EffectScope::TEAM
    );

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ATTACK_RESOLVED,
        owner,
        ctx->roundCount,
         0,    
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || ev.target != owner) {
                return;
            }
            ElfPet& defender = on_stage_pet(wctx, owner);
            if (defender.hp <= 0) {
                return;
            }
            g_core->heal_amount(wctx, owner, hp_below_half(defender) ? 200 : 100);
        },
        WatcherScope::TEAM,
         0
    );
    return EffectResult::kOk;
}

 
EffectResult chenxi_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!ctx->has_any_active_abnormal_status(owner)) {
        ctx->ws.speed_ignore_points[1 - owner] += 10;
    }
    return EffectResult::kOk;
}

 
EffectResult chenxi_attack_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    ElfPet& attacker = on_stage_pet(ctx, owner);
    ctx->ws.damage_add_pct[owner] += hp_above_half(attacker) ? 20 : 10;
    return EffectResult::kOk;
}

 
EffectResult chenxi_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1
        || ctx->ws.skill_exec_result[owner] == SkillExecResult::SKILL_INVALID
        || ctx->ws.skill_type_view[owner] == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;
    }
    ElfPet& attacker = on_stage_pet(ctx, owner);
    if (attacker.hp <= 0 || on_stage_pet(ctx, 1 - owner).hp <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, 1 - owner, hp_above_half(attacker) ? 200 : 100,
                             DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

}   

 
 
SUIT_PROGRAM(kSuitChenxi,
             SoulMarkNodeRef(State::BATTLE_ROUND_START, &chenxi_install,
                              false,  true),
             SoulMarkNodeRef(State::BATTLE_ROUND_START, &chenxi_round_start),
             SoulMarkNodeRef(State::BATTLE_FIRST_ATTACK_DAMAGE, &chenxi_attack_damage),
             SoulMarkNodeRef(State::BATTLE_SECOND_ATTACK_DAMAGE, &chenxi_attack_damage),
             SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &chenxi_after_action),
             SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &chenxi_after_action))
