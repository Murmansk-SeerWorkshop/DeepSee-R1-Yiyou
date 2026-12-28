 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../entry_window.h"
#include "common.h"
#include "../mistike_runtime.h"

namespace {

constexpr int kMarkId = kMistikeMarkId;

 
struct MistikeRuntime {
    bool watchers_armed = false;
    bool pink_registered = false;
    int entry_round = -1;        
     
    bool boost_armed = false;    
    int boost_slot = -1;         
    int haste_round = -1;        
    int reduce50_round = -1;     
    int entry_handles[3]{};      
    int off_seal_handle = 0;     
    int off_ban_anomaly = 0;     
    int off_ban_drop = 0;        
};

constexpr int kRtKeyBase = kMarkId * 100;    

MistikeRuntime& mist_rt(BattleContext* ctx, int side) {
    auto it = ctx->plugin_storage.find(kRtKeyBase + side);
    if (it == ctx->plugin_storage.end()) {
        it = ctx->plugin_storage.emplace(kRtKeyBase + side, MistikeRuntime{}).first;
    }
    return std::any_cast<MistikeRuntime&>(it->second);
}

int host_slot(BattleContext* ctx, int side) {
    return ctx->find_pet_with_soulmark(side, kMarkId);
}

 
bool she_on_stage(BattleContext* ctx, int side) {
    const int slot = host_slot(ctx, side);
    return slot >= 0 && ctx->on_stage[side] == slot
        && ctx->seerRobot[side].elfPets[slot].hp > 0;
}

int lock_count(BattleContext* ctx, int opp_side, int slot) {
    if (slot < 0) {
        return 0;
    }
    return get_mark_count(ctx->seerRobot[opp_side].elfPets[slot], mistike_lock_name());
}

void set_lock_count(BattleContext* ctx, int opp_side, int slot, int n) {
    if (slot < 0) {
        return;
    }
    mistike_publish_lock_slot(ctx->plugin_storage, opp_side, n > 0 ? slot : -1);
    ElfPet& pet = ctx->seerRobot[opp_side].elfPets[slot];
    if (n <= 0) {
        remove_mark(pet, mistike_lock_name());
    } else {
        Mark* mark = find_mark(pet, mistike_lock_name());
        if (mark) {
            mark->count = n;
        } else {
            pet.marks.emplace_back(0, mistike_lock_name(), n);    
        }
    }
    mistike_publish_locks(ctx->plugin_storage, opp_side, std::max(0, n));
    mistike_sync_hit_level(ctx, opp_side);
}

 
 
uint64_t action_window_coverage() {
    uint64_t cov = 0;
    for (int s = static_cast<int>(State::BATTLE_FIRST_ACTION_START);
         s <= static_cast<int>(State::BATTLE_FIRST_AFTER_ACTION_END); ++s) {
        cov |= (1ULL << (s + 1));
    }
    for (int s = static_cast<int>(State::BATTLE_SECOND_ACTION_START);
         s <= static_cast<int>(State::BATTLE_SECOND_AFTER_ACTION_END); ++s) {
        cov |= (1ULL << (s + 1));
    }
    return cov;
}

 
 
 
void grant_entry_bans(BattleContext* ctx, int side, int opp, MistikeRuntime& st) {
    st.entry_handles[0] = ctx->rule_center_.grant_skill_ban( side,  kMarkId,
                                       opp,  2, st.entry_round,
                                      EffectScope::TEAM);
    st.entry_handles[1] = ctx->rule_center_.grant_attach_ban(side, kMarkId, opp, RuleCenter::kAttachBanAnomaly,
                                       action_window_coverage(),  2, st.entry_round,
                                       EffectScope::TEAM);
    st.entry_handles[2] = ctx->rule_center_.grant_attach_ban(side, kMarkId, opp, RuleCenter::kAttachBanStatDrop,
                                       action_window_coverage(),  2, st.entry_round,
                                       EffectScope::TEAM);
}

 
void sync_lock_period_bans(BattleContext* ctx, int side, int opp, MistikeRuntime& st) {
    const bool active = !she_on_stage(ctx, side) && lock_count(ctx, opp, mistike_pub_lock_slot(ctx->plugin_storage, opp)) > 0;
    if (active) {
        st.off_seal_handle = ctx->rule_center_.grant_skill_ban(
            side,  kMarkId * 10 + 1, opp,  0, ctx->roundCount,
            EffectScope::TEAM);
        st.off_ban_anomaly = ctx->rule_center_.grant_attach_ban(
            side, kMarkId * 10 + 1, opp, RuleCenter::kAttachBanAnomaly,
            action_window_coverage(),  0, ctx->roundCount, EffectScope::TEAM);
        st.off_ban_drop = ctx->rule_center_.grant_attach_ban(
            side, kMarkId * 10 + 1, opp, RuleCenter::kAttachBanStatDrop,
            action_window_coverage(),  0, ctx->roundCount, EffectScope::TEAM);
    } else {
        if (st.off_seal_handle) ctx->rule_center_.revoke(st.off_seal_handle);
        if (st.off_ban_anomaly) ctx->rule_center_.revoke(st.off_ban_anomaly);
        if (st.off_ban_drop) ctx->rule_center_.revoke(st.off_ban_drop);
        st.off_seal_handle = st.off_ban_anomaly = st.off_ban_drop = 0;
    }
}

 
void sync_presence(BattleContext* ctx, int side, int opp, MistikeRuntime& st) {
    const int lock_slot = mistike_pub_lock_slot(ctx->plugin_storage, opp);
    if (lock_slot >= 0 && ctx->on_stage[opp] != lock_slot) {
        set_lock_count(ctx, opp, lock_slot, 0);    
    }
    const bool here = she_on_stage(ctx, side);
    if (!here || (st.boost_slot >= 0 && ctx->on_stage[opp] != st.boost_slot)) {
        st.boost_armed = false;
        st.boost_slot = -1;
    }
    if (!here) {
        for (int& handle : st.entry_handles) {
            if (handle) ctx->rule_center_.revoke(handle);
            handle = 0;
        }
        st.haste_round = -1;
        if (st.reduce50_round == ctx->roundCount) {
            ctx->ws.damage_reduce_add[side][3] = 0;    
        }
        st.reduce50_round = -1;
    }
    mistike_sync_hit_level(ctx, opp);
    sync_lock_period_bans(ctx, side, opp, st);
}

 
void register_reduce50_pink(BattleContext* ctx, int side, MistikeRuntime& st) {
    if (st.pink_registered) {
        return;
    }
    st.pink_registered = true;
    ctx->register_pink_damage_effect(
        PinkDamagePhase::REDUCE_EXTRA, side,
        [side](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != side) {
                return;
            }
            MistikeRuntime& s = mist_rt(c, side);
            if (s.reduce50_round != c->roundCount) {
                return;    
            }
            PinkDamageResolved& pink = c->resolvedPink;
            if (pink.target != side || pink.final <= 0) {
                return;
            }
            pink.final /= 2;    
        },
        EffectScope::TEAM);
}

 
EffectResult weaken_before_hit(BattleContext* ctx, const EffectArgs& args) {
    const int side = args.int_args[0], opp = 1 - side;
    if (!she_on_stage(ctx, side)) return EffectResult::kOk;
    MistikeRuntime& st = mist_rt(ctx, side);
     
     
    int changed = 0;
    constexpr int kStatSlots = BattleContext::kAbilityLevelSlotCount;
    const int first = choose_soul_range(*ctx, kMarkId, 0, side, opp, 0, kStatSlots - 1);
     
    ChanceOption remaining[kStatSlots - 1];
    int count = 0;
    for (int slot = 0; slot < kStatSlots; ++slot) {
        if (slot != first) {
            remaining[count++] = {slot, 1};
        }
    }
    const int second = choose_soul_slot(*ctx, kMarkId, 1, side, opp, remaining);
    const int slots[2] = {first, second};
    for (const int stat : slots) {
        if (g_core && g_core->stat_drop
            && g_core->stat_drop(ctx, opp, stat, 1,  side)
                == StatDropResult::SUCCESS) {
            ++changed;
        }
    }
    if (changed == 0) {
         
        st.reduce50_round = ctx->roundCount;
        ctx->ws.damage_reduce_add[side][3] = 50;    
    }
    return EffectResult::kOk;
}

