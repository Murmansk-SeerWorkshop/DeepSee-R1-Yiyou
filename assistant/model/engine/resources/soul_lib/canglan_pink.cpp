#include <primitives/battle_primitives.h>
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../nutao_runtime.h"

 
 
 
namespace {
bool nutao_decode_int(const std::any& stored, DecodedValue& out) {
    try {
        std::snprintf(out.text, sizeof(out.text), "%d", std::any_cast<int>(stored));
        return true;
    } catch (...) {
        return false;
    }
}
}   
STATE_DISPLAY_FN(4690000, "永恒之水(方0)", nutao_decode_int);
STATE_DISPLAY_FN(4690001, "永恒之水(方1)", nutao_decode_int);
STATE_DISPLAY_FN(4690100, "锁定保留道数(方0)", nutao_decode_int);
STATE_DISPLAY_FN(4690101, "锁定保留道数(方1)", nutao_decode_int);
STATE_DISPLAY_FN(4690200, "蚀砚之泪滴数(方0)", nutao_decode_int);
STATE_DISPLAY_FN(4690201, "蚀砚之泪滴数(方1)", nutao_decode_int);

namespace {

 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kCanglanMarkId = 2343;
constexpr int kCanglanEnterShield = 400;

 
 
inline int nutao_effective_water(BattleContext* ctx, int side) {
    const int cur = nutao_pub_get(ctx->plugin_storage, kNutaoPubWater + side);
    const int lock = nutao_pub_get(ctx->plugin_storage, kNutaoPubWaterLock + side);
    return cur > lock ? cur : lock;
}

 
void nutao_clear_marks_on_death(BattleContext* ctx, int owner) {
    const int slot = ctx->on_stage[owner];
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,
         0,  false,
        [owner, slot](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.slot != slot) {
                return;
            }
            for (ElfPet& foe : wctx->seerRobot[1 - owner].elfPets) {
                if (foe.soulmark_storage.erase(kNutaoPubTears + owner))
                    sync_eternal_tear_suppress_mask(foe);   
            }
            nutao_pub_set(wctx->plugin_storage, kNutaoPubWater + owner, 0);
            nutao_pub_set(wctx->plugin_storage, kNutaoPubWaterLock + owner, 0);
        },
        WatcherScope::TEAM);
}

 
 
