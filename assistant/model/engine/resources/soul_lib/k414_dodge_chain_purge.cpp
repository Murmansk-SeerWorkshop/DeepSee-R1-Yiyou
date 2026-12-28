 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int kBase791 = 997910000;
constexpr int kWire791 = kBase791 + 0;       
constexpr int kStealRS791 = kBase791 + 10;   
constexpr int kStealRE791 = kBase791 + 20;   
constexpr int kBranch791 = kBase791 + 30;    
constexpr int kBranchRound791 = kBase791 + 40;   
 
 

constexpr int kBase821 = 998210000;
constexpr int kWire821 = kBase821 + 0;       
constexpr int kWinFrom821 = kBase821 + 10;   
constexpr int kWinTo821 = kBase821 + 20;     
constexpr int kAuditFear821 = kBase821 + 30;    
constexpr int kFearLand821 = kBase821 + 40;     
constexpr int kDodgeCnt821 = kBase821 + 50;     
constexpr int kAttachCnt821 = kBase821 + 60;    

constexpr int kBase1195 = 991195000;
constexpr int kFirst1195 = kBase1195 + 0;       
constexpr int kWire1195 = kBase1195 + 10;       
constexpr int kEntryRound1195 = kBase1195 + 20;     
 
constexpr int kPendingBurn1195 = kBase1195 + 30;    
constexpr int kAuditFirst1195 = kBase1195 + 40;     
constexpr int kAuditPurge1195 = kBase1195 + 50;     
constexpr int kPurgeCnt1195 = kBase1195 + 60;       
constexpr int kPurgeBurnLand1195 = kBase1195 + 70;  

constexpr int kIncinerate = static_cast<int>(AbnormalStatusId::Incinerate);   
constexpr int kFearCode = static_cast<int>(AbnormalStatusId::Fear);           
constexpr int kAtkSlot = 0;            
constexpr int kSpeedSlot = 4;          
constexpr int kHitSlot = 5;            

 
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

 
bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::CONVERTED;
}

 
int hp_branch(BattleContext* ctx, int owner) {
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(1 - owner);
    if (self.hp > foe.hp) {
        return 1;
    }
    if (self.hp < foe.hp) {
        return 2;
    }
    return 0;
}

 
int atk_panel(const ElfPet& pet) {
    return pet.numericalBase[NumericalPropertyIndex::PHYSICAL_ATTACK];
}

 
 
 
 
 

 
EffectResult k791_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->transfer_stat_boosts || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(kBranch791 + owner);        
    ctx->plugin_storage.erase(kBranchRound791 + owner);   
    return EffectResult::kOk;                             
}

 
 
EffectResult k791_round_start_steal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 791)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    const int moved = g_core->transfer_stat_boosts(ctx, opp, owner);
    if (moved > 0) {
        write_int(ctx, kStealRS791 + owner, read_int(ctx, kStealRS791 + owner) + moved);
    }
    return EffectResult::kOk;
}

 
EffectResult k791_round_start_branch(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, 791)) {
        return EffectResult::kOk;
    }
    const int branch = hp_branch(ctx, owner);
    write_int(ctx, kBranch791 + owner, branch);
    write_int(ctx, kBranchRound791 + owner, branch > 0 ? ctx->roundCount + 1 : 0);
    return EffectResult::kOk;
}

 
 