void on_opp_skill_use(BattleContext* ctx, int side) {
    const int opp = 1 - side;
    MistikeRuntime& st = mist_rt(ctx, side);
     
    if (ctx->ws.skill_type_view[opp] != static_cast<int>(SkillType::Attribute)) {
         
        st.haste_round = ctx->roundCount + 1;
    } else {
         
         
        const int max_hp = resolve_pet_max_hp(ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]]);
        if (g_core && g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, opp, max_hp / 3, DamageKind::PERCENT_VALUE, side);
        }
        st.boost_armed = true;
        st.boost_slot = ctx->on_stage[opp];
    }
}

 
 
void on_her_skill_use(BattleContext* ctx, int side) {
    MistikeRuntime& st = mist_rt(ctx, side);
    if (!st.boost_armed) {
        return;
    }
    if (ctx->ws.skill_type_view[side] == static_cast<int>(SkillType::Attribute)) {
        return;    
    }
    ctx->ws.damage_add_pct[side] += 100;    
    st.boost_armed = false;
}

void on_skill_event(BattleContext* ctx, int side, const BattleEvent& ev) {
    if (!ctx || (ev.actor != side && ev.actor != 1 - side)) {
        return;
    }
    if (!she_on_stage(ctx, side)) {
        return;    
    }
    if (ev.actor == 1 - side) {
        on_opp_skill_use(ctx, side);
    } else {
        on_her_skill_use(ctx, side);
    }
}

