 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
bool k7_acting_side_is_first(const BattleContext* ctx) {
    if (!ctx) {
        return false;
    }
    const int v = static_cast<int>(ctx->currentState);
    return v >= static_cast<int>(State::BATTLE_FIRST_ACTION_START)
        && v <= static_cast<int>(State::BATTLE_FIRST_MOVER_DEATH);
}

 
constexpr int kLeapUsesBase = 990163900;
 
constexpr int kLeapWinBase = 990163950;
 
constexpr int k1673StacksBase = 990167300;
constexpr int k1673MissBase   = 990167310;
constexpr int k1673HitBase    = 990167320;

constexpr int kLeapDodgePctArg   = 1;    
constexpr int kLeapDodgeRoundsArg = 0;   
constexpr int kLeapDrainDenomArg  = 6;   

 
void leap_block_cb(BattleContext* c, int owner, int macro, int max_uses,
                   int dodge_pct, int dodge_rounds) {
    DamageSnapshot& d = c->resolvedDamage;
    if (d.defenderId != owner || !d.isRed) {
        return;    
    }
     
    const int cur_hp = c->getPet(owner).hp;
    if (c->ws.guard_detect_damage[owner] < cur_hp || cur_hp <= 0) {
        return;
    }
    const int uses_key = kLeapUsesBase + macro;
    const int used = any_int_or(c->plugin_storage[uses_key]);
    if (used >= max_uses) {
        return;    
    }
    c->plugin_storage[uses_key] = used + 1;
     
    d.base = 0;
    d.afterAdd = 0;
    d.afterMul = 0;
    d.final = 0;
    d.addPct = 0;
    d.mulCoef = 0.0;
     
    if (g_core && g_core->dispel_active_anomalies) {
        (void)g_core->dispel_active_anomalies(c, owner);
    }
     
     
     
    const int win_start = c->roundCount + 1;
    c->plugin_storage[kLeapWinBase + macro] = win_start;
    c->plugin_storage[kLeapWinBase + 100 + macro] = win_start + dodge_rounds;
    c->plugin_storage[kLeapWinBase + 200 + macro] = dodge_pct;
}

 
template <int MACRO, int MAX_USES>
EffectResult leap_arm_impl(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, MACRO) || !g_core
        || !g_core->dispel_active_anomalies) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, MACRO);
    const int dodge_pct = db_at(row, kLeapDodgePctArg, 100);
    const int dodge_rounds = db_at(row, kLeapDodgeRoundsArg, 3);
    if (dodge_pct <= 0 || dodge_rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [owner, macro = MACRO, max_uses = MAX_USES, dodge_pct, dodge_rounds](
            BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            leap_block_cb(c, owner, macro, max_uses, dodge_pct, dodge_rounds);
        });
    return EffectResult::kOk;
}

 
template <int MACRO>
EffectResult leap_round_open(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, MACRO)) {
        return EffectResult::kOk;
    }
     
    {
        const int win_start = any_int_or(ctx->plugin_storage[kLeapWinBase + MACRO]);
        const int win_end =
            any_int_or(ctx->plugin_storage[kLeapWinBase + 100 + MACRO]);
        const int pct = any_int_or(ctx->plugin_storage[kLeapWinBase + 200 + MACRO]);
        if (win_start > 0 && ctx->roundCount >= win_start && ctx->roundCount < win_end) {
            ctx->ws.dodge_rate[owner] = static_cast<float>(pct) / 100.0f;
        } else {
            ctx->ws.dodge_rate[owner] = 0.0f;
        }
    }
    if (ctx->is_boss_challenge) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, args, MACRO);
    const int drain_denom = db_at(row, kLeapDrainDenomArg, 3);
    if (drain_denom <= 0) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int cur = self.hp;
    const int max_hp = resolve_pet_max_hp(self);
    const int opp = 1 - owner;
    if (cur * 2 > max_hp) {
         
        ctx->ws.must_crit[owner] = true;
        ElfPet& foe = ctx->getPet(opp);
        std::vector<ChanceOption> pp_slots;
        for (int i = 0; i < static_cast<int>(foe.skills.size()); ++i) {
            if (foe.skills[static_cast<std::size_t>(i)].pp > 0) {
                pp_slots.push_back({i, 1});
            }
        }
        if (!pp_slots.empty()) {
            const int slot = choose_soul_slot(*ctx, MACRO, 0, owner, opp, pp_slots);
            (void)g_core->pp_zero_slot(ctx, opp, slot, owner);
        }
        return EffectResult::kOk;
    }
     
    ctx->ws.preemptive_level[owner] += 1;
    (void)g_core->drain_hp(ctx,  owner,  opp, drain_denom);
    return EffectResult::kOk;
}

