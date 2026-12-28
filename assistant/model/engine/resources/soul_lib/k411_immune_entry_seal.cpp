 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "../entry_window.h"
#include "common.h"
#include "../absorb.h"
#include "../moves_lib/foe_bound.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int kWired1480 = 990411000;      
constexpr int kAudit1480Pct = 990411100;   
constexpr int k1480FailCnt = 990411200;    
constexpr int k1480HitFlag = 990411300;    
constexpr int kWired1528 = 990411400;      
constexpr int k1528AmpStacks = 990411500;  
constexpr int k1528LowFlag = 990411600;    
constexpr int k1528HighFlag = 990411700;   

constexpr int kMark1480 = 1480;
constexpr int kMark1528 = 1528;
constexpr int kMoonlightSpeciesId = 3866;    
constexpr int kCombatStatSlots = 6;          

 
int atk_panel(const ElfPet& pet) {
    return pet.numericalBase[NumericalPropertyIndex::PHYSICAL_ATTACK];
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

 
int flag_of(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second, 0);
}

void set_flag(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

void clear_flag(BattleContext* ctx, int key) {
    ctx->plugin_storage.erase(key);
}

 
 
void drop_all_six(BattleContext* ctx, int target, int actor) {
    if (!ctx || !g_core || !g_core->stat_drop) {
        return;
    }
    for (int i = 0; i < kCombatStatSlots; ++i) {
        (void)g_core->stat_drop(ctx, target, i,  1, actor);
    }
}

 
void raise_all_six(BattleContext* ctx, int target) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return;
    }
    for (int i = 0; i < kCombatStatSlots; ++i) {
        (void)g_core->stat_change(ctx, target, i,  1);
    }
}

 
 
 
 

 
 
 
bool armed_this_epoch(BattleContext* ctx, int owner, int key) {
    const auto it = ctx->plugin_storage.find(key);
    const int cur = ctx->pipeline_valid_id[owner];
    if (it != ctx->plugin_storage.end() && any_int_or(it->second, -1) == cur) {
        return true;
    }
    ctx->plugin_storage[key] = cur;
    return false;
}

EffectResult k1480_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, kMark1480)) {
        return EffectResult::kOk;
    }
     
    const int watcher_key = kWired1480 + owner;
    if (!ctx->plugin_storage.count(watcher_key)) {
        ctx->plugin_storage.emplace(watcher_key, 1);
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c) {
                    return;
                }
                if (ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                    return;    
                }
                if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                    return;    
                }
                if (!onstage_has_soul_mark(c, owner, kMark1480)) {
                    return;
                }
                c->plugin_storage[k1480HitFlag + owner] = 1;
            },
            WatcherScope::TEAM);
    }
     
    if (armed_this_epoch(ctx, owner, kWired1480 * 2 + owner)) {
        return EffectResult::kOk;    
    }
     
    const HostRow row = host_row(ctx, a, kMark1480);
    const int immune_pct = db_at(row, 0, 40);    

     
    ctx->register_damage_effect(
        DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [owner, immune_pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core) {
                return;
            }
            if (c->is_boss_challenge) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMark1480)) {
                return;
            }
            c->plugin_storage[kAudit1480Pct + owner] = immune_pct;    
             
            if (!roll_soul_percent(*c, kMark1480, 0, owner, d.attackerId, immune_pct)) {
                 
                const int cnt_key = k1480FailCnt + owner;
                c->plugin_storage[cnt_key] = flag_of(c, cnt_key) + 1;
                return;
            }
             
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
        });
    return EffectResult::kOk;
}

 
 
