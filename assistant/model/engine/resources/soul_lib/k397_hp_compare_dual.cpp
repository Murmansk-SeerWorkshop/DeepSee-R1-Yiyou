 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "next_round_immunity.h"
#include "../damage_amp.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1139 = 1139;
constexpr int kMark897 = 897;
constexpr int kMark947 = 947;
constexpr int kMark1149 = 1149;

constexpr int k897SealHandle = 89701;     
constexpr int k947ImmuneHandle = 94701;   
constexpr int k1149Wired = 990397200;     
constexpr int kFearCode = static_cast<int>(AbnormalStatusId::Fear);    

 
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

int flag_of(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
 
int hp_branch(BattleContext* ctx, int owner) {
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(1 - owner);
    if (self.hp <= 0 || foe.hp <= 0) {
        return 0;
    }
    if (self.hp > foe.hp) {
        return 1;
    }
    if (self.hp < foe.hp) {
        return 2;
    }
    return 0;
}

 

 
EffectResult k397_1139_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1139)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1139);
    const int amp_pct = db_at(row, 0, 50);
    const int reduce_pct = db_at(row, 1, 50);
    const int branch = hp_branch(ctx, a.owner);
    if (branch == 1 && amp_pct > 0) {
        ctx->ws.damage_add_pct[a.owner] += static_cast<float>(amp_pct);
    } else if (branch == 2 && reduce_pct > 0) {
        ctx->ws.damage_reduce_add[a.owner][0] += reduce_pct;
    }
    return EffectResult::kOk;
}

 
 
EffectResult k397_1139_death(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1139)) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[a.owner];
    if (ctx->seerRobot[a.owner].elfPets[slot].hp > 0) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - a.owner;
    if (g_core && g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts(ctx, opp);    
    }
    if (g_core && g_core->pp_zero_slot) {
        const HostRow row = host_row(ctx, a, kMark1139);
        const int count = db_at(row, 2, 3);
         
         
         
        bool picked[5] = {false, false, false, false, false};
        int done = 0;
        int guard = 0;
        while (done < count && guard < 100) {
            ++guard;
            const int sk_slot = choose_soul_range(*ctx, kMark1139, 0, a.owner, opp, 0, 4);
            if (picked[sk_slot]) {
                continue;    
            }
            picked[sk_slot] = true;
            if (g_core->pp_zero_slot(ctx, opp, sk_slot, a.owner) ==
                PpReduceResult::SUCCESS) {
                ++done;
            }
        }
    }
    return EffectResult::kOk;
}

 

 
EffectResult k397_897_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark897)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark897);
    const int dodge_pct = db_at(row, 0, 50);
    const int branch = hp_branch(ctx, a.owner);
    if (branch == 2) {
        if (dodge_pct > 0) {
            ctx->ws.dodge_rate[a.owner] = dodge_pct / 100.0f;
        }
    } else if (branch == 1 && g_core && g_core->seal_skill) {
         
         
        (void)g_core->seal_skill(ctx,  a.owner,  1 - a.owner,
                                  k897SealHandle,
                                  true,  false,
                                  0,  1,
                                  true,  -1,
                                 EffectScope::ON_STAGE,  false,
                                  100,  false);
    }
    return EffectResult::kOk;
}

 

 
EffectResult k397_947_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark947)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark947);
    const int amp_pct = db_at(row, 0, 100);
    if (hp_branch(ctx, a.owner) == 1 && amp_pct > 0) {
        amp_extra(ctx, a.owner, amp_pct);
    }
    return EffectResult::kOk;
}

 
EffectResult k397_947_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark947)) {
        return EffectResult::kOk;
    }
    if (hp_branch(ctx, a.owner) != 2) {
        return EffectResult::kOk;
    }
    grant_next_anomaly_immunity(ctx, a.owner, 1, k947ImmuneHandle, kMark947, true);
    return EffectResult::kOk;
}

 

 
EffectResult k397_1149_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int wired = k1149Wired + owner;
    if (ctx->plugin_storage.count(wired)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(wired, 1);
    const HostRow row = host_row(ctx, a, kMark1149);
    const int fear_pct = db_at(row, 2, 50);
    if (fear_pct <= 0) {
        return EffectResult::kOk;    
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, fear_pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1149)) {
                return;
            }
            (void)g_core->apply_anomaly_checked(c, 1 - owner, kFearCode,
                                                random_anomaly_duration(), owner,
                                                fear_pct, ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k397_1149_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1149)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1149);
    const int high_pct = db_at(row, 0, 40);
    const int low_pct = db_at(row, 1, 60);
    const int branch = hp_branch(ctx, a.owner);
    if (branch == 1 && high_pct > 0) {
        ctx->ws.dodge_rate[a.owner] = high_pct / 100.0f;
    } else if (branch == 2 && low_pct > 0) {
        ctx->ws.dodge_rate[a.owner] = low_pct / 100.0f;
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMark1139, {SOUL_NODE(State::BATTLE_ROUND_START, &k397_1139_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVER_DEATH, &k397_1139_death,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_SECOND_MOVER_DEATH, &k397_1139_death,
                               false,  false, SoulScope::STAGE,
                               true)});
SOUL_PROGRAM(kMark897, {SOUL_NODE(State::BATTLE_ROUND_START, &k397_897_round_start,
                               false,  false, SoulScope::STAGE,
                               true)});
SOUL_PROGRAM(kMark947, {SOUL_NODE(State::BATTLE_ROUND_START, &k397_947_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                        SOUL_NODE(State::BATTLE_ROUND_END, &k397_947_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});
SOUL_PROGRAM(kMark1149, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k397_1149_enter,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k397_1149_round_start,
                                false,  false, SoulScope::STAGE,
                                true)});
