 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 1231;
constexpr int kWiredBase = 990370000;    
constexpr int kCondBase = 990370010;     
constexpr int kBurnCode = static_cast<int>(AbnormalStatusId::Burn);    

 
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

 
bool opp_has_stat_drop(BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return true;
        }
    }
    return false;
}

 
void flag_write(BattleContext* ctx, int base, int key, int value) {
    ctx->plugin_storage.insert_or_assign(
        static_cast<unsigned long long>(base + key), std::any{value});
}

int flag_read(const BattleContext* ctx, int base, int key) {
    const auto it = ctx->plugin_storage.find(
        static_cast<unsigned long long>(base + key));
    return it != ctx->plugin_storage.end() ? any_int_or(it->second, 0) : 0;
}

 
EffectResult k370_1231_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
    ctx->grant_immunity(a.owner, ImmunityType::STAT_DROP, coverage_all(),
                        0, 0, 123101, true, EffectScope::ON_STAGE,
                        0, kMarkId, ImmunityTier::Modern);
     
    const unsigned long long wired = kWiredBase + a.owner;
    if (ctx->plugin_storage.count(wired)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(wired, 1);
    const int owner = a.owner;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            if (flag_read(c, kCondBase, c->roundCount) == 0) {
                return;    
            }
             
            int slot = c->find_pet_with_soulmark(owner, kMarkId);
            if (slot < 0 || slot > 5) {
                return;
            }
            const std::vector<int>& db =
                c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
            const int pct = !db.empty() ? db[0] : 50;
            if (pct <= 0) {
                return;    
            }
            (void)g_core->apply_anomaly_checked(c, 1 - owner, kBurnCode,
                                                random_anomaly_duration(), owner,
                                                pct, ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k370_1231_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->pp_reduce) {
        return EffectResult::kOk;
    }
    if (a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(a.owner);
    const HostRow row = host_row(ctx, a, kMarkId);
    const int pp_high = db_at(row, 3, 1);    
    const int pp_low = db_at(row, 2, 2);     

     
    flag_write(ctx, kCondBase, ctx->roundCount,
               opp_has_stat_drop(ctx, opp) ? 0 : 1);

     
    ElfPet& self = ctx->getPet(a.owner);
    if (self.hp > 0) {
        const int max_hp = resolve_pet_max_hp(self);
        if (self.hp * 2 > max_hp && pp_high > 0) {
            (void)g_core->pp_reduce(ctx, opp, pp_high);
        } else if (self.hp * 2 < max_hp && pp_low > 0) {
            (void)g_core->pp_reduce(ctx, opp, pp_low);
        }
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k370_1231_enter,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k370_1231_round_start,
                         false,  false, SoulScope::STAGE,
                         true)});
