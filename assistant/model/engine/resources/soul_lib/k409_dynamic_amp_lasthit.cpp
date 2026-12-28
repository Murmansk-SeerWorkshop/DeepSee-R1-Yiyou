 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../damage_amp.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1398 = 1398;
constexpr int kMark1006 = 1006;

constexpr int kOwnerStride = 16;    

 
constexpr int k1398Base = 1013980000;
constexpr int k1398AmpAudit = 0;    

constexpr int k1006Base = 1010060000;
constexpr int k1006Wired = 0;         
constexpr int k1006LastDmg = 1;       
constexpr int k1006DoubleUntil = 2;   
constexpr int k1006ParaWin = 3;       
constexpr int k1006ParaAudit = 4;     

 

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

 
const std::vector<int>* live_row_db(BattleContext* ctx, int owner, int mark_id) {
    if (!ctx || owner < 0 || owner > 1 || ctx->on_stage[owner] < 0
        || ctx->on_stage[owner] > 5) {
        return nullptr;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.soulMark.id != mark_id) {
        return nullptr;
    }
    return &host.soulMark.args.owned_int_args;
}

int live_db_at(const std::vector<int>* db, int idx, int fallback) {
    if (db && idx >= 0 && idx < static_cast<int>(db->size())) {
        return (*db)[static_cast<std::size_t>(idx)];
    }
    return fallback;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

void erase_int(BattleContext* ctx, int key) {
    ctx->plugin_storage.erase(key);
}

 

 
 
EffectResult k409_1398_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1398)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1398);
    const int step_pct = db_at(row, 0, 1);     
    const int amp_per_step = db_at(row, 1, 2);   
    const int gate_denom = db_at(row, 2, 3);   
    erase_int(ctx, k1398Base + owner * kOwnerStride + k1398AmpAudit);   
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (step_pct <= 0 || amp_per_step <= 0 || max_hp <= 0 || self.hp <= 0
        || self.hp >= max_hp) {
        return EffectResult::kOk;    
    }
     
    const int steps = (max_hp - self.hp) * 100 / (max_hp * step_pct);
    if (steps <= 0) {
        return EffectResult::kOk;
    }
    int amp = steps * amp_per_step;
     
    if (gate_denom > 0 && self.hp * gate_denom < max_hp) {
        amp *= 2;
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);
    write_int(ctx, k1398Base + owner * kOwnerStride + k1398AmpAudit, amp);
    return EffectResult::kOk;
}

 

 
EffectResult k409_1006_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1006Base + owner * kOwnerStride;
    if (read_int(ctx, base + k1006Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1006Wired, 1);
     
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1006) || c->is_boss_challenge) {
                return;
            }
            const int pct = live_db_at(live_row_db(c, owner, kMark1006), 0, 50);
            if (pct <= 0) {
                return;
            }
            const int ledger = read_int(c, k1006Base + owner * kOwnerStride
                                             + k1006LastDmg);
            const int attach = ledger * pct / 100;
            if (attach > 0) {
                g_core->deal_pink_damage(c, c->opponent(owner), attach,
                                         DamageKind::FIXED, owner);
            }
        });
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1006) || c->is_boss_challenge) {
                return;
            }
            if (read_int(c, k1006Base + owner * kOwnerStride + k1006ParaWin) != 1) {
                return;    
            }
            const int pct = live_db_at(live_row_db(c, owner, kMark1006), 2, 50);
            write_int(c, k1006Base + owner * kOwnerStride + k1006ParaAudit,
                      pct);    
            (void)g_core->apply_anomaly_checked(
                c, c->opponent(owner), static_cast<int>(AbnormalStatusId::Paralysis),
                random_anomaly_duration(), owner, pct, ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult k409_1006_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1006)) {
        return EffectResult::kOk;
    }
    const int base = k1006Base + owner * kOwnerStride;
    erase_int(ctx, base + k1006ParaWin);    
    const int until = read_int(ctx, base + k1006DoubleUntil);
    if (until > 0) {
        if (until == ctx->roundCount) {
            amp_extra(ctx, owner, 100);    
            write_int(ctx, base + k1006ParaWin, 1);
        }
        erase_int(ctx, base + k1006DoubleUntil);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult k409_1006_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1006)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1006);
    const int low_gate = db_at(row, 1, 300);    
    const int raw = ctx->ws.raw_attack_damage[owner];
    write_int(ctx, k1006Base + owner * kOwnerStride + k1006LastDmg, raw);
    if (low_gate > 0 && raw < low_gate) {    
        write_int(ctx, k1006Base + owner * kOwnerStride + k1006DoubleUntil,
                  ctx->roundCount + 1);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMark1398, {SOUL_NODE(State::BATTLE_ROUND_START, &k409_1398_round_start,
                               false,  false, SoulScope::STAGE,
                               true)});
SOUL_PROGRAM(kMark1006, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k409_1006_arm,
                               false,  true, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k409_1006_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k409_1006_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});
