 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k720AmpDead = 997200000;     
constexpr int k888First = 998880000;       
constexpr int k888ReflLeft = 998880010;    
constexpr int k888WireSkill = 998880020;   
constexpr int k888WinFrom = 998880030;     
constexpr int k888WinTo = 998880040;       
constexpr int k888AuditMain = 998880050;   
constexpr int k888AuditComp = 998880060;   
constexpr int k888MainLand = 998880070;    
constexpr int k888CompLand = 998880080;    
constexpr int k888BreakCnt = 998880090;    

constexpr int k2087Purify = 992087000;      
constexpr int k2087PurifyCnt = 992087010;   
constexpr int k2087HealCnt = 992087020;     

 
constexpr int k888ImmuneAnomaly = 888 * 10 + 1;   
constexpr int k888ImmuneDrop = 888 * 10 + 2;      
constexpr int k2087ImmuneAnomaly = 2087 * 10 + 1;   

 
constexpr int k720ShieldSource = 720;

 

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

 
struct EpochGuard {
    int armed_epoch = -1;
};

bool already_armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    if (!pet.soulmark_storage.count(storage_key)) {
        pet.soulmark_storage[storage_key] = EpochGuard{};
    }
    EpochGuard* guard = std::any_cast<EpochGuard>(&pet.soulmark_storage[storage_key]);
    if (!guard) {
        return true;    
    }
    if (guard->armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    guard->armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::CONVERTED;
}

 
 
 

 
 
int alive_backpack_excluding_self(BattleContext* ctx, int owner) {
    const int self_slot = ctx->on_stage[owner];
    int n = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == self_slot || ctx->is_vanished(owner, slot)) {
            continue;
        }
        if (ctx->seerRobot[owner].elfPets[slot].hp > 0) {
            ++n;
        }
    }
    return n;
}

EffectResult k720_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 720);
    if (!row.valid) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }

     
    const int base = db_at(row, 0, 100);
    const int per_alive = db_at(row, 1, 100);
    const int cap = db_at(row, 2, 600);
    if (base > 0) {
        const int alive = alive_backpack_excluding_self(ctx, owner);
        int shield = base + per_alive * alive;
        if (cap > 0 && shield > cap) {
            shield = cap;
        }
        if (self.shield_bank_.quantity_of(k720ShieldSource) > 0) {
            self.shield_bank_.refresh_source(k720ShieldSource, shield);    
        } else {
            self.shield_bank_.add(ShieldBank::kSoulShieldPriority, shield,
                                  k720ShieldSource,  0);
        }
    }

     
    const int per_dead = db_at(row, 3, 10);
    const int amp_cap = db_at(row, 4, 50);
    if (per_dead > 0 && g_core->count_dead) {
        const int dead = g_core->count_dead(ctx, owner, DeadScope::ROSTER);
        int amp = per_dead * dead;
        if (amp_cap > 0 && amp > amp_cap) {
            amp = amp_cap;
        }
        write_int(ctx, k720AmpDead + owner, amp);
    }

     
    if (!already_armed_this_epoch(ctx, owner, 720 * 100 + 9)) {
        ctx->register_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [owner](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, bucket_owner, 720)) {
                    return;
                }
                const int amp = read_int(c, k720AmpDead + bucket_owner);
                if (amp <= 0) {
                    return;
                }
                d.addPct += amp;
                d.final = d.final * (100 + amp) / 100;
            });
        const int reduce_pct = db_at(row, 6, 0);    
        if (reduce_pct > 0) {
            ctx->register_damage_effect(
                DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
                [reduce_pct](BattleContext* c, int bucket_owner) {
                    DamageSnapshot& d = c->resolvedDamage;
                    if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                        return;
                    }
                    if (!onstage_has_soul_mark(c, bucket_owner, 720)) {
                        return;
                    }
                    d.reduce_general(reduce_pct);
                });
        }
    }
    return EffectResult::kOk;
}

 
 
void k720_pre_battle(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    const std::vector<int>& db = pet.soulMark.args.owned_int_args;
    if (db.size() < 7 || db[5] <= 0) {
        return;    
    }
    const int pct = db[5];
    const auto idx = NumericalPropertyIndex::HP;
    const int after = pet.numericalBase[idx] * (100 + pct) / 100;    
    const int gained = after - pet.numericalBase[idx];
    if (gained <= 0) {
        return;
    }
    pet.numericalBase[idx] += gained;
    pet.numericalProperties[idx] += gained;    
}

 
 
 

