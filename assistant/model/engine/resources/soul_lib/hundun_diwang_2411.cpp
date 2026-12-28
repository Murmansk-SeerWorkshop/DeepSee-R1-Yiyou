 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../absorb.h"
#include "../diwang_runtime.h"

namespace {

constexpr int kMark = 2411;

inline bool is_diwang_onstage(BattleContext* ctx, int owner) {
    return ctx->on_stage[owner] >= 0 && ctx->on_stage[owner] < 6
        && ctx->getPet(owner).soulMark.id == kMark;
}

 
inline int zhang_layers(BattleContext* ctx, int owner) {
    return diwang_pub_get(ctx->plugin_storage, kDiwangPubZhang + owner);
}

 
constexpr int kBoostShield = kMark * 100 + 94;
constexpr int kRemovedShield = kMark * 100 + 95;
void replenish(ElfPet& p, int source, int gain = kDiwangShieldUnit) {
    auto& bank = p.shield_bank_;
    const int old = bank.quantity_of(source);
    if (old > 0) bank.refresh_source(source, std::min(kDiwangShieldUnit, old + gain));
    else bank.add(ShieldBank::kSoulShieldPriority, std::min(kDiwangShieldUnit, gain), source, 0);
}
constexpr int kNextAttack = kMark * 100 + 92;
constexpr int kDeathPending = kMark * 100 + 93;

 
EffectResult after_attack(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    const int foe = 1 - owner;
    if (!is_diwang_onstage(ctx, owner) || zhang_layers(ctx, owner) <= 0
        || ctx->ws.skill_exec_result[foe] != SkillExecResult::HIT) return EffectResult::kOk;
    const int idx = ctx->executing_skill_slot(foe);
    auto& other = ctx->getPet(foe);
    if (idx < 0 || idx >= 5 || other.skills[idx].type == SkillType::Attribute) return EffectResult::kOk;
    if (other.shield_bank_.total() > ctx->getPet(owner).shield_bank_.total())
        other.shield_bank_.clear();  
    return EffectResult::kOk;
}

void refresh_allies(BattleContext* ctx, int owner) {
    const int holder = ctx->find_pet_with_soulmark(owner, kMark);
    ctx->ws.shield_absorb_bonus_pct[owner] = holder >= 0 && holder != ctx->on_stage[owner]
        ? 10 * zhang_layers(ctx, owner) : 0;
}

 
EffectResult diwang_on_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->getPet(owner).soulmark_storage;
    constexpr int kSlotKey = kMark * 100 + 91;
    if (storage.count(kSlotKey)) {
        return EffectResult::kOk;    
    }
    storage[kSlotKey] = true;

     
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [](BattleContext* c, int side) {
            auto& d = c->resolvedDamage;
            if (d.defenderId != side || !d.isRed || d.isDirect || d.final <= 0
                || !is_diwang_onstage(c, side)) return;
            if (c->getPet(side).on_stage_storage.erase(kNextAttack)) d.reduce_extra(50);
        }, BattleCallbackCopy::Audited);

    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect wrapper(kMark * 100 + 90, 0, 1 - owner, -1,
                       EffectArgs(std::vector<int>{owner, 1 - owner}), &after_attack);
        auto ce = std::make_unique<ContinuousEffect>(wrapper, st, 1 - owner, -1, ctx->roundCount);
        ce->source_id_ = kMark;
        ce->scope_ = EffectScope::TEAM;
        ctx->register_soulmark_effect(st, 1 - owner, std::move(ce));
    }

    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount, 0, false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == owner) refresh_allies(c, owner);
        }, WatcherScope::TEAM);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount, 0, false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || ev.actor != 1 - owner
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)
                || !c->ws.ignore_shield[ev.actor] || !c->ws.shield_absorb_bonus_pct[owner]) return;
            const auto& pet = c->getPet(owner);
             
            const int restore = pet.shield_bank_.total() * 40 * zhang_layers(c, owner) / 100;
            if (pet.hp > 0 && restore > 0) g_core->heal_amount(c, owner, restore);
        }, WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, owner, ctx->roundCount, 0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || !is_diwang_onstage(wctx, owner)) {
                return;
            }
            if (ev.damage_kind == static_cast<int>(DamageKind::FIXED)
                || ev.damage_kind == static_cast<int>(DamageKind::PERCENT_VALUE)) return;
             
             
            if (wctx->getPet(owner).shield_bank_.total() > 0) return;
            if (g_core && g_core->deal_pink_damage) {
                const int max_hp = resolve_pet_max_hp(wctx->getPet(1 - owner));
                g_core->deal_pink_damage(wctx, 1 - owner, max_hp / 3,
                                         DamageKind::PERCENT_VALUE, owner);
            }
            wctx->getPet(owner).on_stage_storage[kNextAttack] = true;
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, owner, ctx->roundCount, 0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || !is_diwang_onstage(wctx, owner)) {
                return;
            }
            diwang_add_zhang(wctx, owner);
            replenish(wctx->getPet(owner), kRemovedShield);
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_PINK_DAMAGE, owner, ctx->roundCount, 0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || !is_diwang_onstage(wctx, owner)) {
                return;
            }
            ElfPet& me = wctx->getPet(owner);
            if (me.hp <= 0) {
                return;    
            }
            const int threshold = resolve_pet_max_hp(me) / 3;
            if (ev.amount <= threshold) {
                return;
            }
            const int shield = me.shield_bank_.total();
            if (shield > 0 && g_core && g_core->heal_amount) {
                g_core->heal_amount(wctx, owner, shield);
            }
        },
        WatcherScope::TEAM);

     
    const int holder = ctx->on_stage[owner];
     
    for (const EventType type : {EventType::EVENT_HEAL_RESTORED, EventType::EVENT_HEAL_AT_FULL}) ctx->event_center_.register_watcher(
        type, owner, ctx->roundCount, 0, false,
        [owner, holder](BattleContext* c, const BattleEvent& ev) {
            const int opp = 1 - owner;
            if (ev.target != opp || ev.amount <= 0) return;
            const int count = diwang_gu_count(c, opp);
            if (count <= 0) return;
            const int slot = c->on_stage[opp];
            const int stamp = diwang_gu_key(kDiwangGuRound, opp, slot);
            const int cap = diwang_gu_key(kDiwangPubGuCap, opp, slot);
            auto& store = c->plugin_storage;
            const int used = diwang_pub_get(store, stamp) == c->roundCount ? diwang_pub_get(store, cap) : 0;
            if (used >= count) return;
            diwang_pub_set(store, stamp, c->roundCount);
             
            diwang_pub_set(store, cap, used + 1);
            auto& carrier = c->getPet(opp);
            const bool present = c->on_stage[owner] == holder && is_diwang_onstage(c, owner)
                              && c->getPet(owner).hp > 0;
             
            if (present) absorb_hp::take(c, owner, opp, kDiwangGuHealDmg, DamageKind::TRUE_DMG);
            else if (carrier.hp > 0) g_core->deal_true_damage(c, opp, kDiwangGuHealDmg, -1);
        }, WatcherScope::TEAM);
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount, 0, false,
        [owner, holder](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != owner || ev.slot != holder) return;
            c->seerRobot[owner].elfPets[holder].soulmark_storage[kDeathPending] = true;
        }, WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult diwang_defeated(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    const int holder = resolve_subject_slot_from_args(args);
    if (holder < 0 || !ctx->seerRobot[owner].elfPets[holder].soulmark_storage.erase(kDeathPending))
        return EffectResult::kOk;
    for (int slot = 0; slot < 6; ++slot) {
        const int key = diwang_gu_key(kDiwangPubGu, 1 - owner, slot);
        const int n = diwang_pub_get(ctx->plugin_storage, key);
        if (n > 0) diwang_pub_set(ctx->plugin_storage, key, n - 1);
    }
    return EffectResult::kOk;
}

 
EffectResult diwang_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    refresh_allies(ctx, owner);
    ElfPet& me = ctx->getPet(owner);
    if (me.soulMark.id != kMark) {
        return EffectResult::kOk;
    }
    bool boosted = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            boosted = true;
            break;
        }
    }
    if (boosted) {
        replenish(me, kBoostShield);
    }
    ctx->ws.diwang_phase_drain_arm[owner] = !boosted;
    return EffectResult::kOk;
}

 
EffectResult diwang_phase_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& me = ctx->getPet(owner);
    if (me.soulMark.id != kMark) {
        return EffectResult::kOk;
    }
    if (ctx->ws.diwang_phase_drain_arm[owner] && g_core && g_core->deal_pink_damage && g_core->heal_amount) {
         
        const int amount = resolve_pet_max_hp(ctx->getPet(1 - owner)) / 3;
        absorb_hp::take(ctx, owner, 1 - owner, amount, DamageKind::PERCENT_VALUE);
        if (amount > 0) replenish(me, kMark, amount);
    }
    ctx->ws.diwang_phase_drain_arm[owner] = false;
     
    const int total = me.shield_bank_.total();
    if (total > 0 && total % kDiwangShieldUnit == 0) {
        diwang_plant_gu(ctx, 1 - owner, 1);
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(2411, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &diwang_on_enter,
                      false,  true),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START, &diwang_round_start,
                     false, false, SoulScope::ROSTER),
                    SoulMarkNodeRef(State::BATTLE_ROUND_END, &diwang_phase_end),
                    SoulMarkNodeRef(State::BATTLE_DEFEAT_STATUS, &diwang_defeated,
                     false, false, SoulScope::ROSTER)});
