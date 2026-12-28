 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1354;
constexpr int kBranchBase = 990377000;     
constexpr int kHitStampBase = 990377100;   
constexpr int kCompBase = 990377200;       
constexpr int kFearCode = static_cast<int>(AbnormalStatusId::Fear);    

 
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

 
bool executed_this_round(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->skill_use_seq[owner] > ctx->ws.skill_use_seq_round_start[owner];
}

bool executed_is_attack(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute);
}

 
EffectResult k377_1354_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int crit_pct = db_at(row, 0, 50);
    const int dodge_pct = db_at(row, 2, 50);
    const int comp_pct = db_at(row, 3, 50);

     
    const unsigned long long comp_key = kCompBase + a.owner;
    if (const auto it = ctx->plugin_storage.find(comp_key);
        it != ctx->plugin_storage.end() && any_int_or(it->second, 0) == 1) {
        if (comp_pct > 0) {
            ctx->ws.damage_add_pct[a.owner] += static_cast<float>(comp_pct);
        }
        ctx->plugin_storage.erase(comp_key);
    }

     
    ElfPet& self = ctx->getPet(a.owner);
    ElfPet& foe = ctx->getPet(1 - a.owner);
    int branch = 0;
    if (self.hp > foe.hp && self.hp > 0 && foe.hp > 0) {
        branch = 1;
        if (crit_pct > 0) {
            ctx->ws.crit_rate_add[a.owner] += static_cast<float>(crit_pct);
        }
    } else if (self.hp < foe.hp && self.hp > 0 && foe.hp > 0) {
        branch = 2;
        if (dodge_pct > 0) {
            ctx->ws.dodge_rate[a.owner] = dodge_pct / 100.0f;
        }
    }
    ctx->plugin_storage.insert_or_assign(
        static_cast<unsigned long long>(kBranchBase + a.owner), std::any{branch});
    return EffectResult::kOk;
}

 
EffectResult k377_1354_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const unsigned long long branch_key = kBranchBase + a.owner;
    const auto bit = ctx->plugin_storage.find(branch_key);
    const int branch = bit != ctx->plugin_storage.end() ? any_int_or(bit->second, 0) : 0;

    const HostRow row = host_row(ctx, a, kMarkId);
    if (branch == 1) {
         
        const int fear_pct = db_at(row, 1, 100);
        if (fear_pct > 0 && executed_this_round(ctx, a.owner)
            && executed_is_attack(ctx, a.owner) && !ctx->crit_happened[a.owner]) {
            (void)g_core->apply_anomaly_checked(ctx, 1 - a.owner, kFearCode,
                                                random_anomaly_duration(), a.owner,
                                                fear_pct, ChanceSource::SoulMark);
        }
    } else if (branch == 2) {
         
        const auto hit = ctx->plugin_storage.find(
            static_cast<unsigned long long>(kHitStampBase + a.owner));
        if (hit != ctx->plugin_storage.end()
            && any_int_or(hit->second, -1) == ctx->roundCount) {
            ctx->plugin_storage.insert_or_assign(
                static_cast<unsigned long long>(kCompBase + a.owner), std::any{1});
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k377_1354_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const unsigned long long wired = 990377300ULL + a.owner;
    if (ctx->plugin_storage.count(wired)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(wired, 1);
    const int owner = a.owner;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            c->plugin_storage.insert_or_assign(
                static_cast<unsigned long long>(kHitStampBase + owner),
                std::any{c->roundCount});
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k377_1354_enter,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k377_1354_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k377_1354_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
