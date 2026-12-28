 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1725;

 
constexpr int kWiredKeyBase = 990384000;    
constexpr int kSnapKeyBase = 990384100;     
constexpr int kNextPctKeyBase = 990384200;  
constexpr int kReviveUntilKeyBase = 990384300;   

 
struct K384Revive {
    int used = 0;
};

K384Revive& k384_revive(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K384Revive{};
    }
    return std::any_cast<K384Revive&>(storage[kMarkId]);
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

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
EffectResult k384_1725_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->revive_pet) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);

     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            int pct = read_int(c, kNextPctKeyBase + owner);
            const int until = read_int(c, kReviveUntilKeyBase + owner);
            if (until > 0 && c->roundCount < until) {
                const int slot = c->find_pet_with_soulmark(owner, kMarkId);
                if (slot >= 0 && slot <= 5) {
                    const auto& db =
                        c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
                    if (db.size() > 5 && db[5] > pct) {
                        pct = db[5];
                    }
                }
            }
            if (pct <= 0) {
                return;
            }
            d.reduce_general(pct);
        });

     
    const HostRow row = host_row(ctx, a, kMarkId);
    const int roll_pct = db_at(row, 3, 50);
    const int win_len = db_at(row, 4, 3);
    const int bench_amt = db_at(row, 6, 300);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, roll_pct, win_len, bench_amt](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || !g_core || !g_core->revive_pet) {
                return;
            }
            ElfPet& self = wctx->getPet(owner);
            if (self.hp > 0) {
                return;    
            }
            K384Revive& rt = k384_revive(wctx, owner);
            if (rt.used >= 1) {
                return;    
            }
            rt.used = 1;
            if (roll_soul_percent(*wctx, kMarkId, 0, owner, owner, roll_pct)) {
                 
                g_core->revive_pet(wctx, owner, wctx->on_stage[owner],
                                   resolve_pet_max_hp(self));
                write_int(wctx, kReviveUntilKeyBase + owner,
                          wctx->roundCount + win_len);
            } else {
                 
                for (int i = 0; i < 6; ++i) {
                    if (i == wctx->on_stage[owner]) {
                        continue;
                    }
                    ElfPet& mate = wctx->seerRobot[owner].elfPets[i];
                    if (mate.hp <= 0) {
                        continue;    
                    }
                    const int cap = resolve_pet_max_hp(mate);
                    mate.hp = (bench_amt >= 5000) ? cap
                                                  : std::min(mate.hp + bench_amt, cap);
                }
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k384_1725_snap(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    write_int(ctx, kSnapKeyBase + a.owner, ctx->getPet(a.owner).hp);
    return EffectResult::kOk;
}

 
EffectResult k384_1725_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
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
    const HostRow row = host_row(ctx, a, kMarkId);
    const int heal_denom = db_at(row, 0, -1);
    const int gate_denom = db_at(row, 1, 2);
    const int mitigate_pct = db_at(row, 2, 50);
    ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    const int snap = read_int(ctx, kSnapKeyBase + owner);
    const int hp_at_end = self.hp;    
                                      

     
    if (heal_denom > 0 && snap > 0 && self.hp < snap) {
        (void)g_core->heal_amount(ctx, owner, max_hp / heal_denom);
    }
     
    write_int(ctx, kNextPctKeyBase + owner,
              hp_at_end < max_hp / gate_denom ? mitigate_pct : 0);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k384_1725_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k384_1725_snap,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k384_1725_snap,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k384_1725_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