void nutao_free_pp_without_shield(BattleContext* ctx, int owner) {
    if (ctx->getPet(owner).shield_bank_.total() <= 0) {
        ctx->ws.skill_pp_cost_multiplier[owner] = 0;
    }
}

 
constexpr int kUsedAttackKey = kCanglanMarkId * 100 + 94;    
void nutao_on_skill_used(BattleContext* ctx, int owner, const BattleEvent& ev) {
    if (ev.actor != owner || !onstage_has_soul_mark(ctx, owner, kCanglanMarkId)) {
        return;
    }
    if (!ctx->ws.skill_resolution_flags[owner].allowAttackDamagePipeline) {
        nutao_free_pp_without_shield(ctx, owner);
    }
    ElfPet& me = ctx->getPet(owner);
     
    const auto used = me.on_stage_storage.find(kUsedAttackKey);
    if (ev.used_attribute
        || (used != me.on_stage_storage.end() && any_int_or(used->second) == ctx->roundCount)) {
        return;
    }
    me.on_stage_storage[kUsedAttackKey] = ctx->roundCount;
    const int before = nutao_effective_water(ctx, owner);
    const int cur = nutao_pub_get(ctx->plugin_storage, kNutaoPubWater + owner);
    if (me.shield_bank_.total() <= 0 || cur >= 8) {
        return;
    }
    nutao_pub_set(ctx->plugin_storage, kNutaoPubWater + owner, cur + 1);
    if (cur + 1 >= 8) {
        nutao_pub_set(ctx->plugin_storage, kNutaoPubWaterLock + owner, 8);
    }
    ctx->ws.damage_add_pct[owner] += 25 * (nutao_effective_water(ctx, owner) - before);
}

 
EffectResult soulmark_2343_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& me = ctx->getPet(owner);
    if (me.soulMark.id != kCanglanMarkId) {
        return EffectResult::kOk;
    }
     
    if (me.shield_bank_.total() > 0) {
        ctx->ws.preemptive_level[owner] += 1;
    }
     
    const int water = nutao_effective_water(ctx, owner);
    if (water > 0) {
        ctx->ws.damage_add_pct[owner] += 25 * water;
    }
     
    const int tears = nutao_tears(ctx, owner);
    if (tears >= 3) {
        ctx->ws.ignore_shield[owner] = true;
    }
     
     
    if (tears >= 4 && g_core) {
        ctx->grant_penetration(owner,  1,  true,
                                false,  0,  1,
                               RuleCategory::PENETRATE_ATTACK, EffectScope::ON_STAGE,
                                kCanglanMarkId);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_2343_free_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || ctx->getPet(owner).soulMark.id != kCanglanMarkId) {
        return EffectResult::kOk;
    }
    nutao_free_pp_without_shield(ctx, owner);
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_2343_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& me = ctx->getPet(owner);
    if (me.soulMark.id != kCanglanMarkId) {
        return EffectResult::kOk;
    }
    const auto used = me.on_stage_storage.find(kUsedAttackKey);
    if (used != me.on_stage_storage.end() && any_int_or(used->second) == ctx->roundCount
        && me.shield_bank_.total() <= 0) {
        nutao_add_tears(ctx, owner, 1);
    }
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_2343_arm_phase_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->getPet(owner).soulmark_storage;
    constexpr int kSlotKey = kCanglanMarkId * 100 + 92;
    if (storage.count(kSlotKey)) {
        return EffectResult::kOk;    
    }
    storage[kSlotKey] = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.amount <= 0
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kCanglanMarkId)) {
                return;
            }
            wctx->ws.nutao_took_attack_damage[owner] = true;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult soulmark_2343_phase_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& me = ctx->getPet(owner);
    if (me.soulMark.id != kCanglanMarkId) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(me);
    if (ctx->ws.nutao_took_attack_damage[owner]) {
         
        ctx->grant_immunity(owner, ImmunityType::DAMAGE, attack_damage_coverage(),
                             0,  0,
                             0,  false,
                            EffectScope::ON_STAGE,  1,
                             kCanglanMarkId);
    } else {
        const int before = me.hp;
        const int heal = max_hp * 25 / 100;
        if (heal > 0 && g_core && g_core->heal_amount) {
            g_core->heal_amount(ctx, owner, heal);
        }
        if (me.hp > before && g_core && g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, 1 - owner, me.hp - before, DamageKind::PERCENT_VALUE, owner);
        }
    }
    if (nutao_effective_water(ctx, owner) > 0 &&
        nutao_tears(ctx, owner) > 0) {
         
        ctx->rule_center_.grant_immune(1 - owner, static_cast<int>(ImmunityType::STAT_DROP_LOCK),
            coverage_all(), 0, 2, ctx->roundCount + 1, 0, false, EffectScope::ON_STAGE,
            -1, 0, kCanglanMarkId, static_cast<int>(ImmunityTier::Modern),
            nullptr, nullptr, true, ctx->round_effect_valid_id[owner]);
    }
    ctx->ws.nutao_took_attack_damage[owner] = false;    
    return EffectResult::kOk;
}