constexpr int kBurn = static_cast<int>(AbnormalStatusId::Burn);         
constexpr int kFrostbite = static_cast<int>(AbnormalStatusId::Frostbite);   
constexpr int kPoison = static_cast<int>(AbnormalStatusId::Poison);     
constexpr int kFear = static_cast<int>(AbnormalStatusId::Fear);         
constexpr int kParalysis = static_cast<int>(AbnormalStatusId::Paralysis);   
constexpr int kFatigue = static_cast<int>(AbnormalStatusId::Fatigue);   

 
 
 
void arm_888_reflect_watcher(BattleContext* ctx, int owner) {
    if (!ctx || !g_core || !g_core->apply_anomaly) {
        return;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_IMMUNED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly) {
                return;
            }
            if (ev.target != owner || ev.actor < 0 || ev.actor > 1 || ev.actor == owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 888)) {
                return;
            }
            const int left = read_int(c, k888ReflLeft + owner);
            if (left <= 0) {
                return;    
            }
            write_int(c, k888ReflLeft + owner, left - 1);
            (void)g_core->apply_anomaly(c, ev.actor, ev.amount, random_anomaly_duration(),
                                        owner);
        },
        WatcherScope::TEAM);
}

EffectResult k888_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 888);
    if (!row.valid) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    if (already_armed_this_epoch(ctx, owner, 888 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const int reflect_counts = db_at(row, 0, 3);
    const int drop_rounds = db_at(row, 1, 3);

    if (!ctx->plugin_storage.count(k888First + owner)) {
         
        ctx->plugin_storage.emplace(k888First + owner, 1);
        if (reflect_counts > 0) {
            ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                 0,  0,
                                 k888ImmuneAnomaly,  false,
                                EffectScope::ON_STAGE,  reflect_counts,
                                 888);
            write_int(ctx, k888ReflLeft + owner, reflect_counts);
        }
        if (drop_rounds > 0) {
            ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                                 0,  drop_rounds,
                                 k888ImmuneDrop,  false,
                                EffectScope::ON_STAGE,  0,
                                 888);
        }
         
         
        if (!ctx->plugin_storage.count(k888WireSkill + owner)) {
            ctx->plugin_storage.emplace(k888WireSkill + owner, 1);
            const int comp_pct = db_at(row, 3, 50);
            const int comp_rounds = db_at(row, 2, 2);
            ctx->event_center_.register_watcher(
                EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
                 false,
                [owner, comp_pct, comp_rounds](BattleContext* c, const BattleEvent& ev) {
                    if (!c || !g_core || !g_core->apply_anomaly_checked
                        || !g_core->break_round_effects) {
                        return;
                    }
                    if (c->is_boss_challenge) {
                        return;    
                    }
                    if (ev.actor != owner || ev.used_attribute) {
                        return;    
                    }
                    if (!onstage_has_soul_mark(c, owner, 888)) {
                        return;
                    }
                    const int opp = 1 - owner;
                    if (c->getPet(opp).hp <= 0) {
                        return;    
                    }
                     
                    const int win_from = read_int(c, k888WinFrom + owner);
                    const int win_to = read_int(c, k888WinTo + owner);
                    if (win_from > 0 && win_to >= win_from
                        && c->roundCount >= win_from && c->roundCount <= win_to) {
                        static constexpr ChanceOption kCompPool[] = {{kFear, 1}, {kParalysis, 1}, {kFatigue, 1}};
                        const int anomaly = choose_soul_slot(*c, 888, 0, owner, opp, kCompPool);
                        write_int(c, k888AuditComp + owner, comp_pct);
                        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                            c, opp, anomaly, random_anomaly_duration(), owner, comp_pct,
                            ChanceSource::SoulMark);
                        if (anomaly_landed(r)) {
                            write_int(c, k888CompLand + owner,
                                      read_int(c, k888CompLand + owner) + 1);
                        }
                    }
                     
                    static constexpr ChanceOption kMainPool[] = {{kBurn, 1}, {kFrostbite, 1}, {kPoison, 1}};
                    const int anomaly = choose_soul_slot(*c, 888, 1, owner, opp, kMainPool);
                    write_int(c, k888AuditMain + owner, 100);
                    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                        c, opp, anomaly, random_anomaly_duration(), owner,  100,
                        ChanceSource::SoulMark);
                    if (anomaly_triggered(r)) {
                        write_int(c, k888MainLand + owner,
                                  read_int(c, k888MainLand + owner) + 1);
                        return;
                    }
                     
                    (void)g_core->break_round_effects(c, opp);
                    write_int(c, k888BreakCnt + owner, read_int(c, k888BreakCnt + owner) + 1);
                    write_int(c, k888WinFrom + owner, c->roundCount + 1);
                    write_int(c, k888WinTo + owner, c->roundCount + comp_rounds);
                },
                WatcherScope::TEAM);
        }
         
        arm_888_reflect_watcher(ctx, owner);
        return EffectResult::kOk;
    }

     
     
    ctx->plugin_storage.erase(k888ReflLeft + owner);
    return EffectResult::kOk;
}

 
 
 

 
bool purify_active(BattleContext* ctx, int owner) {
    return read_int(ctx, k2087Purify + owner) == ctx->roundCount + 1;
}

 
void trigger_purify(BattleContext* ctx, int owner, int rounds) {
    if (rounds <= 0) {
        return;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         k2087ImmuneAnomaly,  false,
                        EffectScope::ON_STAGE,  0,  2087);
    write_int(ctx, k2087Purify + owner, ctx->roundCount + 1);
    write_int(ctx, k2087PurifyCnt + owner, read_int(ctx, k2087PurifyCnt + owner) + 1);
}

