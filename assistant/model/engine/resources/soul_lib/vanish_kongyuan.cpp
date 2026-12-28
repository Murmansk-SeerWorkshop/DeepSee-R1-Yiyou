 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "life119.hpp"
#include "../absorb.h"
#include <numerical-calculation/calculation.h>
#include "../kongyuan_runtime.h"

 
 
namespace {
bool kongyuan_decode_int(const std::any& stored, DecodedValue& out) {
    try {
        std::snprintf(out.text, sizeof(out.text), "%d", std::any_cast<int>(stored));
        return true;
    } catch (...) {
        return false;
    }
}
}   
STATE_DISPLAY_FN(21751000, "空妄诗章篇数(方0)", kongyuan_decode_int);
STATE_DISPLAY_FN(21751001, "空妄诗章篇数(方1)", kongyuan_decode_int);

namespace {

constexpr int kKongYuanMarkId = 2175;
constexpr int kMaxPoems = 12;    
constexpr int kViewLevelSlots = BattleContext::kAbilityLevelSlotCount;    

 
 
constexpr int kPoemEffectFirst = 2086;
constexpr int kPoemEffectLast = 2090;

 
 
 
 
 
 
 
 
 
struct KongYuanState {
    int poems = 0;                   
    int defeats = 0;                 
    int protected_round = -1;      
    bool first_death_used = false;   
     
     
     
    bool poem_exempt = false;

     
     
