 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_fa7053b3_water.h"
#include "pets_a_stage.h"
#include "../gaia_wudao_runtime.h"
#include <effects/continuousEffect.h>

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1950 = 1950;
constexpr int kMark1960 = 1960;
constexpr int kMark2346 = 2346;

constexpr int kOwnerStride = 16;    

 
constexpr int k1950Base = 1019500000;
constexpr int k1950GateAudit = 0;    
constexpr int k1950Wired = 1;        
constexpr int k1950DodgeCnt = 2;     
constexpr int k1950CntAudit = 3;     
constexpr int k1950HealAudit = 4;    
constexpr int k1950DrainAudit = 5;   

constexpr int k1960Base = 1019600000;
constexpr int k1960GateAudit = 0;    
constexpr int k1960Wired = 1;        
constexpr int k1960PctAudit = 2;     
constexpr int k1960RollAudit = 3;    
constexpr int k1960StatAudit = 4;    
constexpr int k1960DrainAudit = 5;   
constexpr int k1960DblCnt = 6;       

constexpr int k2346Base = 1023460000;
constexpr int k2346Myth = 0;         
constexpr int k2346Wired = 1;        
constexpr int k2346RedAudit = 2;     
constexpr int k2346AmpAudit = 3;     
constexpr int k2346HealAudit = 4;    
constexpr int k2346Feather = 5;      
constexpr int k2346FHealAudit = 6;   
constexpr int k2346FUseCnt = 7;      
constexpr int k2346Granted = 8;      

 
constexpr int kPipiIds[] = {10, 3295, 5375, 1400016, 1400700};        
constexpr int kBiBoIds[] = {11, 5376, 1400015};                       
constexpr int kBokeIds[] = {12, 5377, 1400014};                       
constexpr int kPipiPct = 10;
constexpr int kBiBoPct = 11;
constexpr int kBokePct = 12;

constexpr const char* kAuraMarkName = "群辉加护";    
constexpr const char* kMythMarkName = "神话";        

 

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

 
 
int drain_fixed(BattleContext* ctx, int actor, int target, int amount) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return 0;
    }
    if (amount <= 0 || target < 0 || target > 1) {
        return 0;
    }
    const int hp = ctx->getPet(target).hp;
    (void)g_core->drain_hp_amount(ctx, actor, target, amount);
    return std::max(0, hp - ctx->getPet(target).hp);
}

 
 
void all_stats_change(BattleContext* ctx, int owner, int delta) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_change(ctx, owner, i, delta);
    }
}

#include "yulimit_1950.h"

 

 
 
