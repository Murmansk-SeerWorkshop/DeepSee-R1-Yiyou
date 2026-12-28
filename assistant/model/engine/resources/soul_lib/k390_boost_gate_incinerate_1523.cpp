 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1523;
constexpr int kIncinerate = static_cast<int>(AbnormalStatusId::Incinerate);   
constexpr int kWiredKeyBase = 990390000;    
constexpr int kModeKeyBase = 990390100;     
constexpr int kOppAbnKeyBase = 990390200;   

 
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

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
bool opp_has_boost(BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            return true;
        }
    }
    return false;
}

 
bool has_any_active_anomaly(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

 
EffectResult k390_1523_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked ||
        !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(kModeKeyBase + owner);       
    ctx->plugin_storage.erase(kOppAbnKeyBase + owner);     
    const int wired_key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired_key, 1);
    const HostRow row = host_row(ctx, a, kMarkId);
    const int burn_rate = db_at(row, 0, 100);
    const int fixed_rate = db_at(row, 2, 25);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, burn_rate, fixed_rate](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core ||
                !g_core->apply_anomaly_checked || !g_core->deal_pink_damage ||
                !g_core->heal_amount) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (!d.isRed || d.final <= 0) {
                return;
            }
             
            if (d.defenderId == owner && read_int(c, kModeKeyBase + owner) == 1) {
                (void)g_core->apply_anomaly_checked(
                    c, d.attackerId, kIncinerate, random_anomaly_duration(), owner,
                    burn_rate, ChanceSource::SoulMark);
            }
             
            if (d.attackerId == owner) {
                int fixed = d.final * fixed_rate / 100;
                if (fixed <= 0) {
                    return;    
                }
                (void)g_core->deal_pink_damage(c, 1 - owner, fixed,
                                               DamageKind::FIXED, owner);
                if (read_int(c, kOppAbnKeyBase + owner) == 1) {
                    (void)g_core->heal_amount(c, owner, fixed);    
                }
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k390_1523_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = 1 - owner;
     
    write_int(ctx, kModeKeyBase + owner, opp_has_boost(ctx, opp) ? 2 : 1);
    write_int(ctx, kOppAbnKeyBase + owner, has_any_active_anomaly(ctx, opp) ? 1 : 0);
    return EffectResult::kOk;
}

 
EffectResult k390_1523_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (read_int(ctx, kModeKeyBase + a.owner) == 2) {
        ctx->ws.must_crit[a.owner] = true;    
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k390_1523_enter,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k390_1523_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k390_1523_fmr,
                         false,  false, SoulScope::STAGE,
                         true)});
