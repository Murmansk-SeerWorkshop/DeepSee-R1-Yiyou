 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "leichen_awakening.h"

#include <primitives/battle_primitives.h>

#include "../leichen_runtime.h"

namespace {

constexpr int kMarkId = 2376;             
constexpr int kParalysisId = static_cast<int>(AbnormalStatusId::Paralysis);

 
constexpr int kHandleAnomaly = 23761;
constexpr int kHandleStatDrop = 23762;

 
 
constexpr int kFlagPrioNext = 0x01;

 
 
inline int audit_key_of(int owner, int slot) { return k2376AuditBase + owner * 32 + slot; }

 
 
 
 
 
 
 
struct LeiHostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};
inline LeiHostRow lei_host_row(BattleContext* ctx, int owner) {
    LeiHostRow row;
    if (!ctx || owner < 0 || owner > 1) {
        return row;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}
inline int lei_db_at(const LeiHostRow& row, int idx, int fallback) {
    if (!row.valid || !row.db || idx < 0 || idx >= static_cast<int>(row.db->size())) {
        return fallback;    
    }
    return (*row.db)[idx];
}

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

void bump_storage_int_local(BattleContext* ctx, int key) {
    set_storage_int_local(ctx, key, storage_int_local(ctx, key, 0) + 1);
}

 
bool holder_on_stage(BattleContext* ctx, int owner) {
    return ctx && owner >= 0 && owner <= 1 && ctx->on_stage[owner] >= 0
        && ctx->on_stage[owner] < 6 && ctx->getPet(owner).soulMark.id == kMarkId;
}

 
 
 
void leichen_on_skill_used(BattleContext* c, int owner, const BattleEvent& ev) {
    if (!c || ev.actor != owner || !holder_on_stage(c, owner)) {
        return;
    }
    if (c->is_boss_challenge) {
        return;    
    }
    ElfPet& me = c->getPet(owner);
    if (!leichen_named_lei(ev.skill_name)) {
        set_storage_int_local(c, audit_key_of(owner, 15), 1);
        return;    
    }
     
    int slot = -1;
    for (int i = 0; i < 5; ++i) {
        if (me.skills[static_cast<std::size_t>(i)].id == ev.skill_id) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        set_storage_int_local(c, audit_key_of(owner, 15), 2);
        return;    
    }
    if (slot >= kLeiChenSlotCount) {
        set_storage_int_local(c, audit_key_of(owner, 15), 2);
        return;    
    }
    const int state = leichen_state_of(me);
    if (leichen_bitmap(state) & (1 << slot)) {
        set_storage_int_local(c, audit_key_of(owner, 15), 3);
        return;    
    }              
     
    leichen_set_state(me, leichen_light_slot(state, slot));
    bump_storage_int_local(c, audit_key_of(owner, 0));
    set_storage_int_local(c, audit_key_of(owner, 1), slot);
    set_storage_int_local(c, audit_key_of(owner, 2), leichen_bitmap(leichen_state_of(me)));
    set_storage_int_local(c, audit_key_of(owner, 3), leichen_seq_len(leichen_state_of(me)));
     
    if (g_core && g_core->apply_anomaly) {
        const ApplyAnomalyResult r =
            g_core->apply_anomaly(c, 1 - owner, kParalysisId,  -1, owner);
        set_storage_int_local(c, audit_key_of(owner, 4), static_cast<int>(r));
    }
     
    if (g_core && g_core->pp_restore) {
         
        const int pp_amt = lei_db_at(lei_host_row(c, owner), 1, 1);
        const int changed = g_core->pp_restore(c, owner, pp_amt,  false);
        set_storage_int_local(c, audit_key_of(owner, 5), changed);
    }
     
}

bool has_stars(BattleContext* c, int owner) {
    if (!c || owner < 0 || owner > 1 || c->on_stage[owner] < 0 || c->on_stage[owner] >= 6)
        return false;
    const int mark = c->getPet(owner).soulMark.id;
    return mark == kMarkId || mark == 2548;
}
}  

 
EffectResult leichen::arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int wired_key = 1023760100 + owner;    
    if (!ctx->plugin_storage.count(wired_key)) {
        ctx->plugin_storage.emplace(wired_key, 1);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                leichen_on_skill_used(c, owner, ev);
            },
            WatcherScope::TEAM);

         
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner || !g_core || !g_core->heal_amount) {
                    return;
                }
                if (c->is_boss_challenge || !has_stars(c, owner)) {
                    return;
                }
                ElfPet& me = c->getPet(owner);
                if (!leichen_awaken_active(me, c->roundCount)) {
                    return;    
                }
                const DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                    return;
                }
                g_core->heal_amount(c, owner, d.final);
                bump_storage_int_local(c, audit_key_of(owner, 14));
            });
    }
    return EffectResult::kOk;
}

 
static EffectResult leichen_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !holder_on_stage(ctx, a.owner)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    ElfPet& me = ctx->getPet(owner);
    if (g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, owner, kParalysisId)) {
         
        if (g_core->cure_anomalies) {
            const int cured = g_core->cure_anomalies(ctx, owner, &kParalysisId, 1);
            set_storage_int_local(ctx, audit_key_of(owner, 13), cured > 0 ? 1 : 0);
        }
         
         
        const int flags = leichen_flags_of(me);
        leichen_set_flags(me, (flags & ~0xFFFF) | kFlagPrioNext
                                  | ((ctx->roundCount & 0xFF) << 8));
    }
    return EffectResult::kOk;
}

 
EffectResult leichen::priority(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !has_stars(ctx, a.owner)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    ElfPet& me = ctx->getPet(owner);
    const int flags = leichen_flags_of(me);
     
     
     
    if (me.soulMark.id == kMarkId && (flags & kFlagPrioNext) && ((flags >> 8) & 0xFF) == (ctx->roundCount & 0xFF)) {
         
        ctx->ws.preemptive_level[owner] += lei_db_at(lei_host_row(ctx, owner), 2, 1);
        leichen_set_flags(me, flags & ~kFlagPrioNext);
        bump_storage_int_local(ctx, audit_key_of(owner, 16));
    }
    if (leichen_awaken_active(me, ctx->roundCount)) {
         
        ctx->ws.preemptive_level[owner] += 1;        
         
         
         
         
         
         
         
        ctx->ws.priority_nullified[1 - owner] = true;
        ctx->ws.must_crit[owner] = true;             
         
         
        ctx->ws.must_hit_grant[owner] = true;        
    }
    return EffectResult::kOk;
}

 
EffectResult leichen::settle(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !has_stars(ctx, a.owner)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    ElfPet& me = ctx->getPet(owner);
     
    const int awaken_end = leichen_awaken_end_of(me);
    if (awaken_end > 0) {
        if (ctx->roundCount >= awaken_end) {
             
             
            leichen_set_state(me, kLeiChenResetState);
            leichen_set_awaken_end(me, 0);
            ctx->ignore_pp[owner] = false;
            set_storage_int_local(ctx, audit_key_of(owner, 9), 3);
        }
        return EffectResult::kOk;
    }
    const int state = leichen_state_of(me);
    if (leichen_seq_len(state) < kLeiChenSlotCount) {
        return EffectResult::kOk;    
    }
     
    bool zhen = false;
    for (const auto& order : kZhenAwakenOrders) {
        bool match = true;
        for (int i = 0; i < kLeiChenSlotCount; ++i) {
            if (leichen_seq_slot(state, i) != order[i]) {
                match = false;
                break;
            }
        }
        if (match) {
            zhen = true;
            break;
        }
    }
    set_storage_int_local(ctx, audit_key_of(owner, 6), zhen ? 1 : 0);
    if (zhen) {
         
        if (g_core && g_core->dispel_active_anomalies) {
            const int n = g_core->dispel_active_anomalies(ctx, owner);
            set_storage_int_local(ctx, audit_key_of(owner, 11), n);
        }
        if (g_core && g_core->clear_stat_drops) {
            const int n = g_core->clear_stat_drops(ctx, owner);
            set_storage_int_local(ctx, audit_key_of(owner, 12), n);
        }
         
        constexpr int star_rounds = 3;
        const int awaken_rounds = me.soulMark.id == kMarkId
            ? lei_db_at(lei_host_row(ctx, owner), 0, star_rounds) : star_rounds;
        const int end_round = ctx->roundCount + awaken_rounds;
        leichen_set_awaken_end(me, end_round);
        set_storage_int_local(ctx, audit_key_of(owner, 7), 1);
        set_storage_int_local(ctx, audit_key_of(owner, 8), end_round);
        set_storage_int_local(ctx, audit_key_of(owner, 9), 1);
         
         
         
         
        ctx->ignore_pp[owner] = true;
        set_storage_int_local(ctx, audit_key_of(owner, 17), 1);
         
        const int immune_rounds = awaken_rounds + 1;    
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                             0,  immune_rounds, kHandleAnomaly,
                             true, EffectScope::ON_STAGE,
                             0,  me.soulMark.id,
                            ImmunityTier::Ancient);
        ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                             0,  immune_rounds, kHandleStatDrop,
                             true, EffectScope::ON_STAGE,
                             0,  me.soulMark.id,
                            ImmunityTier::Modern);
    } else {
         
        if (g_core && g_core->heal_amount) {
            const int max_hp = std::max(1, me.numericalBase[NumericalPropertyIndex::HP]);
            const int before = me.hp;
            g_core->heal_amount(ctx, owner, max_hp);    
            set_storage_int_local(ctx, audit_key_of(owner, 10), me.hp - before);
        }
        leichen_set_state(me, kLeiChenResetState);
        set_storage_int_local(ctx, audit_key_of(owner, 9), 2);
    }
    return EffectResult::kOk;
}

SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &leichen::arm,
                         false,  false, SoulScope::ROSTER,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &leichen_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &leichen::priority,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_OLD_ROUND_END_2, &leichen::settle,
                         false,  false, SoulScope::STAGE,
                         true)});
