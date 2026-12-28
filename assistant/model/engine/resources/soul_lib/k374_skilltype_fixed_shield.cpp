 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 752;
constexpr int kAttackChanceSite = 0;
constexpr int kAttributeChanceSite = 1;
constexpr int kWiredBase = 990374000;        
constexpr int kShieldSource = 990374100;     
constexpr int kShieldLifeBase = 990374200;   

 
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

 
EffectResult k374_752_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const unsigned long long wired = kWiredBase + a.owner;
    if (ctx->plugin_storage.count(wired)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired, 1);

    const HostRow row = host_row(ctx, a, kMarkId);
    const int atk_pct = db_at(row, 0, 50);
    const int fixed_amt = db_at(row, 1, 300);
    const int attr_pct = db_at(row, 2, 50);
    const int shield_amt = db_at(row, 3, 300);
    const int burn_code = db_at(row, 4, 2);
    if (atk_pct <= 0 && attr_pct <= 0) {
        return EffectResult::kOk;    
    }
    const int owner = a.owner;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, atk_pct, fixed_amt, attr_pct, shield_amt, burn_code](
            BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core) {
                return;
            }
            if (ev.actor != owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
             
            auto compensate_burn = [&]() {
                if (g_core->apply_anomaly_checked && burn_code > 0) {
                    (void)g_core->apply_anomaly_checked(
                        c, 1 - owner, burn_code, random_anomaly_duration(), owner,
                        100, ChanceSource::SoulMark);
                }
            };
            if (!ev.used_attribute) {
                 
                if (atk_pct <= 0 || !g_core->fixed_damage) {
                    return;
                }
                const int foe = 1 - owner;
                if (roll_soul_percent(*c, kMarkId, kAttackChanceSite, owner, foe, atk_pct)) {
                    (void)g_core->fixed_damage(c, foe, fixed_amt);
                } else {
                    compensate_burn();
                }
                return;
            }
             
            if (attr_pct <= 0) {
                return;
            }
            if (roll_soul_percent(*c, kMarkId, kAttributeChanceSite, owner, owner, attr_pct)) {
                ElfPet& self = c->getPet(owner);
                 
                self.shield_bank_.add(ShieldBank::kSoulShieldPriority, shield_amt,
                                      kShieldSource,  1);
                self.shield_bank_.refresh_source(kShieldSource, shield_amt);
                 
                 
                c->plugin_storage.insert_or_assign(
                    static_cast<unsigned long long>(kShieldLifeBase + owner),
                    std::any{2});
            } else {
                compensate_burn();
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k374_752_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const unsigned long long key = kShieldLifeBase + a.owner;
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return EffectResult::kOk;    
    }
    int life = any_int_or(it->second, 0);
    if (life <= 0) {
        return EffectResult::kOk;
    }
    --life;
    if (life <= 0) {
         
        int slot = a.host_slot;
        if (slot < 0 || slot > 5) {
            slot = ctx->find_pet_with_soulmark(a.owner, kMarkId);
        }
        if (slot >= 0 && slot <= 5) {
            ctx->seerRobot[a.owner].elfPets[slot].shield_bank_.refresh_source(
                kShieldSource, 0);
        }
        ctx->plugin_storage.erase(key);
    } else {
        it->second = std::any{life};
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k374_752_enter,
                         false,  true, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_END, &k374_752_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
