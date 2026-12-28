 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

#include "../leichen_runtime.h"

namespace {

constexpr int kThunderReleaseId = static_cast<int>(AbnormalStatusId::ThunderRelease);
constexpr int k2571DeclKeyBase = 1025711000;    
constexpr int k2571AuditBase = 1025710000;      
constexpr int k2572AuditBase = 1025720000;
constexpr int k2573AuditBase = 1025730000;
constexpr int k568RiderRoundBase = 1025680000;    

 
 
 
inline int audit_key_of(int base, int owner, int slot) { return base + owner * 32 + slot; }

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

 
int leilian_bucket_acting_side(const BattleContext* ctx) {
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

 
void leilian_arm_defeat_gate(BattleContext* ctx, int effect_id, int self,
                             std::vector<int> payload, EffectFn probe) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(effect_id, 0, self, -1, EffectArgs(payload), probe);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = effect_id;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
}

 
 
 
 
 
 
 
 
 
inline int leichen2571_decl_value(int caster_slot, int target_slot) {
    return (1 << 6) | ((caster_slot & 0x07) << 3) | (target_slot & 0x07);
}
inline bool leichen2571_decl_armed(int v) { return (v >> 6) & 0x01; }
inline int leichen2571_decl_caster(int v) { return (v >> 3) & 0x07; }
inline int leichen2571_decl_target(int v) { return v & 0x07; }

void leichen2571_clear_decl(BattleContext* c, int owner) {
    c->plugin_storage.erase(k2571DeclKeyBase + owner);
    set_storage_int_local(c, audit_key_of(k2571AuditBase, owner, 2), 0);
}

void leilian_2571_install(BattleContext* ctx, int owner) {
    const int key = 1025711200 + owner;    
    if (ctx->plugin_storage.count(key)) {
        return;
    }
    ctx->plugin_storage.emplace(key, 1);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || !g_core || !g_core->force_hp_to_zero) {
                return;
            }
            const auto decl = c->plugin_storage.find(k2571DeclKeyBase + owner);
            if (decl == c->plugin_storage.end()) {
                return;    
            }
            const int v = leichen_int_or(decl->second, 0);
            if (!leichen2571_decl_armed(v)) {
                return;
            }
            if (ev.used_attribute) {
                return;    
            }
             
            if (c->on_stage[owner] != leichen2571_decl_caster(v)) {
                return;
            }
             
            const int opp = 1 - owner;
            if (c->on_stage[opp] != leichen2571_decl_target(v)) {
                return;
            }
            ElfPet& target = c->getPet(opp);
            if (target.hp <= 0) {
                return;    
            }
             
            c->plugin_storage.erase(decl);
            set_storage_int_local(c, audit_key_of(k2571AuditBase, owner, 2), 0);
            set_storage_int_local(c, audit_key_of(k2571AuditBase, owner, 4), target.hp);
            (void)g_core->force_hp_to_zero(c, opp, owner);
            bump_storage_int_local(c, audit_key_of(k2571AuditBase, owner, 3));
        },
        WatcherScope::TEAM);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || (ev.actor != owner && ev.actor != 1 - owner)) {
                return;
            }
            const auto decl = c->plugin_storage.find(k2571DeclKeyBase + owner);
            if (decl == c->plugin_storage.end()) {
                return;
            }
            const int v = leichen_int_or(decl->second, 0);
            if (!leichen2571_decl_armed(v)) {
                return;
            }
            const int enter_slot = c->on_stage[ev.actor];
            if (ev.actor == owner && enter_slot != leichen2571_decl_caster(v)) {
                leichen2571_clear_decl(c, owner);    
                bump_storage_int_local(c, audit_key_of(k2571AuditBase, owner, 14));
            } else if (ev.actor == 1 - owner && enter_slot != leichen2571_decl_target(v)) {
                leichen2571_clear_decl(c, owner);    
                bump_storage_int_local(c, audit_key_of(k2571AuditBase, owner, 14));
            }
        },
        WatcherScope::TEAM);
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || (ev.target != owner && ev.target != 1 - owner)) {
                return;
            }
            const auto decl = c->plugin_storage.find(k2571DeclKeyBase + owner);
            if (decl == c->plugin_storage.end()) {
                return;
            }
            const int v = leichen_int_or(decl->second, 0);
            if (!leichen2571_decl_armed(v)) {
                return;
            }
            if ((ev.target == owner && ev.slot == leichen2571_decl_caster(v))
                || (ev.target == 1 - owner && ev.slot == leichen2571_decl_target(v))) {
                leichen2571_clear_decl(c, owner);    
                bump_storage_int_local(c, audit_key_of(k2571AuditBase, owner, 14));
            }
        },
        WatcherScope::TEAM);
}

 
EffectResult leilian_568_round_end(BattleContext* c, const EffectArgs& a);

