 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <effects/pink_damage_pipeline.h>
#include <primitives/battle_primitives.h>

namespace {

 
constexpr int kWire2475 = 992475000;       
constexpr int kWire2477 = 992477000;       
constexpr int k2477Equal = 992477010;      
constexpr int kWire2510 = 992510000;       
constexpr int k2510AmpUntil = 992510010;   
constexpr int k2510ImmuneUntil = 992510020;   
constexpr int k2510AuditSum = 992510030;   

 
constexpr int k2475CapBody = 8;       
constexpr int k2475CapPartner = 10;   
constexpr int k2477AmpFallback = 30;       
constexpr int k2477DrainFallback = 400;    
constexpr int k2477StepFallback = 80;      
constexpr int k2510T1Body = 25;       
constexpr int k2510T1Partner = 20;    
constexpr int k2510T2Body = 25;       
constexpr int k2510T2Partner = 30;    
constexpr int k2510AmpPct = 25;       
constexpr int k2510Mul = 10;          
constexpr int kSkillSlotCount = 5;    

constexpr int k2510HoodSrc = 251001;      
constexpr int k2510ShieldSrc = 251002;    
constexpr int k2510ImmuneHandle = 251003;   

 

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

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

void erase_key(BattleContext* ctx, int key) { ctx->plugin_storage.erase(key); }

 
int pp_sum(const ElfPet& pet) {
    int sum = 0;
    for (const Skills& s : pet.skills) {
        if (s.pp >= 0) {
            sum += s.pp;
        }
    }
    return sum;
}

 
int pp_lost_sum(const ElfPet& pet) {
    int sum = 0;
    for (const Skills& s : pet.skills) {
        if (s.pp >= 0 && s.maxPP > s.pp) {
            sum += s.maxPP - s.pp;
        }
    }
    return sum;
}

 
bool has_equal_pp_skills(const ElfPet& pet) {
    for (int i = 0; i < kSkillSlotCount; ++i) {
        if (pet.skills[i].id <= 0 || pet.skills[i].pp < 0) {
            continue;
        }
        for (int j = i + 1; j < kSkillSlotCount; ++j) {
            if (pet.skills[j].id > 0 && pet.skills[j].pp >= 0 && pet.skills[j].pp == pet.skills[i].pp) {
                return true;
            }
        }
    }
    return false;
}

 
 
void set_pp_slot(BattleContext* ctx, int side, int slot, int value) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || !g_core->pp_restore_points) {
        return;
    }
    const ElfPet& pet = ctx->getPet(side);
    const int cur = pet.skills[slot].pp;
    if (cur < 0 || value == cur || value < 0) {
        return;    
    }
    if (value < cur) {
        const PpReduceResult r = g_core->pp_zero_slot(ctx, side, slot,  -1);
        if (r == PpReduceResult::SUCCESS && value > 0) {
            (void)g_core->pp_restore_points(ctx, side, slot, value);
        }
        return;
    }
    (void)g_core->pp_restore_points(ctx, side, slot, value - cur);
}

 

 
#include "ade_c96f4dff_esp.h"
EffectResult k2475_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (ctx->plugin_storage.count(kWire2475 + owner)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(kWire2475 + owner, 1);
    ade_c96f4dff_exchange(ctx, owner);
    ctx->register_default_pink_effect(
        PinkDamagePhase::REDUCE_EXTRA, owner,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;    
            }
            PinkDamageResolved& p = c->resolvedPink;
            if (p.target != owner || p.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, 2475) || c->is_boss_challenge) {
                return;    
            }
             
            const int own = pp_sum(c->getPet(owner));
            const int opp = pp_sum(c->getPet(1 - owner));
            const int tickets = (opp > 0) ? own / opp : 0;
            if (tickets <= 0) {
                return;    
            }
            const int halvings = std::min(tickets, k2475CapBody);
            for (int i = 0; i < halvings; ++i) {
                p.final /= 2;    
            }
        });
    return EffectResult::kOk;
}

 

 
EffectResult k2477_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, 2477)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 2477);
     
    const int amp_pct = db_at(row, 0, k2477AmpFallback);
    const int own_sum = pp_sum(ctx->getPet(owner));
    const int opp_sum = pp_sum(ctx->getPet(1 - owner));
    if (amp_pct > 0 && own_sum > 0 && opp_sum > own_sum) {
        const int k = (opp_sum - own_sum) / own_sum;    
        if (k > 0) {
            ctx->ws.damage_add_pct[owner] += static_cast<float>(amp_pct * k);
        }
    }
     
    const bool equal = has_equal_pp_skills(ctx->getPet(owner));
    write_int(ctx, k2477Equal + owner, equal ? 1 : 0);
    if (!equal) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

 
