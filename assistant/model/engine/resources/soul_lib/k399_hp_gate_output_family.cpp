 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1020 = 1020;
constexpr int kMark1264 = 1264;
constexpr int kMark1470 = 1470;
constexpr int kMark1530 = 1530;

constexpr int k1020WiredBase = 990399000;    
constexpr int k1264WiredBase = 990399010;    
constexpr int k1470WiredBase = 990399020;    
constexpr int k1530WiredBase = 990399030;    

 
constexpr int k1264HighBase = 990399100;     
constexpr int k1264LowBase = 990399110;      
constexpr int k1264BoostBase = 990399120;    

 
constexpr int k1470NotFullBase = 990399200;   
constexpr int k1470CurseUntilBase = 990399210;   

 
constexpr int k1530RsHpBase = 990399300;      
constexpr int k1530RsRoundBase = 990399310;   
constexpr int k1530ReducePctBase = 990399320;    
constexpr int k1530ReduceUntilBase = 990399330;  
constexpr int k1530AmpPctBase = 990399340;       
constexpr int k1530AmpUntilBase = 990399350;     
constexpr int k1530DrainUntilBase = 990399360;   
constexpr int k1530PlAmountBase = 990399370;     
constexpr int k1530PlUntilBase = 990399380;      

constexpr int k1470SealHandle = 147001;      
constexpr int kFearCode = static_cast<int>(AbnormalStatusId::Fear);      
constexpr int kCurseCode = static_cast<int>(AbnormalStatusId::Curse);    
constexpr int kCombatStatCount = 6;          

 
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