    bool view_clamped = false;
    int clamp_slot = -1;                                      
    int clamped_self[kViewLevelSlots] = {};
    int clamped_opp[kViewLevelSlots] = {};

     
     
     
    bool xi_reduce_pending = false;
    int xi_reduce_slot = -1;    
};

 
 
KongYuanState& kongyuan_state_at(BattleContext* ctx, int owner, int slot) {
    auto& storage = ctx->seerRobot[owner].elfPets[slot].soulmark_storage;
    auto it = storage.find(kKongYuanMarkId);
    if (it == storage.end()) {
        it = storage.emplace(kKongYuanMarkId, KongYuanState{}).first;
    }
    auto& state = std::any_cast<KongYuanState&>(it->second);
    if (auto flag = life119::take_spent(storage)) {
        state.first_death_used = state.poem_exempt = *flag;
        state.protected_round = -1;
    }
    return state;
}

 
 
KongYuanState* kongyuan_state(BattleContext* ctx, int owner) {
    const int slot = ctx->find_pet_with_soulmark(owner, kKongYuanMarkId);
    if (slot < 0) {
        return nullptr;
    }
    return &kongyuan_state_at(ctx, owner, slot);
}

 
bool* armed_flag(BattleContext* ctx, int owner, int salt) {
    auto& storage = ctx->plugin_storage;
    const int key = kKongYuanMarkId * 1000 + owner * 10 + salt;
    auto it = storage.find(key);
    if (it == storage.end()) {
        it = storage.emplace(key, false).first;
    }
    return &std::any_cast<bool&>(it->second);
}

 
 
 
 
constexpr int kKongYuanClauseSlot = 4;

 
 
 
bool kongyuan_used_bound_slot(BattleContext* ctx, int owner) {
    constexpr int kActionSelectSkill = 1;
    return ctx->roundChoice[owner][0] == kActionSelectSkill
        && ctx->roundChoice[owner][1] == kKongYuanClauseSlot;
}

 
 
 
void kongyuan_publish_poems(BattleContext* ctx, int owner, const KongYuanState& st) {
    kongyuan::kongyuan_publish_poems(ctx->plugin_storage, owner, st.poems);
}

 
 
 
 
 
void kongyuan_apply_poem_commands(BattleContext* ctx, int owner, KongYuanState& st) {
    int& target = kongyuan::kongyuan_slot(ctx->plugin_storage, kongyuan::kPoemsTargetBase + owner);
    int& add = kongyuan::kongyuan_slot(ctx->plugin_storage, kongyuan::kPoemsAddBase + owner);
    if (target <= 0 && add <= 0) {
        return;
    }
    if (target > st.poems) {
        st.poems = std::min(target, kMaxPoems);
    }
    if (add > 0 && st.poems < kMaxPoems) {
        st.poems = std::min(kMaxPoems, st.poems + add);
    }
    target = 0;
    add = 0;
    kongyuan_publish_poems(ctx, owner, st);
}

 
 
void kongyuan_vanish_one(BattleContext* ctx, int owner, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return;
    }
    if (ctx->is_vanished(side, slot) || ctx->seerRobot[side].elfPets[slot].hp > 0) {
        return;    
    }
    const int holder = ctx->find_pet_with_soulmark(owner, kKongYuanMarkId);
    if (holder < 0) {
        return;    
    }
    ElfPet& victim = ctx->seerRobot[side].elfPets[slot];
    const int victim_max = resolve_pet_max_hp(victim);    
    if (!g_core || !g_core->vanish_spirit
        || g_core->vanish_spirit(ctx, side, slot, owner) != VanishResult::VANISHED) {
        return;
    }
    KongYuanState* st = kongyuan_state(ctx, owner);
    if (!st) {
        return;    
    }
    if (st->poems < kMaxPoems) {
        ++st->poems;    
        kongyuan_publish_poems(ctx, owner, *st);    
    }
    const int own_max = resolve_pet_max_hp(ctx->seerRobot[owner].elfPets[holder]);
    const int gain = std::min(victim_max / 10, own_max / 10);
    if (gain > 0 && g_core->raise_max_hp_flat) {
         
        const int cap = g_core->raise_max_hp_flat(ctx, owner, holder, gain);
        auto& pet = ctx->seerRobot[owner].elfPets[holder];
        if (cap > 0) pet.hp = std::min(cap, pet.hp + gain);
    }
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

constexpr int kClauseSlotSan = 0;    
constexpr int kClauseSlotPo = 1;     
constexpr int kClauseSlotYi = 2;     
constexpr int kClauseSlotXi = 3;     

 
 
constexpr int kPoPpUsabilityId = kKongYuanMarkId * 10;
 
constexpr int kXiOppAttackReducePct = 40;
constexpr int kXiDrainPctOfMaxHp = 40;

 
 
 
bool kongyuan_used_slot(BattleContext* ctx, int owner, int slot) {
    constexpr int kActionSelectSkill = 1;    
    return ctx && owner >= 0 && owner <= 1
        && ctx->roundChoice[owner][0] == kActionSelectSkill
        && ctx->roundChoice[owner][1] == slot;
}

 
int kongyuan_host(BattleContext* ctx, int owner) {
    return ctx ? ctx->find_pet_with_soulmark(owner, kKongYuanMarkId) : -1;
}

 
bool kongyuan_clause_active(BattleContext* ctx, int owner, int slot) {
    const int holder = kongyuan_host(ctx, owner);
    if (holder < 0 || ctx->on_stage[owner] != holder) {
        return false;    
    }
    return kongyuan_used_slot(ctx, owner, slot);
}

 
 
 
 
 
 
 
void kongyuan_sync_po_pp_visibility(BattleContext* ctx, int owner) {
    const int holder = kongyuan_host(ctx, owner);
    if (holder < 0) {
        return;    
    }
    const bool on_stage = (ctx->on_stage[owner] == holder);
    auto& skills = ctx->seerRobot[owner].elfPets[holder].skills;
    for (std::size_t i = 0; i < skills.size(); ++i) {
        skills[i].register_usability_effect(kPoPpUsabilityId,
                                           SkillUsabilityEffectType::IgnorePP,
                                           on_stage && static_cast<int>(i) == kClauseSlotPo);
    }
}

 
 
 
void kongyuan_revoke_xi_reduce(BattleContext* ctx, int owner, KongYuanState& st) {
    st.xi_reduce_pending = false;
    if (owner >= 0 && owner <= 1 && st.xi_reduce_slot >= 0 && st.xi_reduce_slot < 4) {
        ctx->ws.damage_reduce_add[owner][st.xi_reduce_slot] = 0;
        st.xi_reduce_slot = -1;
    }
}

 
EffectResult soulmark_2175_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    (void)kongyuan_state(ctx, owner);    