EffectResult soulmark_1639_arm(BattleContext* ctx, const EffectArgs& args) {
    return leap_arm_impl<1639, 1>(ctx, args);
}
EffectResult soulmark_1639_round_open(BattleContext* ctx, const EffectArgs& args) {
    return leap_round_open<1639>(ctx, args);
}
EffectResult soulmark_1903_arm(BattleContext* ctx, const EffectArgs& args) {
    return leap_arm_impl<1903, 2>(ctx, args);
}
EffectResult soulmark_1903_round_open(BattleContext* ctx, const EffectArgs& args) {
    return leap_round_open<1903>(ctx, args);
}

 

 
EffectResult soulmark_1673_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 1673)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1673);
    const int dmg_down = db_at(row, 0, 10);     
    const int hit_down = db_at(row, 1, 10);     
    const int max_stacks = db_at(row, 2, 5);    
    if (dmg_down <= 0 || hit_down <= 0 || max_stacks <= 0) {
        return EffectResult::kOk;
    }
    const int stacks_key = k1673StacksBase + owner;
    const int stacks = std::min(any_int_or(ctx->plugin_storage[stacks_key]) + 1, max_stacks);
    ctx->plugin_storage[stacks_key] = stacks;
    const int opp = 1 - owner;
    ctx->ws.damage_add_pct[opp] -= static_cast<float>(dmg_down * stacks);
    ctx->ws.hit_rate_mod_attack[opp] = 1.0f - static_cast<float>(hit_down * stacks) / 100.0f;
    return EffectResult::kOk;
}

 
EffectResult soulmark_1673_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->reduce_max_hp_pct || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 1673)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1673);
    const int denom = db_at(row, 3, 3);         
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const int miss_key = k1673MissBase + owner;
    const int hit_key = k1673HitBase + owner;
    const bool missed = any_int_or(ctx->plugin_storage[miss_key]) == 1;
    const bool hit = any_int_or(ctx->plugin_storage[hit_key]) == 1;
    ctx->plugin_storage.erase(miss_key);
    ctx->plugin_storage.erase(hit_key);
    if (missed && !hit) {
         
        (void)g_core->reduce_max_hp_pct(ctx, opp, ctx->on_stage[opp], 100 / denom, 0);
    } else if (hit && !missed) {
        const int max_hp = resolve_pet_max_hp(ctx->getPet(owner));
        (void)g_core->heal_amount(ctx, owner, max_hp / denom);
    }
    return EffectResult::kOk;
}

 
void j152_style_flag_watchers(BattleContext* ctx, int owner) {
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != 1 - owner) {
                return;
            }
            const int idx = c->roundChoice[1 - owner][1];
            const auto& skills = c->getPet(1 - owner).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;    
            }
            c->plugin_storage[k1673MissBase + owner] = 1;
            c->plugin_storage.erase(k1673HitBase + owner);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 1673);
    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != 1 - owner) {
                return;
            }
            const int idx = c->roundChoice[1 - owner][1];
            const auto& skills = c->getPet(1 - owner).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;
            }
            c->plugin_storage[k1673HitBase + owner] = 1;
            c->plugin_storage.erase(k1673MissBase + owner);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 1673);
}

EffectResult soulmark_1673_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    ctx->plugin_storage.erase(k1673MissBase + owner);
    ctx->plugin_storage.erase(k1673HitBase + owner);
    j152_style_flag_watchers(ctx, owner);
    return EffectResult::kOk;
}

 

EffectResult soulmark_1057_route(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 1057)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1057);
    const int dodge_pct = db_at(row, 1, 70);
    if (dodge_pct <= 0) {
        return EffectResult::kOk;
    }
    const float dodge_frac = static_cast<float>(dodge_pct) / 100.0f;
     
    Effect first_tick(1057, 0, owner, 1,
                      EffectArgs(std::vector<int>{owner, dodge_pct}),
                      [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                          if (!c || !a.int_args || a.int_count < 2
                              || !k7_acting_side_is_first(c)) {
                              return EffectResult::kOk;
                          }
                          c->ws.dodge_rate[a.int_args[0]] +=
                              static_cast<float>(a.int_args[1]) / 100.0f;
                          return EffectResult::kOk;
                      });
    auto ce_first = std::make_unique<ContinuousEffect>(
        first_tick, State::BATTLE_FIRST_ACTION_START, owner,  1,
        ctx->roundCount);
    ce_first->source_id_ = 1057;
    ctx->register_soulmark_effect(State::BATTLE_FIRST_ACTION_START, owner,
                                  std::move(ce_first));
     
    Effect second_tick(1057, 0, owner, 1,
                       EffectArgs(std::vector<int>{owner}),
                       [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                           if (!c || !a.int_args || a.int_count < 1) {
                               return EffectResult::kOk;
                           }
                           if (c->is_boss_challenge || k7_acting_side_is_first(c)) {
                               return EffectResult::kOk;
                           }
                           c->ws.must_crit[a.int_args[0]] = true;
                           return EffectResult::kOk;
                       });
    auto ce_second = std::make_unique<ContinuousEffect>(
        second_tick, State::BATTLE_SECOND_ACTION_START, owner,  1,
        ctx->roundCount);
    ce_second->source_id_ = 1057;
    ctx->register_soulmark_effect(State::BATTLE_SECOND_ACTION_START, owner,
                                  std::move(ce_second));
    return EffectResult::kOk;
}



}   

 
EffectResult soulmark_1057_leap_route(BattleContext* ctx, const EffectArgs& args) {
    return soulmark_1057_route(ctx, args);
}

 
 
 
SOUL_PROGRAM(1639, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1639_arm,
                      false,  true),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1639_round_open,
                      false,  false, SoulScope::STAGE,  true)});
SOUL_PROGRAM(1903, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1903_arm,
                      false,  true),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1903_round_open,
                      false,  false, SoulScope::STAGE,  true)});
SOUL_PROGRAM(1673, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1673_arm,
                      false,  false),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1673_round_start,
                      false,  false),
                    SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1673_round_end,
                      false,  false, SoulScope::STAGE,  true)});