EffectResult leilian_2571_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int me = a.int_args[0];
    if (me < 0 || me > 1 || leilian_bucket_acting_side(c) != me) {
        return EffectResult::kOk;
    }
    if (c->getPet(1 - me).hp <= 0) {
         
        set_storage_int_local(c, audit_key_of(k2571AuditBase, me, 9), 1);
        return EffectResult::kOk;
    }
    ElfPet& me_pet = c->getPet(me);
    const int popped = leichen_pop_last(me_pet);
    set_storage_int_local(c, audit_key_of(k2571AuditBase, me, 1), popped);
    if (popped < 0) {
        set_storage_int_local(c, audit_key_of(k2571AuditBase, me, 9), 2);
        return EffectResult::kOk;    
    }
     
    c->plugin_storage[k2571DeclKeyBase + me] =
        leichen2571_decl_value(c->on_stage[me], c->on_stage[1 - me]);
    set_storage_int_local(c, audit_key_of(k2571AuditBase, me, 2), 1);
    bump_storage_int_local(c, audit_key_of(k2571AuditBase, me, 0));
    set_storage_int_local(c, audit_key_of(k2571AuditBase, me, 9), 0);
    return EffectResult::kOk;
}

 
EffectResult leilian_2572_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int me = a.int_args[0];
    if (me < 0 || me > 1 || leilian_bucket_acting_side(c) != me) {
        return EffectResult::kOk;
    }
    if (c->getPet(1 - me).hp > 0) {
        set_storage_int_local(c, audit_key_of(k2572AuditBase, me, 9), 1);
        return EffectResult::kOk;    
    }
    bump_storage_int_local(c, audit_key_of(k2572AuditBase, me, 2));
    if (!g_core || !g_core->apply_anomaly) {
        set_storage_int_local(c, audit_key_of(k2572AuditBase, me, 9), 2);
        return EffectResult::kOk;
    }
     
    const ApplyAnomalyResult r =
        g_core->apply_anomaly(c, me, kThunderReleaseId,  -1, me);
    set_storage_int_local(c, audit_key_of(k2572AuditBase, me, 0), static_cast<int>(r));
     
    const int before = chenlv_of(c->plugin_storage, me);
    chenlv_set(c->plugin_storage, me, before + 1);
    set_storage_int_local(c, audit_key_of(k2572AuditBase, me, 1),
                          chenlv_of(c->plugin_storage, me));
     
     
     
     
     
    if (storage_int_local(c, k568RiderRoundBase + me, -1) != c->roundCount) {
        set_storage_int_local(c, k568RiderRoundBase + me, c->roundCount);
        Effect e(568, 0, me, -1, EffectArgs(std::vector<int>{me}), &leilian_568_round_end);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_END, me,
                                                      2, c->roundCount);
        ce->source_id_ = 568;
        c->register_skill_effect(State::BATTLE_ROUND_END, me, std::move(ce));
        bump_storage_int_local(c, audit_key_of(k2572AuditBase, me, 4));
    }
    set_storage_int_local(c, audit_key_of(k2572AuditBase, me, 9), 0);
    return EffectResult::kOk;
}

 
EffectResult leilian_568_round_end(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int me = a.int_args[0];
    if (me < 0 || me > 1) {
        return EffectResult::kOk;
    }
    const int opp = 1 - me;
    if (g_core && g_core->break_round_effects) {
        (void)g_core->break_round_effects(c, opp);    
    }
    if (g_core && g_core->clear_stat_boosts) {
        (void)g_core->clear_stat_boosts(c, opp);      
    }
    if (g_core && g_core->apply_anomaly) {
        const ApplyAnomalyResult par =
            g_core->apply_anomaly(c, opp, static_cast<int>(AbnormalStatusId::Paralysis),
                                   -1, me);    
         
        set_storage_int_local(c, audit_key_of(k2572AuditBase, me, 5),
                              static_cast<int>(par));
    }
    bump_storage_int_local(c, audit_key_of(k2572AuditBase, me, 6));
    return EffectResult::kOk;
}

}   

 
 
 
 
EffectResult effect_2571_declare_instant_kill(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2571, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2571, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2571, args, "owner 越界");
    bump_storage_int_local(ctx, audit_key_of(k2571AuditBase, owner, 8));
    leilian_2571_install(ctx, owner);
    leilian_arm_defeat_gate(ctx, 2571, owner, {owner}, &leilian_2571_probe);
    return EffectResult::kOk;
}

SKILL_EFFECT(2571, effect_2571_declare_instant_kill)

 
 
 
EffectResult effect_2572_defeat_thunder_chenlv(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2572, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2572, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2572, args, "owner 越界");
    bump_storage_int_local(ctx, audit_key_of(k2572AuditBase, owner, 8));
    leilian_arm_defeat_gate(ctx, 2572, owner, {owner}, &leilian_2572_probe);
    return EffectResult::kOk;
}

SKILL_EFFECT(2572, effect_2572_defeat_thunder_chenlv)

 
 
 
 
EffectResult effect_2573_leichen_power_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2573, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2573, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2573, args, "owner 越界");
    bump_storage_int_local(ctx, audit_key_of(k2573AuditBase, owner, 8));
    ElfPet& me = ctx->getPet(owner);
    const int lit = leichen_lit_count(me, ctx->plugin_storage, owner);
    set_storage_int_local(ctx, audit_key_of(k2573AuditBase, owner, 0), lit);
    if (lit <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2573AuditBase, owner, 9), 1);
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    set_storage_int_local(ctx, audit_key_of(k2573AuditBase, owner, 1), view.value);
    const long long after = static_cast<long long>(view.value) + 160;
    view = static_cast<int>(after);    
    set_storage_int_local(ctx, audit_key_of(k2573AuditBase, owner, 2), view.value);
    set_storage_int_local(ctx, audit_key_of(k2573AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

SKILL_EFFECT(2573, effect_2573_leichen_power_amp)

 
 
 
 
 
 