    if (!*armed_flag(ctx, owner, 0)) {
        *armed_flag(ctx, owner, 0) = true;
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.type != EventType::EVENT_DEATH || ev.slot < 0) {
                    return;
                }
                 
                if (ev.actor == owner && ev.target == 1 - owner
                    && kongyuan_used_bound_slot(c, owner)) {
                     
                    const int holder = c->find_pet_with_soulmark(owner, kKongYuanMarkId);
                    if (holder >= 0 && c->on_stage[owner] == holder) {
                        ++kongyuan_state_at(c, owner, holder).defeats;
                        if (g_core && g_core->reduce_max_hp_pct) {
                            g_core->reduce_max_hp_pct(c, owner, holder,  20,  1);
                        }
                    }
                }
                 
                if (ev.slot != c->on_stage[ev.target]) {
                    kongyuan_vanish_one(c, owner, ev.target, ev.slot);
                }
            },
            WatcherScope::TEAM);
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount, 0, false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (ev.actor < 0 || ev.actor > 1) return;
                const int old = c->prev_on_stage_slot[ev.actor];
                if (old != c->on_stage[ev.actor]) kongyuan_vanish_one(c, owner, ev.actor, old);
            }, WatcherScope::TEAM);
    }

    if (!*armed_flag(ctx, owner, 1)) {
        *armed_flag(ctx, owner, 1) = true;
         
         
         
         
        ctx->register_default_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [owner](BattleContext* c, int bucket_owner) {
                if (bucket_owner != owner || !onstage_has_soul_mark(c, owner, kKongYuanMarkId)) {
                    return;
                }
                const KongYuanState* st = kongyuan_state(c, owner);
                if (!st || st->defeats <= 0) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                    return;
                }
                 
                const int pct = 10 * st->defeats;
                d.addPct += pct;
                d.final = checked_pct_mul(d.final, pct, "空元之铭·卪");
            });
        ctx->register_default_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [owner](BattleContext* c, int bucket_owner) {
                if (bucket_owner != owner || !onstage_has_soul_mark(c, owner, kKongYuanMarkId)) {
                    return;
                }
                const KongYuanState* st = kongyuan_state(c, owner);
                if (!st || st->defeats <= 0) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                    return;
                }
                const int pct = std::min(10 * st->defeats, 100);
                d.reduce_general(pct);    
            });
    }

     
    if (g_core && g_core->register_death_interceptor) {
        DeathInterceptor ic;
        ic.source_effect_id = kKongYuanMarkId;
        ic.owner = owner;
        ic.sees_hp_consume = false;    
        ic.fn = [owner](BattleContext* c, int side, int slot, int, DefeatCause cause) -> bool {
            if (!c || side != owner) {
                return false;
            }
             
             
            if (c->seerRobot[side].elfPets[slot].soulMark.id != kKongYuanMarkId) {
                return false;
            }
             
             
            KongYuanState& st = kongyuan_state_at(c, side, slot);
            if (st.first_death_used) {
                if (st.protected_round != c->roundCount || cause != DefeatCause::DAMAGE ||
                    c->on_stage[owner] != slot || c->currentState > State::BATTLE_SECOND_MOVER_DEATH)
                    return false;
                c->getPet(owner).hp = 1;
                return true;
            }
            st.protected_round = c->roundCount;
            st.first_death_used = true;
            st.poems = 0;    
            kongyuan_publish_poems(c, side, st);
             
            st.poem_exempt = true;
             
             
            if (c->on_stage[owner] == slot) {
                g_core->dispel_active_anomalies(c, owner);
                c->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                   0,  1,
                                   kKongYuanMarkId * 10 + 3);
            }
            c->seerRobot[side].elfPets[slot].hp = 1;    
            return true;
        };
        g_core->register_death_interceptor(ctx, ic);
    }

     
     
     
     
     
    {
        kongyuan_sync_po_pp_visibility(ctx, owner);
        const int holder_now = kongyuan_host(ctx, owner);
        if (holder_now >= 0 && ctx->on_stage[owner] != holder_now) {
            kongyuan_revoke_xi_reduce(ctx, owner, kongyuan_state_at(ctx, owner, holder_now));
        }
    }

    if (!*armed_flag(ctx, owner, 2)) {
        *armed_flag(ctx, owner, 2) = true;
         
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount, 0, false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (ev.actor != 1-owner || ev.used_attribute) return;
                if (auto *st=kongyuan_state(c, owner); st && st->xi_reduce_pending) {
                    st->xi_reduce_pending=false;
                }
            },
            WatcherScope::TEAM);
         
        for (auto type : {EventType::EVENT_TAKE_DAMAGE, EventType::EVENT_SKILL_INVALID,
                          EventType::EVENT_ATTACK_BLOCKED}) {
            ctx->event_center_.register_watcher(type, owner, ctx->roundCount, 0, false,
                [owner](BattleContext* c, const BattleEvent& ev) {
                    if (ev.actor != 1-owner || (ev.type==EventType::EVENT_TAKE_DAMAGE &&
                        ev.damage_kind!=int(DamageKind::NORMAL))) return;
                    auto* st=kongyuan_state(c,owner);
                    if (st && !st->xi_reduce_pending && st->xi_reduce_slot>=0)
                        kongyuan_revoke_xi_reduce(c,owner,*st);
                },WatcherScope::TEAM);
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult soulmark_2175_sweep(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int holder = ctx->find_pet_with_soulmark(owner, kKongYuanMarkId);
    if (holder < 0) {
        return EffectResult::kOk;    
    }
     
     
     
     
    {
        KongYuanState& st = kongyuan_state_at(ctx, owner, holder);
        st.view_clamped = false;
        st.clamp_slot = -1;
         
         
        kongyuan_apply_poem_commands(ctx, owner, st);
    }
    kongyuan_publish_poems(ctx, owner, kongyuan_state_at(ctx, owner, holder));
    for (int side = 0; side <= 1; ++side) {
        for (int slot = 0; slot < 6; ++slot) {
            if (slot == ctx->on_stage[side]) {
                continue;    
            }
            kongyuan_vanish_one(ctx, owner, side, slot);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_2175_decay(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int holder = ctx->find_pet_with_soulmark(owner, kKongYuanMarkId);
    if (holder < 0 || holder != ctx->on_stage[owner]) {
        return EffectResult::kOk;    
    }
    if (!kongyuan_state_at(ctx, owner, holder).first_death_used) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->reduce_max_hp_flat) {
        g_core->reduce_max_hp_flat(ctx, owner, holder,  200,  1);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
int kongyuan_selected_poem_effect(BattleContext* ctx, int owner) {
    constexpr int kActionSelectSkill = 1;    
    if (!ctx || owner < 0 || owner > 1 || ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return -1;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return -1;
    }
    for (const auto& rec : skills[static_cast<std::size_t>(slot)].rawEffectRecords) {
        if (rec.effect_id >= kPoemEffectFirst && rec.effect_id <= kPoemEffectLast) {
            return rec.effect_id;
        }
    }
    return -1;
}

 
 
 
 
 
 
 
bool kongyuan_poem_node_registered(const BattleContext* ctx, int owner) {
    const TimedBucketMap& buckets = ctx->skills_effects.all();
    for (const auto& [state, per_owner] : buckets) {
        if (state != State::BATTLE_FIRST_EXTRA_ACTION
            && state != State::BATTLE_SECOND_EXTRA_ACTION) {
            continue;
        }
        for (const auto& [key, eff] : per_owner[owner]) {
            (void)key;
            if (!eff) {
                continue;
            }
            const int id = eff->getEffectId();
            if (id >= kPoemEffectFirst && id <= kPoemEffectLast) {
                return true;
            }
        }
    }
    return false;
}

 
 
 
 
 
bool kongyuan_foe_has_control_anomaly(const BattleContext* ctx, int foe) {
    if (!ctx || foe < 0 || foe > 1) {
        return false;
    }
    const auto& ends = ctx->abnormal_status_end_round[foe];
    for (std::size_t id = 0; id < ends.size(); ++id) {
        if (ctx->roundCount < ends[id]
            && is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            return true;
        }
    }
    return false;
}

 
 
 
 
bool kongyuan_declare_side_is_first(const BattleContext* ctx) {
    if (!ctx) {
        return false;
    }
    const int v = static_cast<int>(ctx->currentState);
    return v >= static_cast<int>(State::BATTLE_FIRST_ACTION_START)
        && v <= static_cast<int>(State::BATTLE_FIRST_MOVER_DEATH);
}

EffectResult soulmark_2175_poem_declare(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    const int holder = ctx->find_pet_with_soulmark(owner, kKongYuanMarkId);
    if (holder < 0 || ctx->on_stage[owner] != holder) {
        return EffectResult::kOk;
    }
    const int poem_id = kongyuan_selected_poem_effect(ctx, owner);
    if (poem_id < 0) {
        return EffectResult::kOk;    
    }
    if (!kongyuan_poem_node_registered(ctx, owner)) {
        return EffectResult::kOk;    
    }
    KongYuanState& st = kongyuan_state_at(ctx, owner, holder);
     
     
     
     
    kongyuan_apply_poem_commands(ctx, owner, st);
     
     
     
     
     
    switch (poem_id) {
        case 2087:
            if (!kongyuan_foe_has_control_anomaly(ctx, 1 - owner)) {
                return EffectResult::kOk;
            }
            break;
        case 2088:
            if (!ctx->has_round_effects(1 - owner)) {
                return EffectResult::kOk;
            }
            break;
        case 2089:
            if (!kongyuan_declare_side_is_first(ctx)) {
                return EffectResult::kOk;    
            }
            break;
        default:
            break;    
    }
    if (!st.poem_exempt) {
        if (st.poems <= 0) {
            return EffectResult::kOk;    
        }
        --st.poems;    
        kongyuan_publish_poems(ctx, owner, st);
    }
     
    ctx->declare_extra_action(owner);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult soulmark_2175_clause_san_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!kongyuan_clause_active(ctx, owner, kClauseSlotSan)) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += 1;
     
     
    auto& ws = ctx->ws;
    constexpr auto speed = NumericalPropertyIndex::SPEED;
    for (int side : {owner, 1 - owner}) {
        const int level = ws.view_levels[side][static_cast<int>(speed)];
        if (side == owner ? level < 0 : level > 0) {
            ws.speed_ignore_points[side] += ws.getTempAbilityValue(side, speed)
                                          - ws.battle_attrs[side][speed];
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult soulmark_2175_clause_san_clamp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!kongyuan_clause_active(ctx, owner, kClauseSlotSan)) {
        return EffectResult::kOk;
    }
    const int holder = ctx->on_stage[owner];    
    KongYuanState& st = kongyuan_state_at(ctx, owner, holder);
    if (st.view_clamped) {
        return EffectResult::kOk;    
    }
    st.view_clamped = true;
    st.clamp_slot = holder;
    for (int i = 0; i < kViewLevelSlots; ++i) {
        st.clamped_self[i] = ctx->ws.view_levels[owner][i];
        st.clamped_opp[i] = ctx->ws.view_levels[1 - owner][i];
         
        if (ctx->ws.view_levels[owner][i] < 0) {
            ctx->ws.view_levels[owner][i] = 0;
        }
        if (ctx->ws.view_levels[1 - owner][i] > 0) {
            ctx->ws.view_levels[1 - owner][i] = 0;
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_2175_clause_san_restore(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
     
    KongYuanState* st = nullptr;
    const int holder = kongyuan_host(ctx, owner);
    if (holder >= 0) {
        st = &kongyuan_state_at(ctx, owner, holder);
    } else {
         
        for (int slot = 0; slot < 6; ++slot) {
            auto& storage = ctx->seerRobot[owner].elfPets[slot].soulmark_storage;
            auto it = storage.find(kKongYuanMarkId);
            if (it == storage.end()) {
                continue;
            }
            auto* cand = &std::any_cast<KongYuanState&>(it->second);
            if (cand->view_clamped) {
                st = cand;
                break;
            }
        }
    }
    if (!st || !st->view_clamped) {
        return EffectResult::kOk;
    }
    st->view_clamped = false;
    for (int i = 0; i < kViewLevelSlots; ++i) {
        ctx->ws.view_levels[owner][i] = st->clamped_self[i];
        ctx->ws.view_levels[1 - owner][i] = st->clamped_opp[i];
    }
    st->clamp_slot = -1;
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult soulmark_2175_clause_po_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    kongyuan_sync_po_pp_visibility(ctx, owner);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult soulmark_2175_clause_po_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!kongyuan_clause_active(ctx, owner, kClauseSlotPo)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->pp_reduce) {
        if (g_core->pp_reduce(ctx, 1 - owner, 1) == PpReduceResult::SUCCESS && g_core->pp_restore) {
            g_core->pp_restore(ctx, owner, 1, false);
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult soulmark_2175_clause_yi_dispel(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!kongyuan_clause_active(ctx, owner, kClauseSlotYi)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->dispel_active_anomalies) {
        g_core->dispel_active_anomalies(ctx, owner);
    }
    return EffectResult::kOk;
}

 
void apply_xi_reduction(BattleContext* ctx, int owner, KongYuanState& st) {
    int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
    if (st.xi_reduce_slot < 0 || slots[st.xi_reduce_slot] != kXiOppAttackReducePct) {
         
        st.xi_reduce_slot = -1;
        for (int i = 0; i < 4; ++i) {
            if (slots[i] == 0) {
                st.xi_reduce_slot = i;
                break;
            }
        }
        if (st.xi_reduce_slot < 0) {
            return;    
        }
    }
    slots[st.xi_reduce_slot] = kXiOppAttackReducePct;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult soulmark_2175_clause_xi_after(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!kongyuan_clause_active(ctx, owner, kClauseSlotXi)) {
        return EffectResult::kOk;
    }
    const int holder = ctx->on_stage[owner];
    const int target = 1 - owner;
    KongYuanState& st = kongyuan_state_at(ctx, owner, holder);

     
    (void)absorb_hp::take(ctx, owner, target,
                          resolve_pet_max_hp(ctx->getPet(target)) * kXiDrainPctOfMaxHp / 100,
                          DamageKind::PERCENT_VALUE);

     
    st.xi_reduce_pending = true;
    apply_xi_reduction(ctx, owner, st);
    return EffectResult::kOk;
}

 
EffectResult soulmark_2175_clause_xi_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int holder = kongyuan_host(ctx, owner);
    if (holder < 0 || ctx->on_stage[owner] != holder) {
        return EffectResult::kOk;    
    }
    KongYuanState& st = kongyuan_state_at(ctx, owner, holder);
    if (!st.xi_reduce_pending) {
        return EffectResult::kOk;
    }
    apply_xi_reduction(ctx, owner, st);
    return EffectResult::kOk;
}

 
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    SOUL_PROGRAM(kKongYuanMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2175_arm,
                          false,  false, SoulScope::ROSTER),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_2175_sweep,
                          false,  false, SoulScope::ROSTER),
          
         SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &soulmark_2175_decay,
                          false,  false, SoulScope::ROSTER),
         SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION_END, &soulmark_2175_poem_declare,
                          false,  false, SoulScope::ROSTER),
          
          
          
         SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION_END, &soulmark_2175_poem_declare,
                          false,  false, SoulScope::ROSTER),
          
         SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_2175_clause_san_priority,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_2175_clause_san_clamp,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_2175_clause_san_clamp,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &soulmark_2175_clause_san_restore,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &soulmark_2175_clause_san_restore,
                          false,  false, SoulScope::STAGE),
          
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_2175_clause_po_pp,
                          false,  true, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_FIRST_ON_SKILL_HIT, &soulmark_2175_clause_po_drain,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_SECOND_ON_SKILL_HIT, &soulmark_2175_clause_po_drain,
                          false,  false, SoulScope::STAGE),
          
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_2175_clause_yi_dispel,
                          false,  false, SoulScope::STAGE),
          
         SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &soulmark_2175_clause_xi_after,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &soulmark_2175_clause_xi_after,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_2175_clause_xi_round_start,
                          false,  false, SoulScope::STAGE)});

}   