EffectResult soulmark_2343_on_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
    auto& presence = ctx->getPet(owner).on_stage_storage;
    constexpr int kPresenceKey = kCanglanMarkId * 100 + 93;
    if (presence.count(kPresenceKey)) {
        return EffectResult::kOk;
    }
    presence[kPresenceKey] = true;
     
     
     
     
     
    ctx->getPet(owner).shield_bank_.add(ShieldBank::kSoulShieldPriority, kCanglanEnterShield,
                                         kCanglanMarkId,  0);
     
    nutao_pub_set(ctx->plugin_storage, kNutaoPubWater + owner, 0);
     
    auto& storage = ctx->getPet(owner).soulmark_storage;
    constexpr int kSlotKey = kCanglanMarkId * 100 + 91;
    if (storage.count(kSlotKey)) {
        return EffectResult::kOk;    
    }
    storage[kSlotKey] = true;
    nutao_clear_marks_on_death(ctx, owner);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) { nutao_on_skill_used(wctx, owner, ev); },
        WatcherScope::TEAM);
    ctx->register_pink_damage_effect(
        PinkDamagePhase::CAP, owner,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kCanglanMarkId)) {
                return;    
            }
            PinkDamageResolved& r = c->resolvedPink;
            if (r.target != owner || r.final <= 0) {
                return;
            }
             
             
            const int shield = c->getPet(owner).shield_bank_.quantity_of(kCanglanMarkId);
            if (shield <= 0) {
                return;    
            }
            if (r.final > shield) {
                r.final = shield;
            }
        },
         
         
        EffectScope::TEAM);
    return EffectResult::kOk;
}

 
constexpr int kLastDamage = 209993;
EffectResult end2099(BattleContext* c,const EffectArgs& a) {
    const int s=resolve_owner_from_args(c,a);
    auto& store=c->getPet(s).on_stage_storage;
    if(store.count(kLastDamage) && any_int_or(store.at(kLastDamage))==c->roundCount)
        return EffectResult::kOk;
    bool broken=g_core->break_round_effects(c,1-s)==BreakResult::SUCCESS;
    if(g_core->clear_stat_boosts(c,1-s)>0 || broken)
        g_core->apply_anomaly_checked(c,1-s,choose_soul_range(*c,2099,0,s,1-s,0,1)?6:0,
                                    random_anomaly_duration(),s,100,ChanceSource::SoulMark);
    return EffectResult::kOk;
}
constexpr int kXiaocheMarkId = 2099;
constexpr int kXiaochePinkThreshold = 300;

EffectResult soulmark_2099_arm_beilong(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->getPet(owner).soulmark_storage;
    constexpr int kSlotKey = kXiaocheMarkId * 100 + 91;
    if (storage.count(kSlotKey)) {
        return EffectResult::kOk;    
    }
    storage[kSlotKey] = true;
    ctx->event_center_.register_watcher(EventType::EVENT_TAKE_DAMAGE,owner,ctx->roundCount,0,false,
        [owner](BattleContext* c,const BattleEvent& e) {
            if(e.target!=owner || e.amount<=0 || !onstage_has_soul_mark(c,owner,2099)) return;
            auto kind=static_cast<DamageKind>(e.damage_kind);
            if(kind!=DamageKind::NORMAL && kind!=DamageKind::FIXED &&
               kind!=DamageKind::PERCENT && kind!=DamageKind::PERCENT_VALUE) return;
            auto& pet=c->getPet(owner);
            pet.on_stage_storage[kLastDamage]=c->roundCount;
            if(kind!=DamageKind::NORMAL || e.amount<300 || pet.hp<=0) return;
            c->grant_immunity(owner,ImmunityType::PINK_DAMAGE,coverage_all(),0,0,0,false,
                              EffectScope::ON_STAGE,1,2099);
            g_core->deal_pink_damage(c,1-owner,resolve_pet_max_hp(c->getPet(1-owner))/3,
                                     DamageKind::PERCENT_VALUE,owner);
        },WatcherScope::TEAM);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_PINK_DAMAGE, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kXiaocheMarkId)) {
                return;    
            }
            if (wctx->getPet(owner).hp <= 0) {
                return;    
            }
            if (ev.amount < kXiaochePinkThreshold) {
                return;    
            }
             
             
            wctx->grant_immunity(owner, ImmunityType::DAMAGE, attack_damage_coverage(),
                                  0,  0,
                                  0,  false,
                                 EffectScope::ON_STAGE,  1,
                                  kXiaocheMarkId);
             
            if (g_core && g_core->heal_amount) {
                g_core->heal_amount(wctx, owner,
                                    resolve_pet_max_hp(wctx->getPet(owner)) / 3);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
     
     
     
     
     
     
     
    SOUL_PROGRAM(2343, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2343_on_enter,
                          false,  true),
                        SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2343_arm_phase_end,
                          false,  false),
                        SoulMarkNodeRef(State::BATTLE_FIRST_ATTACK_DAMAGE, &soulmark_2343_free_pp),
                        SoulMarkNodeRef(State::BATTLE_SECOND_ATTACK_DAMAGE, &soulmark_2343_free_pp),
                        SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_2343_move_right),
                        SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &soulmark_2343_after_action),
                        SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &soulmark_2343_after_action),
                        SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_2343_phase_end)});
    SOUL_PROGRAM(2099, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2099_arm_beilong,false,false),
                        SoulMarkNodeRef(State::BATTLE_ROUND_END, &end2099)});

}   