void arm_watchers(BattleContext* ctx, int side, MistikeRuntime& st) {
    if (st.watchers_armed) {
        return;
    }
    st.watchers_armed = true;
    for (State when : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
        const int foe = 1 - side;
        Effect e(kMarkId, 0, foe, -1, EffectArgs(std::vector<int>{side, foe}), &weaken_before_hit);
        auto node = std::make_unique<ContinuousEffect>(e, when, foe, -1, ctx->roundCount);
        node->source_id_ = kMarkId;
        node->scope_ = EffectScope::TEAM;
        node->once_ = false;
        ctx->register_soulmark_effect(when, foe, std::move(node));
    }
     
     
    for (const EventType type : {EventType::EVENT_HIT, EventType::EVENT_SKILL_INVALID}) {
        ctx->event_center_.register_watcher(
            type, side, ctx->roundCount,
             0,  false,
            [side](BattleContext* c, const BattleEvent& ev) { on_skill_event(c, side, ev); },
            WatcherScope::TEAM);
    }
    for (const EventType type : {EventType::EVENT_ENTER_STAGE, EventType::EVENT_DEATH,
                                 EventType::EVENT_VANISH}) {
        ctx->event_center_.register_watcher(
            type, side, ctx->roundCount,
             0,  false,
            [side](BattleContext* c, const BattleEvent&) {
                if (c) sync_presence(c, side, 1 - side, mist_rt(c, side));
            },
            WatcherScope::TEAM);
    }
}

 
EffectResult mistike_enter_exit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    const int opp = 1 - side;
    MistikeRuntime& st = mist_rt(ctx, side);
    arm_watchers(ctx, side, st);
    register_reduce50_pink(ctx, side, st);

    if (she_on_stage(ctx, side)) {
         
         
        st.entry_round = entry_window::first(ctx);
        grant_entry_bans(ctx, side, opp, st);
    }
    sync_lock_period_bans(ctx, side, opp, st);
    return EffectResult::kOk;
}

 
EffectResult mistike_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    const int opp = 1 - side;
    MistikeRuntime& st = mist_rt(ctx, side);

    sync_presence(ctx, side, opp, st);    

    sync_lock_period_bans(ctx, side, opp, st);

     
    if (st.haste_round == ctx->roundCount) {
        ctx->ws.must_hit_grant[side] = true;
    }
    return EffectResult::kOk;
}

 
 
EffectResult mistike_lock_decay(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
     
    if (side < 0 || side > 1 || ctx->on_stage[side] == ctx->find_mark_in_roster(side, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - side;
    const int slot = mistike_pub_lock_slot(ctx->plugin_storage, opp);
    const int cur = lock_count(ctx, opp, slot);
    if (cur > 0) {
        set_lock_count(ctx, opp, slot, cur - 1);
        sync_lock_period_bans(ctx, side, opp, mist_rt(ctx, side));
    }
    return EffectResult::kOk;
}

 
EffectResult mistike_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    MistikeRuntime& st = mist_rt(ctx, side);
    if (st.haste_round == ctx->roundCount) {
        ctx->ws.preemptive_level[side] += 1;
    }
    return EffectResult::kOk;
}

 
EffectResult mistike_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    const int opp = 1 - side;
    MistikeRuntime& st = mist_rt(ctx, side);
    if (st.entry_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
     
     
     
    if (ctx->roundChoice[opp][0] == 1  ) {
        return EffectResult::kOk;
    }
    const int cur = lock_count(ctx, opp, ctx->on_stage[opp]);
    const int add = std::min(2, kMistikeLockCap - cur);
    if (add <= 0) {
        return EffectResult::kOk;    
    }
    set_lock_count(ctx, opp, ctx->on_stage[opp], cur + add);    
    sync_lock_period_bans(ctx, side, opp, st);
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &mistike_enter_exit,
                               false,  true, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &mistike_round_start,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &mistike_move_right,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &mistike_round_end,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, &mistike_lock_decay,
                               false,  false, SoulScope::ROSTER)});