EffectResult k1480_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark1480)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const ElfPet& self = ctx->getPet(owner);

     
    const int fail_key = k1480FailCnt + owner;
    const int fails = flag_of(ctx, fail_key);
    ctx->plugin_storage.erase(fail_key);
    if (fails > 0 && self.hp > 0) {
        const HostRow row = host_row(ctx, a, kMark1480);
        const int pct = db_at(row, 1, 40);    
        const int attach = atk_panel(self) * pct / 100;
        if (attach > 0) {
            for (int i = 0; i < fails; ++i) {
                if (ctx->getPet(opp).hp > 0) {
                    (void)g_core->deal_pink_damage(ctx, opp, attach,
                                                   DamageKind::PERCENT_VALUE, owner);
                }
            }
        }
    }

     
    const int hit_key = k1480HitFlag + owner;
    const bool hit = flag_of(ctx, hit_key) == 1;
    ctx->plugin_storage.erase(hit_key);
    if (hit) {
        drop_all_six(ctx, opp, owner);    
    } else {
        raise_all_six(ctx, owner);        
    }
    return EffectResult::kOk;
}

 
 
 
 

 
bool roster_has_moonlight(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    for (const ElfPet& pet : ctx->seerRobot[owner].elfPets) {
        if (pet.id == kMoonlightSpeciesId) {
            return true;
        }
    }
    return false;
}

 
 
 
 
 
 
 
EffectResult k1528_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1528)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1528);

     
    const int key = kWired1528 + owner;
    if (!ctx->plugin_storage.count(key)) {
        ctx->plugin_storage.emplace(key, 1);
        const int amp_step = db_at(row, 1, 10);    
        const int drain_amount = db_at(row, 6, 300);   

         
         
         
         
         
        ctx->register_default_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [owner, amp_step](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner || !g_core) {
                    return;
                }
                if (c->is_boss_challenge) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                 
                 
                 
                if (c->getPet(bucket_owner).id != kMoonlightSpeciesId) {
                    return;
                }
                const int stacks = flag_of(c, k1528AmpStacks + owner);
                const int cur_pct = stacks * amp_step;
                if (cur_pct <= 0) {
                    return;
                }
                d.addPct += cur_pct;
                d.final = d.final * (100 + cur_pct) / 100;
            });

         
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner, drain_amount](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner || !g_core || !g_core->deal_pink_damage
                    || !g_core->heal_amount) {
                    return;
                }
                if (c->is_boss_challenge) {
                    return;
                }
                const DamageSnapshot& d = c->resolvedDamage;
                 
                 
                if (d.attackerId != owner || !d.isRed ||
                    c->ws.skill_type_view[owner] == static_cast<int>(SkillType::Attribute) ||
                    c->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, kMark1528)) {
                    return;
                }
                if (flag_of(c, k1528HighFlag + owner) != 1 || drain_amount <= 0) {
                    return;
                }
                const int opp = c->opponent(owner);
                if (c->getPet(opp).hp <= 0) {
                    return;
                }
                (void)absorb_hp::take(c, owner, opp, drain_amount, DamageKind::FIXED);
            });
    }

     
    if (armed_this_epoch(ctx, owner, kWired1528 * 2 + owner)) {
        return EffectResult::kOk;
    }
    const int seal_rounds = db_at(row, 0, 2);    
    const int amp_step2 = db_at(row, 1, 10);
    const int amp_cap = db_at(row, 2, 50);       

     
    foe_bound::seal(ctx, owner, kMark1528, SealKind::SEAL_ATTRIBUTE, seal_rounds, true, entry_window::first(ctx));

     
     
    if (amp_step2 > 0 && amp_cap > 0 && roster_has_moonlight(ctx, owner)) {
        const int max_stacks = amp_cap / amp_step2;
        const int cur = flag_of(ctx, k1528AmpStacks + owner);
        if (cur < max_stacks) {
            ctx->plugin_storage[k1528AmpStacks + owner] = cur + 1;
        }
    }
    return EffectResult::kOk;
}


 
EffectResult k1528_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1528)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1528);
    const int threshold = db_at(row, 3, 300);    
    const int crit_pct = db_at(row, 5, 100);     
    const int opp = 1 - owner;
    const int foe_hp = ctx->getPet(opp).hp;

    const bool low = foe_hp < threshold;     
    const bool high = foe_hp > threshold;    
    set_flag(ctx, k1528LowFlag + owner, low ? 1 : 0);
    set_flag(ctx, k1528HighFlag + owner, high ? 1 : 0);

    if (low && crit_pct > 0 && roll_soul_percent(*ctx, kMark1528, 0, owner, owner, crit_pct)) {
        ctx->ws.must_crit[owner] = true;    
    }
    return EffectResult::kOk;
}

 
EffectResult k1528_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMark1528)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int slot = ctx->roundChoice[owner][1];
    if (flag_of(ctx, k1528LowFlag + owner) == 1 && ctx->roundChoice[owner][0] == 1 &&
        slot >= 0 && slot < 5 && ctx->getPet(owner).skills[slot].type != SkillType::Attribute) {
        const HostRow row = host_row(ctx, a, kMark1528);
        const int pl = db_at(row, 4, 1);    
        if (pl > 0) {
            ctx->ws.preemptive_level[owner] += pl;
        }
    }
    clear_flag(ctx, k1528LowFlag + owner);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMark1480,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1480_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k1480_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});

SOUL_PROGRAM(kMark1528,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1528_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k1528_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k1528_fmr,
                         false,  false, SoulScope::STAGE,
                         true)});
