 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 790;
constexpr int kPreempt1Fallback = 2;    
constexpr int kLockHpFallback = 1;      
constexpr int kPreempt2Fallback = 2;    
constexpr int kDenomFallback = 3;       
constexpr int kFear = static_cast<int>(AbnormalStatusId::Fear);    

 
struct K365Runtime {
    int entry_round = -1;     
    int low_hp_round = -1;    
    int lethal_round = -1;    
    bool lock_consumed = false;    
    bool watchers_armed = false;
};

K365Runtime& k365_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K365Runtime{};
    }
    return std::any_cast<K365Runtime&>(storage[kMarkId]);
}

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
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

 
bool is_attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

 
EffectResult k365_790_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K365Runtime& rt = k365_runtime(ctx, owner);
    rt.entry_round = ctx->roundCount;    
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (rt.watchers_armed) {
        return EffectResult::kOk;
    }
    rt.watchers_armed = true;

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.actor == owner) {
                return;
            }
            K365Runtime& run = k365_runtime(c, owner);
            ElfPet& self = c->getPet(owner);
            if (self.hp != 0 || run.lock_consumed) {
                return;
            }
            if (run.entry_round != c->roundCount) {
                return;    
            }
            int slot = c->find_pet_with_soulmark(owner, kMarkId);
            if (slot < 0 || slot > 5) {
                return;
            }
            const auto& db =
                c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
            int lock_hp = kLockHpFallback;
            if (db.size() > 1 && db[1] > 0) {
                lock_hp = db[1];
            }
            run.lock_consumed = true;    
            run.lethal_round = c->roundCount;
            self.hp = lock_hp;           
        },
        WatcherScope::TEAM);

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly) {
                return;
            }
             
            if (ev.target != owner || ev.actor < 0 || ev.actor > 1 ||
                ev.actor == owner) {
                return;
            }
            const K365Runtime& run = k365_runtime(c, owner);
            if (run.low_hp_round != c->roundCount) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId) ||
                !is_attack_damage_event(ev)) {
                return;
            }
            (void)g_core->apply_anomaly(c, ev.actor, kFear,
                                        random_anomaly_duration(), owner);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k365_790_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& opp = ctx->getPet(ctx->opponent(owner));
    if (self.hp > 0 && opp.hp > 0 && self.hp < opp.hp) {
        k365_runtime(ctx, owner).low_hp_round = ctx->roundCount;
    }
    return EffectResult::kOk;
}

 
EffectResult k365_790_move_right_1(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K365Runtime& rt = k365_runtime(ctx, owner);
    if (rt.low_hp_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int preempt = db_at(row, 0, kPreempt1Fallback);
    if (preempt > 0) {
        ctx->ws.preemptive_level[owner] += preempt;
    }
    return EffectResult::kOk;
}

 
EffectResult k365_790_move_right_2(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K365Runtime& rt = k365_runtime(ctx, owner);
     
    if (rt.lethal_round < 0 || rt.lethal_round != ctx->roundCount - 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int preempt = db_at(row, 2, kPreempt2Fallback);
    if (preempt > 0) {
        ctx->ws.preemptive_level[owner] += preempt;
    }
    return EffectResult::kOk;
}

 
EffectResult k365_790_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core ||
        !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K365Runtime& rt = k365_runtime(ctx, owner);
     
    if (rt.lethal_round < 0 || rt.lethal_round != ctx->roundCount - 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int denom = db_at(row, 3, kDenomFallback);
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    const ElfPet& opp = ctx->getPet(ctx->opponent(owner));
    const int fixed = resolve_pet_max_hp(opp) / denom;
    if (fixed > 0) {
        (void)g_core->deal_pink_damage(ctx, ctx->opponent(owner), fixed,
                                       DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k365_790_arm,
                         false,  true, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_START, &k365_790_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k365_790_move_right_1,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k365_790_move_right_2,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k365_790_skill_effect,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k365_790_skill_effect,
                         false,  false, SoulScope::STAGE,
                         false)});
