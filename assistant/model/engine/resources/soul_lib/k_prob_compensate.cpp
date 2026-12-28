 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int kWired810 = 991810000;     
constexpr int kAudit810 = 991811000;     
constexpr int kWired996 = 991996000;     
constexpr int kAudit996 = 991997000;     
constexpr int kWired1015 = 992015000;    
constexpr int kAudit1015Burn = 992016000;    
constexpr int kAudit1015Blind = 992017000;   
constexpr int kWired1040 = 992040000;    
constexpr int kAudit1040 = 992041000;    
constexpr int kPending1040 = 992042000;  

 
 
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

 
 

 
 
 

EffectResult k810_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 810)) {
        return EffectResult::kOk;
    }
    const int key = kWired810 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);
     
     
    const HostRow row = host_row(ctx, a, 810);
    const int pct = db_at(row, 0, 50);    
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 810)) {
                return;
            }
            c->plugin_storage[kAudit810 + owner] = pct;    
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, 1 - owner, static_cast<int>(AbnormalStatusId::Frostbite),
                random_anomaly_duration(), owner, pct, ChanceSource::SoulMark);
            if (!anomaly_triggered(r)) {
                 
                (void)g_core->break_round_effects(c, 1 - owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 

 
EffectResult k996_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 996)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, 996);
    const int amount = db_at(row, 0, 200);    
    if (amount <= 0) {
        return EffectResult::kOk;
    }
     
    (void)g_core->heal_amount(ctx, owner, amount);
     
    if (ctx->getPet(1 - owner).hp > 0) {
        (void)g_core->deal_pink_damage(ctx, 1 - owner, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult k996_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 996)) {
        return EffectResult::kOk;
    }
    const int key = kWired996 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
     
    const HostRow row = host_row(ctx, a, 996);
    const int pct = db_at(row, 1, 50);     
    const int denom = db_at(row, 2, 3);    
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct, denom](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked || !g_core->deal_pink_damage) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, 996)) {
                return;
            }
            c->plugin_storage[kAudit996 + owner] = pct;    
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, 1 - owner, static_cast<int>(AbnormalStatusId::Paralysis),
                random_anomaly_duration(), owner, pct, ChanceSource::SoulMark);
            if (anomaly_triggered(r)) {
                return;
            }
             
             
            if (denom <= 0) {
                return;
            }
            const int opp = 1 - owner;
            const int dmg = resolve_pet_max_hp(c->getPet(opp)) / denom;
            if (dmg > 0 && c->getPet(opp).hp > 0) {
                (void)g_core->deal_pink_damage(c, opp, dmg, DamageKind::FIXED, owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 

EffectResult k1015_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 1015)) {
        return EffectResult::kOk;
    }
    const int key = kWired1015 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
     
    const HostRow row = host_row(ctx, a, 1015);
    const int burn_pct = db_at(row, 0, 50);     
    const int blind_pct = db_at(row, 1, 50);    
    if (burn_pct <= 0 && blind_pct <= 0) {
        return EffectResult::kOk;    
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, burn_pct, blind_pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, 1015)) {
                return;
            }
            c->plugin_storage[kAudit1015Burn + owner] = burn_pct;    
            if (burn_pct > 0) {
                const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                    c, 1 - owner, static_cast<int>(AbnormalStatusId::Burn),
                    random_anomaly_duration(), owner, burn_pct, ChanceSource::SoulMark);
                if (anomaly_triggered(r)) {
                    return;
                }
            }
             
            c->plugin_storage[kAudit1015Blind + owner] = blind_pct;    
            if (blind_pct > 0) {
                (void)g_core->apply_anomaly_checked(
                    c, 1 - owner, static_cast<int>(AbnormalStatusId::Blind),
                    random_anomaly_duration(), owner, blind_pct, ChanceSource::SoulMark);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 

 
EffectResult k1040_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, 1040)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const bool full = self.hp > 0 && self.hp == resolve_pet_max_hp(self);
    ctx->plugin_storage[kPending1040 + owner] = full ? 1 : 0;
    return EffectResult::kOk;
}

 
EffectResult k1040_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 1040)) {
        return EffectResult::kOk;
    }
    const int key = kWired1040 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
                return;
            }
            if (ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 1040)) {
                return;
            }
            const auto pit = c->plugin_storage.find(kPending1040 + owner);
            if (pit == c->plugin_storage.end() || any_int_or(pit->second, 0) != 1) {
                return;    
            }
            c->plugin_storage.erase(pit);    
            c->plugin_storage[kAudit1040 + owner] = 100;    
            const bool landed = anomaly_triggered(g_core->apply_anomaly_checked(
                c, 1 - owner, static_cast<int>(AbnormalStatusId::Fear),
                random_anomaly_duration(), owner, 100, ChanceSource::SoulMark));
             
            if (!landed) {
                (void)g_core->break_round_effects(c, 1 - owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult k1040_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1040)) {
        return EffectResult::kOk;
    }
     
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp > 0) {
        const HostRow row = host_row(ctx, a, 1040);
        const int pct = db_at(row, 0, 50);    
        const int lost = resolve_pet_max_hp(self) - self.hp;
        if (pct > 0 && lost > 0) {
            (void)g_core->heal_amount(ctx, owner, lost * pct / 100);
        }
    }
     
    if (g_core->break_round_effects) {
        const auto pit = ctx->plugin_storage.find(kPending1040 + owner);
        if (pit != ctx->plugin_storage.end()) {
            ctx->plugin_storage.erase(pit);
            (void)g_core->break_round_effects(ctx, 1 - owner);
        }
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(810,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k810_arm,
                         false,  true, SoulScope::STAGE,
                         true)});

SOUL_PROGRAM(996,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k996_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k996_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});

SOUL_PROGRAM(1015,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1015_arm,
                         false,  true, SoulScope::STAGE,
                         true)});

SOUL_PROGRAM(1040,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1040_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k1040_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k1040_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