EffectResult k415_1950_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1950)) {
        return EffectResult::kOk;
    }
    const int base = k1950Base + owner * kOwnerStride;
    const ElfPet& self = ctx->getPet(owner);
    const bool aura_on = get_mark_count(self, kAuraMarkName) > 0;
    const bool foe_rounded = ctx->has_round_effects(ctx->opponent(owner));
    const int gate = (aura_on && foe_rounded) ? 1 : 0;
    write_int(ctx, base + k1950GateAudit, gate);
    if (!gate) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1950);
    const int dodge_pct = db_at(row, 0, 100);
    if (dodge_pct > 0) {
        ctx->ws.dodge_rate[owner] = dodge_pct / 100.0f;
    }
    return EffectResult::kOk;
}

 
EffectResult k415_1950_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    ElfPet& self = ctx->getPet(owner);
    flowers::award(ctx,owner);
     
     
    if (get_mark_count(self, kAuraMarkName) == 0) {
        add_mark_stacks(self, kAuraMarkName, 1);
    }
    write_int(ctx, k1950Base + owner * kOwnerStride + k1950DodgeCnt, 0);

    const int wired_key = k1950Base + owner * kOwnerStride + k1950Wired;
    if (read_int(ctx, wired_key) == 1) {
        return EffectResult::kOk;    
    }
    write_int(ctx, wired_key, 1);
    const int opp = ctx->opponent(owner);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, owner, ctx->roundCount,  0,
         false,
        [owner, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->heal_amount) {
                return;
            }
            if (ev.actor != opp || ev.target != owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1950)) {
                return;
            }
            if(!get_mark_count(c->getPet(owner),kAuraMarkName)) return;
            if(c->ws.skill_type_view[opp]!=int(SkillType::Attribute)) flowers::consume(c,owner);
            const std::vector<int>* db = live_row_db(c, owner, kMark1950);
            const int per = live_db_at(db, 1, 120);
            if (per <= 0) {
                return;
            }
             
            const int used_type = c->ws.skill_type_view[opp];
            const ElfPet& foe = c->seerRobot[opp].elfPets[c->on_stage[opp]];
            int diff = 0;
            for (const Skills& sk : foe.skills) {
                if (sk.id >= 0 && static_cast<int>(sk.type) != used_type) {
                    ++diff;
                }
            }
            const int heal = per * diff;
            write_int(c, k1950Base + owner * kOwnerStride + k1950CntAudit, diff);
            write_int(c, k1950Base + owner * kOwnerStride + k1950HealAudit, heal);
            if (heal > 0) {
                (void)g_core->heal_amount(c, owner, heal);
            }
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, owner, ctx->roundCount,
         0,  false,
        [owner, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
                return;
            }
            if (ev.actor != opp || ev.target != owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1950)) {
                return;
            }
            const int base = k1950Base + owner * kOwnerStride;
            if(!get_mark_count(c->getPet(owner),kAuraMarkName)) return;
            const int cnt = read_int(c, base + k1950DodgeCnt) + 1;
            write_int(c, base + k1950DodgeCnt, cnt);
            const int per = live_db_at(live_row_db(c, owner, kMark1950), 1, 120);
            if (per > 0) flowers::queue(c,owner,opp,per*cnt);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

 
EffectResult k415_1960_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1960)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(ctx->opponent(owner));
    const bool gate = self.hp > 0 && foe.hp > 0 && self.hp < foe.hp;
    write_int(ctx, k1960Base + owner * kOwnerStride + k1960GateAudit, gate ? 1 : 0);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult k415_1960_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1960Base + owner * kOwnerStride;
    if (read_int(ctx, base + k1960Wired) == 1) {
        return EffectResult::kOk;    
    }
    write_int(ctx, base + k1960Wired, 1);

     
    ctx->register_default_damage_effect(
        DamagePhase::AMP, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;    
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1960)) {
                return;
            }
            const int key_base = k1960Base + owner * kOwnerStride;
            if (read_int(c, key_base + k1960GateAudit) != 1) {
                return;    
            }
            const std::vector<int>* db = live_row_db(c, owner, kMark1960);
            const int pct = live_db_at(db, 0, 50);
            if (pct <= 0) {
                return;    
            }
            write_int(c, key_base + k1960PctAudit, pct);    
            if (!roll_soul_percent(*c, kMark1960, 0, owner, d.defenderId, pct)) {
                write_int(c, key_base + k1960RollAudit, 0);
                const int delta = live_db_at(db, 1, 1);
                if (delta > 0) {
                    all_stats_change(c, owner, delta);    
                    write_int(c, key_base + k1960StatAudit, delta);
                }
                return;
            }
            write_int(c, key_base + k1960RollAudit, 1);
            write_int(c, key_base + k1960DblCnt,
                      read_int(c, key_base + k1960DblCnt) + 1);    
            d.addPct += 100;
            d.final = d.final * 200 / 100;    
        });
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1960)) {
                return;
            }
            const int key_base = k1960Base + owner * kOwnerStride;
            const std::vector<int>* db = live_row_db(c, owner, kMark1960);
            const int pct = live_db_at(db, 0, 50);
            if (pct > 0) {
                return;    
            }
            if (read_int(c, key_base + k1960GateAudit) != 1) {
                return;
            }
            const int delta = live_db_at(db, 1, 1);
            if (delta > 0) {
                all_stats_change(c, owner, delta);
                write_int(c, key_base + k1960StatAudit, delta);
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k415_1960_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1960)) {
        return EffectResult::kOk;
    }
    const int base = k1960Base + owner * kOwnerStride;
    write_int(ctx, base + k1960DrainAudit, 0);    
    if (!ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMark1960);
    const int amount0 = db_at(row, 2, 0);
    if (amount0 <= 0) {
        return EffectResult::kOk;
    }
    const int drained =
        drain_fixed(ctx, owner, ctx->opponent(owner), amount0);
    write_int(ctx, base + k1960DrainAudit, drained);
    return EffectResult::kOk;
}

 

 
int ally_pct(const ElfPet& ally, int base_pct) {
    if (base_pct <= 0) {
        return 0;
    }
    for (const int id : kPipiIds) {
        if (ally.id == id) {
            return kPipiPct;
        }
    }
    for (const int id : kBiBoIds) {
        if (ally.id == id) {
            return kBiBoPct;
        }
    }
    for (const int id : kBokeIds) {
        if (ally.id == id) {
            return kBokePct;
        }
    }
    return base_pct;
}

 
 