EffectResult k2477_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (ctx->plugin_storage.count(kWire2477 + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(kWire2477 + owner, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->pp_restore
                || !g_core->deal_pink_damage || !g_core->heal_amount) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 2477) || c->is_boss_challenge) {
                return;
            }
            if (read_int(c, k2477Equal + owner) != 1) {
                return;    
            }
             
            const int restored = g_core->pp_restore(c, owner, 1,  false);
            const int slot = c->find_pet_with_soulmark(owner, 2477);
            int drain_base = k2477DrainFallback;
            int step = k2477StepFallback;
            if (slot >= 0 && slot <= 5) {
                const std::vector<int>& db =
                    c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
                if (db.size() > 0) {
                    drain_base = db[1];    
                }
                if (db.size() > 2) {
                    step = db[2];          
                }
            }
            int drain = drain_base - step * restored;
            if (drain <= 0) {
                return;    
            }
            (void)g_core->drain_hp_amount(c, owner, 1 - owner, drain);
        });
    return EffectResult::kOk;
}

 

 
EffectResult k2510_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, 2510)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }
     
    const int max_hp = resolve_pet_max_hp(self);
    const int a100 = self.hp / 100;
    const int b100 = (max_hp - self.hp) / 100;
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    int m = (a100 < b100) ? a100 : b100;
    if (m < 0) {
        m = 0;
    }
    int n = (a100 > b100) ? a100 : b100;
    if (n > 10) {
        n = 10;
    }
    int lo = (m < n) ? m : n;    
    int hi = (m < n) ? n : m;
     
     
    const bool partial = self.soulmark_storage.count(992510040) != 0;
    int sum = 0;
    for (int slot = 0; slot < kSkillSlotCount; ++slot) {
        const auto& skill = self.skills[slot];
        if (skill.pp < 0 || (skill.id <= 0 && !partial)) continue;
        const int value = choose_soul_range(*ctx, 2510, 0, owner, owner, lo, hi);
        if (skill.id <= 0) {
            sum += value;
        } else {
            set_pp_slot(ctx, owner, slot, value);
            sum += skill.pp;
        }
    }
    write_int(ctx, k2510AuditSum + owner, sum);    
     
    const HostRow row = host_row(ctx, a, 2510);
    const int tier = db_at(row, 1, 0);
    const int t1 = (tier == 1) ? k2510T1Partner : k2510T1Body;
    const int t2 = (tier == 1) ? k2510T2Partner : k2510T2Body;
    const int until = ctx->roundCount + 1;
     
    if (sum >= t1) {
        const int hood = sum * k2510Mul;
        if (self.hood_bank_.quantity_of(k2510HoodSrc) > 0) {
            self.hood_bank_.refresh_source(k2510HoodSrc, hood);    
        } else {
            self.hood_bank_.add(ShieldBank::kSoulShieldPriority, hood,
                                k2510HoodSrc,  0);
        }
        write_int(ctx, k2510AmpUntil + owner, until);
    } else {
        erase_key(ctx, k2510AmpUntil + owner);    
    }
     
    if (sum <= t2) {
        const int shield = pp_lost_sum(self) * k2510Mul;
        if (self.shield_bank_.quantity_of(k2510ShieldSrc) > 0) {
            self.shield_bank_.refresh_source(k2510ShieldSrc, shield);
        } else {
            self.shield_bank_.add(ShieldBank::kSoulShieldPriority, shield,
                                  k2510ShieldSrc,  0);
        }
        write_int(ctx, k2510ImmuneUntil + owner, until);
    } else {
        erase_key(ctx, k2510ImmuneUntil + owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult k2510_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, 2510)) {
        return EffectResult::kOk;
    }
    const int immune_until = read_int(ctx, k2510ImmuneUntil + owner);
    if (immune_until > 0 && immune_until == ctx->roundCount) {
         
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                             0,  1,
                             k2510ImmuneHandle,  true,
                            EffectScope::ON_STAGE,  0,
                             2510, ImmunityTier::Ancient);
    }
    erase_key(ctx, k2510ImmuneUntil + owner);    
    const int amp_until = read_int(ctx, k2510AmpUntil + owner);
    if (amp_until != 0 && amp_until < ctx->roundCount) {
        erase_key(ctx, k2510AmpUntil + owner);    
    }
    return EffectResult::kOk;
}

 
EffectResult k2510_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (ctx->plugin_storage.count(kWire2510 + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(kWire2510 + owner, 1);
     
    ctx->event_center_.register_watcher(EventType::EVENT_HIT, owner, ctx->roundCount, 0, false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner || c->is_boss_challenge || !onstage_has_soul_mark(c,owner,2510)) return;
            const int i=c->roundChoice[owner][1], foe=1-owner;
            if (i<0 || i>=5) return;
            const auto& sk=c->getPet(owner).skills[i];
            if (sk.pp<0) return;
            const int lost=sk.maxPP-sk.pp;
            if (lost>=5) {
                g_core->apply_anomaly_checked(c,foe,39,random_anomaly_duration(),owner,100,ChanceSource::SoulMark);
            } else if (lost>0 && c->roundChoice[foe][0]==1) {
                const int j=c->roundChoice[foe][1];
                if (j>=0 && j<5) set_pp_slot(c,foe,j,std::max(0,c->getPet(foe).skills[j].pp-lost));
            }
        },WatcherScope::TEAM,ctx->watcher_valid_id[owner],2510);
    ctx->register_default_pink_effect(
        PinkDamagePhase::AMP, owner,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;    
            }
            PinkDamageResolved& p = c->resolvedPink;
            if (p.actor != owner || p.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 2510) || c->is_boss_challenge) {
                return;
            }
            const int amp_until = read_int(c, k2510AmpUntil + owner);
            if (amp_until <= 0 || amp_until != c->roundCount) {
                return;    
            }
            p.final = p.final * (100 + k2510AmpPct) / 100;
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(2475, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k2475_arm,
                               false,  true, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(2477, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k2477_arm,
                               false,  true, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k2477_round_start,
                               false,  false, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(2510, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k2510_arm,
                               false,  true, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k2510_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_OLD_ROUND_END_2, &k2510_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});