EffectResult k791_round_end_steal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 791)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    const int moved = g_core->transfer_stat_boosts(ctx, opp, owner);
    if (moved > 0) {
        write_int(ctx, kStealRE791 + owner, read_int(ctx, kStealRE791 + owner) + moved);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult k791_round_end_boost(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 791)) {
        return EffectResult::kOk;
    }
    const int stamp = read_int(ctx, kBranchRound791 + owner);
    if (stamp <= 0 || stamp != ctx->roundCount + 1) {
        return EffectResult::kOk;    
    }
    const int branch = read_int(ctx, kBranch791 + owner);
    if (branch != 1) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, 791);
    const int atk_up = db_at(row, 1, 2);    
    if (atk_up > 0) {
        (void)g_core->stat_change(ctx, owner, kAtkSlot, atk_up);
    }
    if (db_at(row, 3, 0) > 0) {             
        (void)g_core->stat_change(ctx, owner, kSpeedSlot, 1);
        (void)g_core->stat_change(ctx, owner, kHitSlot, 1);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 

 
 
 
 
EffectResult k821_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired = kWire821 + owner;
    if (ctx->plugin_storage.count(wired)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(wired, 1);
    const HostRow row = host_row(ctx, a, 821);
    const int fear_pct = db_at(row, 1, 50);    
    const int fixed_pct = db_at(row, 2, 25);   

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != 1 - owner) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, 821)) {
                return;
            }
             
             
            const int idx = c->roundChoice[1 - owner][1];
            const auto& skills = c->getPet(1 - owner).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;
            }
            const int win = c->roundCount + 1;
            write_int(c, kWinFrom821 + owner, win);
            write_int(c, kWinTo821 + owner, win);
            write_int(c, kDodgeCnt821 + owner, read_int(c, kDodgeCnt821 + owner) + 1);
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, fear_pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 821)) {
                return;
            }
            const int from = read_int(c, kWinFrom821 + owner);
            const int to = read_int(c, kWinTo821 + owner);
            if (from <= 0 || to < from || c->roundCount < from || c->roundCount > to) {
                return;    
            }
            const int opp = 1 - owner;
            if (c->getPet(opp).hp <= 0) {
                return;    
            }
            c->plugin_storage[kAuditFear821 + owner] = fear_pct;    
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, kFearCode, random_anomaly_duration(), owner, fear_pct,
                ChanceSource::SoulMark);
            if (anomaly_landed(r)) {
                write_int(c, kFearLand821 + owner,
                          read_int(c, kFearLand821 + owner) + 1);
            }
        },
        WatcherScope::TEAM);

     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, fixed_pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            if (c->is_boss_challenge) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 821)) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (!d.isRed || d.final <= 0 || d.attackerId != owner) {
                return;    
            }
            const ElfPet& self = c->getPet(owner);
            const int attach = atk_panel(self) * fixed_pct / 100;    
            if (attach <= 0) {
                return;    
            }
            (void)g_core->deal_pink_damage(c, 1 - owner, attach, DamageKind::FIXED,
                                           owner);
            write_int(c, kAttachCnt821 + owner, read_int(c, kAttachCnt821 + owner) + 1);
        });
    return EffectResult::kOk;
}

 
 
EffectResult k821_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, 821)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 821);
    const int dodge_pct = db_at(row, 0, 70);    
    ctx->ws.dodge_rate[a.owner] = dodge_pct / 100.0f;    
    return EffectResult::kOk;
}

 
 
