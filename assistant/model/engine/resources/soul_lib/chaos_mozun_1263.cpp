 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <entities/skills.h>

namespace {

constexpr int kChaosMozunMarkId = 1263;

struct ChaosMozunRuntime {
    int entry_count = 0;               
    bool battle_start_done = false;    
    bool watcher_registered = false;   
    bool next_round_boost = false;     
};

 
 
 
 
auto mark_arg_reader(const EffectArgs& args) {
    return [args](int idx, int fallback) {
        return (args.int_args && args.int_count > idx) ? args.int_args[idx] : fallback;
    };
}

void attach_random(BattleContext* ctx, int owner, int prob, int count,
                   const std::vector<int>& pool) {
    g_core->attach_random_anomalies(ctx, 1 - owner, pool, count, prob, owner,
                                    ChanceSource::SoulMark);
}

 
EffectResult soulmark_1263_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_pet_with_soulmark(owner, kChaosMozunMarkId);
    if (host_slot < 0) {
        return EffectResult::kOk;
    }
    const auto arg = mark_arg_reader(args);

    ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
     
     
     
     
    const std::vector<int>& db = host.soulMark.args.owned_int_args;
    const int prob_first = db.size() > 0 ? db[0] : arg(3, 100);
    const int count_first = db.size() > 1 ? db[1] : arg(4, 1);
    const int prob_later = db.size() > 2 ? db[2] : arg(5, 100);
    const int count_later = db.size() > 3 ? db[3] : arg(6, 1);
    const int threshold = db.size() > 4 ? db[4] : arg(7, 280);
    const int prob_dmg = db.size() > 5 ? db[5] : arg(8, 100);
    const int count_dmg = db.size() > 6 ? db[6] : arg(9, 1);
    auto& storage = host.soulmark_storage;
    if (!storage.count(kChaosMozunMarkId)) {
        storage[kChaosMozunMarkId] = ChaosMozunRuntime{};
    }
    ChaosMozunRuntime& rt = std::any_cast<ChaosMozunRuntime&>(storage[kChaosMozunMarkId]);

     
     
    if (!rt.battle_start_done && ctx->on_stage[owner] == host_slot) {
        rt.battle_start_done = true;
        rt.entry_count = 1;
        attach_random(ctx, owner, prob_first, count_first, anomaly_pool_control());
    }

    if (rt.watcher_registered) {
        return EffectResult::kOk;
    }
    rt.watcher_registered = true;

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
         false,
        [owner, host_slot, prob_first, count_first, prob_later, count_later](
            BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || wctx->on_stage[owner] != host_slot
                || wctx->is_vanished(owner, host_slot)) {
                return;
            }
            auto& st = wctx->seerRobot[owner].elfPets[host_slot].soulmark_storage;
            if (!st.count(kChaosMozunMarkId)) {
                return;
            }
            ChaosMozunRuntime& rt = std::any_cast<ChaosMozunRuntime&>(st[kChaosMozunMarkId]);
            ++rt.entry_count;
            if (rt.entry_count == 1) {
                attach_random(wctx, owner, prob_first, count_first, anomaly_pool_control());
            } else {
                attach_random(wctx, owner, prob_later, count_later, anomaly_pool_all());
            }
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, host_slot, threshold, prob_dmg, count_dmg](BattleContext* wctx,
                                                           const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.target == owner) {
                return;
            }
             
            if (wctx->on_stage[owner] != host_slot || wctx->is_vanished(owner, host_slot)) {
                return;
            }
            const ElfPet& host = wctx->seerRobot[owner].elfPets[host_slot];
            if (host.hp <= 0) {
                return;
            }
             
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            auto& st = wctx->seerRobot[owner].elfPets[host_slot].soulmark_storage;
            if (!st.count(kChaosMozunMarkId)) {
                return;
            }
            ChaosMozunRuntime& rt = std::any_cast<ChaosMozunRuntime&>(st[kChaosMozunMarkId]);
            const int raw = wctx->ws.raw_attack_damage[owner];    
            if (ev.amount > 0 && raw > threshold) {
                attach_random(wctx, owner, prob_dmg, count_dmg, anomaly_pool_all());
            } else if (raw < threshold) {
                rt.next_round_boost = true;    
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult zero_attack(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    auto& pet = ctx->getPet(owner);
    if (pet.soulMark.id != kChaosMozunMarkId || pet.hp <= 0 ||
        ctx->skill_use_seq[owner] == ctx->ws.skill_use_seq_round_start[owner] ||
        ctx->ws.skill_type_view[owner] == static_cast<int>(SkillType::Attribute) ||
        ctx->ws.round_taken_attack_damage[1 - owner] != 0) {
        return EffectResult::kOk;
    }
    auto it = pet.soulmark_storage.find(kChaosMozunMarkId);
    if (it != pet.soulmark_storage.end())
        std::any_cast<ChaosMozunRuntime&>(it->second).next_round_boost = true;
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_1263_move_right_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_pet_with_soulmark(owner, kChaosMozunMarkId);
    if (host_slot < 0) {
        return EffectResult::kOk;
    }
    auto& st = ctx->seerRobot[owner].elfPets[host_slot].soulmark_storage;
    if (!st.count(kChaosMozunMarkId)) {
        return EffectResult::kOk;
    }
    ChaosMozunRuntime& rt = std::any_cast<ChaosMozunRuntime&>(st[kChaosMozunMarkId]);
    if (!rt.next_round_boost) {
        return EffectResult::kOk;
    }
    rt.next_round_boost = false;    
     
    if (ctx->on_stage[owner] != host_slot || ctx->is_vanished(owner, host_slot)
        || ctx->seerRobot[owner].elfPets[host_slot].hp <= 0) {
        return EffectResult::kOk;
    }
     
    if (ctx->roundChoice[owner][0] == 1  ) {
        const int idx = ctx->roundChoice[owner][1];
        if (idx >= 0 && idx < static_cast<int>(ctx->getPet(owner).skills.size())
            && ctx->getPet(owner).skills[static_cast<std::size_t>(idx)].type
                   != SkillType::Attribute) {
            ctx->ws.preemptive_level[owner] += 1;
        }
    }
    ctx->ws.must_crit[owner] = true;    
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kChaosMozunMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1263_arm,
                               false,  false, SoulScope::ROSTER,
                               true),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &zero_attack, false, false, SoulScope::STAGE, true),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &zero_attack, false, false, SoulScope::STAGE, true),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_1263_move_right_boost,
                               false,  false, SoulScope::ROSTER,
                               true)});