EffectResult k2087_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 2087);
    if (!row.valid) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const int window_rounds = db_at(row, 0, 1);
    const int mitigate_pct = db_at(row, 1, 30);

     
     
    if (!already_armed_this_epoch(ctx, owner, 2087 * 100 + 9)) {
         
        trigger_purify(ctx, owner, window_rounds);

         
         
        ctx->register_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [owner, mitigate_pct](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, bucket_owner, 2087) || !purify_active(c, bucket_owner)) {
                    return;
                }
                d.reduce_general(mitigate_pct);
            });
         
         
        ctx->register_pink_damage_effect(
            PinkDamagePhase::REDUCE_EXTRA, owner,
            [owner, mitigate_pct](BattleContext* c, int bucket_owner) {
                PinkDamageResolved& p = c->resolvedPink;
                if (p.target != bucket_owner || p.tier != PinkDamageTier::FIXED
                    || p.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, bucket_owner, 2087) || !purify_active(c, bucket_owner)) {
                    return;
                }
                p.final = p.final * (100 - mitigate_pct) / 100;
            });
        ctx->register_pink_damage_effect(
            PinkDamagePhase::REDUCE_EXTRA, owner,
            [owner, mitigate_pct](BattleContext* c, int bucket_owner) {
                PinkDamageResolved& p = c->resolvedPink;
                if (p.target != bucket_owner || p.tier != PinkDamageTier::PERCENT
                    || p.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, bucket_owner, 2087) || !purify_active(c, bucket_owner)) {
                    return;
                }
                p.final = p.final * (100 - mitigate_pct) / 100;
            });
    }
    return EffectResult::kOk;
}

 
EffectResult k2087_after_defeated(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 2087)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }
    if (find_defeated_foe_slot(ctx, owner) < 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, 2087);
    const int denom = db_at(row, 2, 3);
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, max_hp / denom);
    write_int(ctx, k2087HealCnt + owner, read_int(ctx, k2087HealCnt + owner) + 1);
     
    trigger_purify(ctx, owner, db_at(row, 0, 1));
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(720, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k720_enter,
                     false,  true)});
SOUL_PRE_BATTLE(720, PreBattlePhase::STAT_MODIFY, k720_pre_battle);
SOUL_PROGRAM(888, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k888_enter,
                     false,  true)});
SOUL_PROGRAM(2087, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k2087_enter,
                      false,  true),
                    SOUL_NODE(State::BATTLE_AFTER_DEFEATED, &k2087_after_defeated,
                      false,  false, SoulScope::STAGE,  true)});