template <typename Fn>
void for_each_ally_pct(BattleContext* ctx, int owner, int base_pct, Fn&& fn) {
    if (base_pct <= 0 || !ctx) {
        return;
    }
    const int self_slot = ctx->on_stage[owner];
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == self_slot || ctx->is_vanished(owner, slot)) {
            continue;
        }
        const ElfPet& ally = ctx->seerRobot[owner].elfPets[slot];
        if (ally.hp > 0) {
            const int pct = ally_pct(ally, base_pct);
            if (pct > 0) {
                fn(pct);
            }
        }
    }
    const int extra = ctx->count_extra_spirits(owner, ExtraSpiritState::ALIVE);
    for (int i = 0; i < extra; ++i) {
        fn(base_pct);
    }
}

 
int sum_ally_pct(BattleContext* ctx, int owner, int base_pct) {
    int sum = 0;
    for_each_ally_pct(ctx, owner, base_pct, [&sum](int pct) { sum += pct; });
    return sum;
}

 
EffectResult k415_2346_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k2346Base + owner * kOwnerStride;

     
     
    const bool host_on_stage = a.host_slot >= 0 && a.host_slot < 6
        && ctx->on_stage[owner] == a.host_slot;
    if (ctx->is_boss_challenge) {
        if (host_on_stage) {
            write_int(ctx, base + k2346Myth, 1);
             
            if (get_mark_count(ctx->getPet(owner), kMythMarkName) == 0) {
                add_mark_stacks(ctx->getPet(owner), kMythMarkName, 1);
            }
        }
    } else {
        write_int(ctx, base + k2346Myth, 0);
    }

     
     
     
    if (!ctx->is_boss_challenge && read_int(ctx, base + k2346Granted) == 0) {
        const HostRow row = host_row(ctx, a, kMark2346);
        const int feathers = db_at(row, 3, 0);
        if (feathers > 0) {
            write_int(ctx, base + k2346Feather, feathers);
            write_int(ctx, base + k2346Granted, 1);
        }
    }

     
     
    if (read_int(ctx, base + k2346Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k2346Wired, 1);

     
    ctx->register_default_damage_effect(
        DamagePhase::AMP_EXTRA, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;    
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark2346)) {
                return;
            }
            const int base_pct = live_db_at(live_row_db(c, owner, kMark2346), 1, 0);
            const int amp = sum_ally_pct(c, owner, base_pct);
            write_int(c, k2346Base + owner * kOwnerStride + k2346AmpAudit, amp);
            if (amp > 0) {
                d.final = d.final * (100 + amp) / 100;
                d.addPct += amp;
            }
        });
     
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;    
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark2346)) {
                return;
            }
            const int base_pct = live_db_at(live_row_db(c, owner, kMark2346), 0, 5);
            const int red = sum_ally_pct(c, owner, base_pct);
            d.reduce_extra(red);
            write_int(c, k2346Base + owner * kOwnerStride + k2346RedAudit, red);
        });
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->heal_amount) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark2346)) {
                return;
            }
            const int heal_pct =
                sum_ally_pct(c, owner,
                             live_db_at(live_row_db(c, owner, kMark2346), 2, 5));
            const int heal = d.final * heal_pct / 100;
            write_int(c, k2346Base + owner * kOwnerStride + k2346HealAudit, heal);
            if (heal > 0) {
                (void)g_core->heal_amount(c, owner, heal);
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
            if (!onstage_has_soul_mark(c, owner, kMark2346)) {
                return;
            }
            const int base = k2346Base + owner * kOwnerStride;
            if (read_int(c, base + k2346Granted) != 1) {
                return;
            }
            if (read_int(c, base + k2346Feather) != 0) {
                return;
            }
            const int opp = c->opponent(owner);
            (void)g_core->apply_anomaly_checked(
                c, opp, static_cast<int>(AbnormalStatusId::Sleep),
                random_anomaly_duration(), owner, 100, ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k415_2346_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark2346)) {
        return EffectResult::kOk;
    }
    const int base = k2346Base + owner * kOwnerStride;
    if (read_int(ctx, base + k2346Granted) != 1) {
        return EffectResult::kOk;
    }
    const int feathers = read_int(ctx, base + k2346Feather);
    if (feathers <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, feathers * 50);
    return EffectResult::kOk;
}

 
 
 
EffectResult k415_2346_feather_tick(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k2346Base + owner * kOwnerStride;
    const int host_slot = ctx->find_pet_with_soulmark(owner, kMark2346);
    if (host_slot < 0 || host_slot > 5) {
        return EffectResult::kOk;    
    }
    const int acting_slot = ctx->on_stage[owner];
    if (acting_slot == host_slot) {
        return EffectResult::kOk;    
    }
    int feathers = read_int(ctx, base + k2346Feather);
    if (feathers <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& acting = ctx->seerRobot[owner].elfPets[acting_slot];
    const ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
    const int max_hp = resolve_pet_max_hp(acting);
    if (acting.hp <= 0 || max_hp <= 0) {
        return EffectResult::kOk;
    }
    if (acting.hp * 2 >= max_hp) {
        return EffectResult::kOk;    
    }
    if (acting.hp >= host.hp) {
        return EffectResult::kOk;    
    }
    const int heal = host.hp - acting.hp;    
    if (heal <= 0) {
        return EffectResult::kOk;
    }
     
    if (gaia_bench_target_locked(ctx, owner)) return EffectResult::kOk;
     
    if (ade_fa7053b3_water_blocks(ctx, owner, owner)) return EffectResult::kOk;
    --feathers;
    write_int(ctx, base + k2346Feather, feathers);
    write_int(ctx, base + k2346FUseCnt, read_int(ctx, base + k2346FUseCnt) + 1);
    write_int(ctx, base + k2346FHealAudit, heal);
    acting.hp = std::min(max_hp, host.hp);
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMark1950, {
                         SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE,&flowers::remember,false,true,SoulScope::ROSTER,true),
                         SOUL_NODE(State::BATTLE_ROUND_END,&pets_a::on_stage<flowers::settle>,false,false,SoulScope::STAGE,true),
                         SOUL_NODE(State::BATTLE_AFTER_DEFEATED,&pets_a::on_stage<flowers::defeat>,false,false,SoulScope::STAGE,true),
                         SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &pets_a::on_stage<k415_1950_enter>,
                               false,  true, SoulScope::STAGE,
                               false),
                         SOUL_NODE(State::BATTLE_ROUND_START, &pets_a::on_stage<k415_1950_round_start>,
                               false,  false, SoulScope::STAGE,
                               false)});
SOUL_PROGRAM(kMark1960, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k415_1960_enter,
                               false,  true, SoulScope::STAGE,
                               false),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k415_1960_round_start,
                               false,  false, SoulScope::STAGE,
                               false),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k415_1960_round_end,
                               false,  false, SoulScope::STAGE,
                               false)});
SOUL_PROGRAM(kMark2346, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k415_2346_enter,
                               false,  true, SoulScope::ROSTER,
                               false),
                         SOUL_NODE(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &k415_2346_round_end,
                               false,  false, SoulScope::STAGE,
                               false),
                          
                         SOUL_NODE(State::BATTLE_OLD_ROUND_END_2,
                              &k415_2346_feather_tick,
                               false,  false, SoulScope::ROSTER,
                               true)});