void set_flag(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

void clear_flag(BattleContext* ctx, int key) {
    ctx->plugin_storage.erase(key);
}

 
 
int hp_gate(BattleContext* ctx, int owner, int denom_high, int denom_low) {
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (self.hp <= 0 || max_hp <= 0) {
        return 0;
    }
    if (denom_high > 0 && max_hp / denom_high > 0 && self.hp > max_hp / denom_high) {
        return 1;
    }
    if (denom_low > 0 && self.hp < max_hp / denom_low) {
        return 2;
    }
    return 0;
}

 
bool side_has_any_boost(BattleContext* ctx, int side) {
    for (int i = 0; i < kCombatStatCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
void drop_all_stats(BattleContext* ctx, int owner, int target, int amount) {
    if (!g_core || !g_core->stat_drop || amount <= 0) {
        return;
    }
    for (int i = 0; i < kCombatStatCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, amount, owner);
    }
}

 

 
EffectResult k399_1020_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int key = k1020WiredBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);
    const HostRow row = host_row(ctx, a, kMark1020);
    const int attach_pct = db_at(row, 0, 25);
    if (attach_pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, attach_pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1020) || c->is_boss_challenge) {
                return;
            }
            const int max_hp = resolve_pet_max_hp(c->getPet(owner));
            const int attach = max_hp * attach_pct / 100;
            if (attach > 0) {
                g_core->deal_pink_damage(c, c->opponent(owner), attach,
                                         DamageKind::PERCENT_VALUE, owner);
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k399_1020_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1020)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1020);
    const int gate_denom = db_at(row, 1, 2);
    const int reduce_pct = db_at(row, 2, 50);
    if (hp_gate(ctx, a.owner, gate_denom, 0) == 1 && reduce_pct > 0) {
        ctx->ws.damage_reduce_add[a.owner][0] += reduce_pct;
    }
    return EffectResult::kOk;
}

 
EffectResult k399_1020_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1020)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1020);
    const int gate_denom = db_at(row, 3, 2);
    const int heal_denom = db_at(row, 4, 4);
    if (hp_gate(ctx, owner, 0, gate_denom) != 2) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(ctx->getPet(owner));
    const int amount = heal_denom > 0 ? max_hp / heal_denom : 0;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, amount);
    }
    (void)g_core->deal_pink_damage(ctx, ctx->opponent(owner), amount,
                                   DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 

 
EffectResult k399_1264_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1264)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, kMark1264);
    const int high_denom = db_at(row, 0, 2);
    const int low_denom = db_at(row, 2, 2);
    const int boost_amp = db_at(row, 4, 50);
    const int gate = hp_gate(ctx, owner, high_denom, low_denom);
    set_flag(ctx, k1264HighBase + owner, gate == 1 ? 1 : 0);
    set_flag(ctx, k1264LowBase + owner, gate == 2 ? 1 : 0);
    const bool boost = side_has_any_boost(ctx, owner);
    set_flag(ctx, k1264BoostBase + owner, boost ? 1 : 0);
    if (boost && boost_amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(boost_amp);
    }
    return EffectResult::kOk;
}

 
EffectResult k399_1264_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1264)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (flag_of(ctx, k1264HighBase + owner) == 1) {
        const HostRow row = host_row(ctx, a, kMark1264);
        const int pl = db_at(row, 1, 1);
        if (pl > 0) {
            ctx->ws.preemptive_level[owner] += pl;    
        }
    }
    clear_flag(ctx, k1264HighBase + owner);
    return EffectResult::kOk;
}

 
EffectResult k399_1264_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int key = k1264WiredBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    const HostRow row = host_row(ctx, a, kMark1264);
    const int drain_denom = db_at(row, 3, 4);
    const int reduce_denom = db_at(row, 5, 3);
    const int drain_verb = db_at(row, 7, 0);    
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, drain_denom, reduce_denom, drain_verb](BattleContext* c,
                                                       int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1264) || c->is_boss_challenge) {
                return;
            }
            const int opp = c->opponent(owner);
             
            if (flag_of(c, k1264LowBase + owner) == 1 && drain_denom > 0
                && g_core->drain_hp) {
                (void)g_core->drain_hp(c, owner, opp, drain_denom);
            }
             
            if (flag_of(c, k1264BoostBase + owner) != 1 && reduce_denom > 0) {
                const int foe_max = resolve_pet_max_hp(c->getPet(opp));
                const int amount = foe_max / reduce_denom;
                if (amount > 0) {
                    if (drain_verb == 1 && g_core->drain_hp) {
                        (void)g_core->drain_hp(c, owner, opp, reduce_denom);
                    } else if (g_core->deal_pink_damage) {
                        (void)g_core->deal_pink_damage(c, opp, amount,
                                                       DamageKind::PERCENT_VALUE,
                                                       owner);
                    }
                }
            }
        });
    return EffectResult::kOk;
}

 

 
EffectResult k399_1470_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int key = k1470WiredBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    const HostRow row = host_row(ctx, a, kMark1470);
    const int attach_pct = db_at(row, 2, 50);
    const int fear_pct = db_at(row, 3, 50);
    const int drop_amount = db_at(row, 4, 1);
    const int curse_pct = db_at(row, 5, 50);

     
    if (attach_pct > 0) {
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner, attach_pct](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner || !g_core
                    || !g_core->deal_pink_damage) {
                    return;
                }
                const DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, kMark1470)
                    || c->is_boss_challenge) {
                    return;
                }
                if (flag_of(c, k1470NotFullBase + owner) != 1) {
                    return;    
                }
                const int max_hp = resolve_pet_max_hp(c->getPet(owner));
                const int lost = max_hp - c->getPet(owner).hp;
                const int attach = lost * attach_pct / 100;
                if (attach > 0) {
                    g_core->deal_pink_damage(c, c->opponent(owner), attach,
                                             DamageKind::FIXED, owner);
                }
            });
    }
     
    if (fear_pct > 0) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
             0,  false,
            [owner, fear_pct, drop_amount](BattleContext* c, const BattleEvent& ev) {
                if (!c || !g_core || !g_core->apply_anomaly_checked || !g_core->stat_drop) {
                    return;
                }
                if (ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                    return;    
                }
                if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                    return;    
                }
                if (!onstage_has_soul_mark(c, owner, kMark1470)
                    || c->is_boss_challenge) {
                    return;
                }
                const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                    c, c->opponent(owner), kFearCode, random_anomaly_duration(),
                    owner, fear_pct, ChanceSource::SoulMark);
                if (anomaly_triggered(r)) {
                    return;
                }
                 
                drop_all_stats(c, owner, c->opponent(owner), drop_amount);
                set_flag(c, k1470CurseUntilBase + owner, c->roundCount + 1);
            },
            WatcherScope::TEAM);
    }
     
    if (curse_pct > 0) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,
             0,  false,
            [owner, curse_pct](BattleContext* c, const BattleEvent& ev) {
                if (!c || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.actor != owner || ev.used_attribute) {
                    return;    
                }
                if (!onstage_has_soul_mark(c, owner, kMark1470)
                    || c->is_boss_challenge) {
                    return;
                }
                if (flag_of(c, k1470CurseUntilBase + owner) != c->roundCount) {
                    return;    
                }
                (void)g_core->apply_anomaly_checked(
                    c, c->opponent(owner), kCurseCode, random_anomaly_duration(),
                    owner, curse_pct, ChanceSource::SoulMark);
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
EffectResult k399_1470_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1470)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1470);
    const int seal_pct = db_at(row, 0, 50);
     
    const int curse_until = flag_of(ctx, k1470CurseUntilBase + owner);
    if (curse_until != 0 && curse_until < ctx->roundCount) {
        clear_flag(ctx, k1470CurseUntilBase + owner);
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    const bool full = self.hp > 0 && max_hp > 0 && self.hp >= max_hp;
    if (full) {
         
         
        if (seal_pct > 0 && g_core->seal_skill) {
            (void)g_core->seal_skill(ctx,  owner,  1 - owner,
                                      k1470SealHandle,
                                      true,  false,
                                      0,  1,
                                      true,  -1,
                                     EffectScope::ON_STAGE,  false,
                                      seal_pct,
                                      false);
        }
        clear_flag(ctx, k1470NotFullBase + owner);
    } else {
        set_flag(ctx, k1470NotFullBase + owner, 1);
    }
    return EffectResult::kOk;
}

 
 