EffectResult k821_pierce_tick(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, 821)) {
        return EffectResult::kOk;
    }
    const int from = read_int(ctx, kWinFrom821 + owner);
    const int to = read_int(ctx, kWinTo821 + owner);
    if (from <= 0 || to < from || ctx->roundCount < from || ctx->roundCount > to) {
        return EffectResult::kOk;
    }
    ctx->ws.boost_pierced[1 - owner] = true;
    return EffectResult::kOk;
}

 
 
 
 
 

 
 
 
EffectResult k1195_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
     
    const int epoch_key = kBase1195 + 90;
    const auto git = ctx->plugin_storage.find(epoch_key);
    if (git != ctx->plugin_storage.end()
        && any_int_or(git->second, -1) == ctx->round_effect_valid_id[owner]) {
        return EffectResult::kOk;
    }
    write_int(ctx, epoch_key, ctx->round_effect_valid_id[owner]);

    const HostRow row = host_row(ctx, a, 1195);
     
    if (!ctx->plugin_storage.count(kFirst1195 + owner)) {
        ctx->plugin_storage.emplace(kFirst1195 + owner, 1);
        if (db_at(row, 1, 100) > 0) {
            write_int(ctx, kPendingBurn1195 + owner, 1);
        }
    }
     
    write_int(ctx, kEntryRound1195 + owner, ctx->roundCount + 1);
     
    if (!ctx->plugin_storage.count(kWire1195 + owner)) {
        ctx->plugin_storage.emplace(kWire1195 + owner, 1);
        const int burn_pct = db_at(row, 1, 100);    
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner, burn_pct](BattleContext* c, const BattleEvent& ev) {
                if (!c || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.actor != owner) {
                    return;    
                }
                if (!onstage_has_soul_mark(c, owner, 1195)) {
                    return;
                }
                const auto pit = c->plugin_storage.find(kPendingBurn1195 + owner);
                if (pit == c->plugin_storage.end()
                    || any_int_or(pit->second, 0) != 1) {
                    return;    
                }
                c->plugin_storage.erase(pit);    
                const int opp = 1 - owner;
                if (c->getPet(opp).hp <= 0) {
                    return;    
                }
                c->plugin_storage[kAuditFirst1195 + owner] = burn_pct;   
                (void)g_core->apply_anomaly_checked(c, opp, kIncinerate,
                                                    random_anomaly_duration(), owner,
                                                    burn_pct, ChanceSource::SoulMark);
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
EffectResult k1195_purge(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->clear_stat_boosts || !g_core->break_round_effects
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1195)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1195);
    const int period = db_at(row, 2, 5);    
    if (period <= 0) {
        return EffectResult::kOk;
    }
    const int entry_stored = read_int(ctx, kEntryRound1195 + owner);
    const int entry = entry_stored - 1;    
    if (entry_stored <= 0 || ctx->roundCount <= entry
        || (ctx->roundCount - entry) % period != 0) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - owner;
     
    bool any_success = false;
    const int own_cleared = g_core->clear_stat_boosts_as(ctx, owner, owner);
    const int opp_cleared = g_core->clear_stat_boosts(ctx, opp);
    if (own_cleared > 0 || opp_cleared > 0) {
        any_success = true;
    }
    const BreakResult own_break = g_core->break_round_effects(ctx, owner);
    const BreakResult opp_break = g_core->break_round_effects(ctx, opp);
    if (own_break == BreakResult::SUCCESS || opp_break == BreakResult::SUCCESS) {
        any_success = true;
    }
    write_int(ctx, kPurgeCnt1195 + owner, read_int(ctx, kPurgeCnt1195 + owner) + 1);
    if (!any_success) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[kAuditPurge1195 + owner] = 100;    
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, kIncinerate, random_anomaly_duration(), owner, 100,
        ChanceSource::SoulMark);
    if (anomaly_landed(r)) {
        write_int(ctx, kPurgeBurnLand1195 + owner,
                  read_int(ctx, kPurgeBurnLand1195 + owner) + 1);
    }
    return EffectResult::kOk;
}

 
EffectResult k1195_round_start_amp(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, 1195)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1195);
    const int amp_pct = db_at(row, 3, 50);      
    const int reduce_pct = db_at(row, 4, 50);   
    const int branch = hp_branch(ctx, a.owner);
    if (branch == 1 && amp_pct > 0) {
        ctx->ws.damage_add_pct[a.owner] += static_cast<float>(amp_pct);
    } else if (branch == 2 && reduce_pct > 0) {
        ctx->ws.damage_reduce_add[a.owner][0] += reduce_pct;    
    }
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(791, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k791_enter,
                               false,  true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k791_round_start_steal,
                               false,  false),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k791_round_start_branch,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k791_round_end_steal,
                               false,  false),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k791_round_end_boost,
                               false,  false, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(821, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k821_enter,
                               false,  true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k821_round_start,
                               false,  false),
                    SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT, &k821_pierce_tick,
                               false,  false),
                    SOUL_NODE(State::BATTLE_SECOND_BEFORE_SKILL_HIT, &k821_pierce_tick,
                               false,  false)});

SOUL_PROGRAM(1195, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1195_enter,
                                false,  true),
                     SOUL_NODE(State::BATTLE_ROUND_START, &k1195_purge,
                                false,  false),
                     SOUL_NODE(State::BATTLE_ROUND_START, &k1195_round_start_amp,
                                false,  false, SoulScope::STAGE,
                                true)});
