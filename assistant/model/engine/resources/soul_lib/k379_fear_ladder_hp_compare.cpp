 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1381;
constexpr int kFearId = static_cast<int>(AbnormalStatusId::Fear);
constexpr int kAuditChanceKeyBase = 990379000;    
constexpr int kWiredKeyBase = 990379100;          

 
struct K379Runtime {
    int fear_streak = 0;     
    int heal_round = -1;     
};

K379Runtime& k379_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K379Runtime{};
    }
    return std::any_cast<K379Runtime&>(storage[kMarkId]);
}

 
struct HostRow {
    const std::vector<int>* db = nullptr;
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
EffectResult k379_1381_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->plugin_storage.count(kWiredKeyBase + owner)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(kWiredKeyBase + owner, 1);

    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int opp = 1 - owner;
            if (c->getPet(opp).hp <= 0) {
                return;
            }
            int base_pct = 40;
            {
                const int slot = c->find_pet_with_soulmark(owner, kMarkId);
                if (slot >= 0 && slot <= 5) {
                    const auto& db =
                        c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
                    if (!db.empty() && db[0] > 0) {
                        base_pct = db[0];
                    }
                }
            }
            K379Runtime& rt = k379_runtime(c, owner);
             
            int pct = base_pct;
            for (int i = 0; i < rt.fear_streak && pct < 100; ++i) {
                pct *= 2;
            }
            if (pct > 100) {
                pct = 100;
            }
            c->plugin_storage[kAuditChanceKeyBase + owner] = pct;    
            const ApplyAnomalyResult res = g_core->apply_anomaly_checked(
                c, opp, kFearId, random_anomaly_duration(), owner, pct,
                ChanceSource::SoulMark);
            if (anomaly_triggered(res)) {
                rt.fear_streak = 0;    
            } else {
                ++rt.fear_streak;      
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k379_1381_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    K379Runtime& rt = k379_runtime(ctx, owner);
    const int my_hp = ctx->getPet(owner).hp;
    const int foe_hp = ctx->getPet(1 - owner).hp;
    if (my_hp > foe_hp) {
        const int amp = db_at(row, 1, 0);
        if (amp > 0) {
            ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);
        }
        rt.heal_round = -1;
    } else if (my_hp < foe_hp) {
        rt.heal_round = ctx->roundCount;    
    } else {
        rt.heal_round = -1;    
    }
    return EffectResult::kOk;
}

 
EffectResult k379_1381_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    K379Runtime& rt = k379_runtime(ctx, owner);
    if (rt.heal_round < 0 || rt.heal_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    rt.heal_round = -1;
    const HostRow row = host_row(ctx, a, kMarkId);
    const int heal_div = db_at(row, 2, 0);
    if (heal_div <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(ctx->getPet(owner));
    const int heal = max_hp / heal_div;
    if (heal > 0) {
        (void)g_core->heal_amount(ctx, owner, heal);
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k379_1381_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k379_1381_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k379_1381_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