EffectResult k399_1470_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1470)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (flag_of(ctx, k1470NotFullBase + owner) == 1) {
        const HostRow row = host_row(ctx, a, kMark1470);
        const int pl = db_at(row, 1, 1);
        if (pl > 0) {
            ctx->ws.preemptive_level[owner] += pl;
        }
    }
    return EffectResult::kOk;
}

 

 
EffectResult k399_1530_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1530)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
     
    const int drain_until_stale = flag_of(ctx, k1530DrainUntilBase + owner);
    if (drain_until_stale != 0 && drain_until_stale < ctx->roundCount) {
        clear_flag(ctx, k1530DrainUntilBase + owner);
    }
     
    const int reduce_pct = flag_of(ctx, k1530ReducePctBase + owner);
    const int reduce_until = flag_of(ctx, k1530ReduceUntilBase + owner);
    if (reduce_pct > 0 && reduce_until == ctx->roundCount) {
        ctx->ws.damage_reduce_add[owner][0] += reduce_pct;
    }
    clear_flag(ctx, k1530ReducePctBase + owner);
    clear_flag(ctx, k1530ReduceUntilBase + owner);
    const int amp_pct = flag_of(ctx, k1530AmpPctBase + owner);
    const int amp_until = flag_of(ctx, k1530AmpUntilBase + owner);
    if (amp_pct > 0 && amp_until == ctx->roundCount) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp_pct);
    }
    clear_flag(ctx, k1530AmpPctBase + owner);
    clear_flag(ctx, k1530AmpUntilBase + owner);
     
    set_flag(ctx, k1530RsHpBase + owner, ctx->getPet(owner).hp);
    set_flag(ctx, k1530RsRoundBase + owner, ctx->roundCount);
    return EffectResult::kOk;
}

 
EffectResult k399_1530_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1530)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1530);
    const int reduce_pct = db_at(row, 0, 50);
    const int amp_pct = db_at(row, 1, 50);
    const int drain_denom = db_at(row, 2, 3);
    const int low_denom = db_at(row, 3, 3);
    const int pl_amount = db_at(row, 4, 3);
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
     
    if (flag_of(ctx, k1530RsRoundBase + owner) == ctx->roundCount) {
        const int rs_hp = flag_of(ctx, k1530RsHpBase + owner);
        const int until = ctx->roundCount + 1;
        if (self.hp == rs_hp) {
            if (reduce_pct > 0) {
                set_flag(ctx, k1530ReducePctBase + owner, reduce_pct);
                set_flag(ctx, k1530ReduceUntilBase + owner, until);
            }
        } else if (self.hp > rs_hp) {
            if (amp_pct > 0) {
                set_flag(ctx, k1530AmpPctBase + owner, amp_pct);
                set_flag(ctx, k1530AmpUntilBase + owner, until);
            }
        } else {
            if (drain_denom > 0) {
                set_flag(ctx, k1530DrainUntilBase + owner, until);
            }
        }
    }
    clear_flag(ctx, k1530RsRoundBase + owner);    
     
    const int max_hp = resolve_pet_max_hp(self);
    if (low_denom > 0 && max_hp > 0 && self.hp < max_hp / low_denom && pl_amount > 0) {
        set_flag(ctx, k1530PlAmountBase + owner, pl_amount);
        set_flag(ctx, k1530PlUntilBase + owner, ctx->roundCount + 1);
    }
    return EffectResult::kOk;
}

 
EffectResult k399_1530_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1530)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int pl_until = flag_of(ctx, k1530PlUntilBase + owner);
    if (pl_until == ctx->roundCount) {
        const int amount = flag_of(ctx, k1530PlAmountBase + owner);
        if (amount > 0) {
            ctx->ws.preemptive_level[owner] += amount;
        }
    }
    clear_flag(ctx, k1530PlAmountBase + owner);
    clear_flag(ctx, k1530PlUntilBase + owner);
    return EffectResult::kOk;
}

 
EffectResult k399_1530_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int key = k1530WiredBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    const HostRow row = host_row(ctx, a, kMark1530);
    const int drain_denom = db_at(row, 2, 3);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, drain_denom](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->drain_hp) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1530) || c->is_boss_challenge) {
                return;
            }
            if (flag_of(c, k1530DrainUntilBase + owner) != c->roundCount) {
                return;    
            }
            (void)g_core->drain_hp(c, owner, c->opponent(owner), drain_denom);
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMark1020, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k399_1020_arm,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k399_1020_round_start,
                                false,  false, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k399_1020_round_end,
                                false,  false, SoulScope::STAGE,
                                true)});
SOUL_PROGRAM(kMark1264, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k399_1264_arm,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k399_1264_round_start,
                                false,  false, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k399_1264_fmr,
                                false,  false, SoulScope::STAGE,
                                true)});
SOUL_PROGRAM(kMark1470, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k399_1470_arm,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k399_1470_round_start,
                                false,  false, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k399_1470_fmr,
                                false,  false, SoulScope::STAGE,
                                true)});
SOUL_PROGRAM(kMark1530, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k399_1530_arm,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k399_1530_round_start,
                                false,  false, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k399_1530_round_end,
                                false,  false, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k399_1530_fmr,
                                false,  false, SoulScope::STAGE,
                                true)});
