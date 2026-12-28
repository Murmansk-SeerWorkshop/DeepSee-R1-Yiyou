 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <entities/skills.h>

namespace {

constexpr int kMarkId = 1223;
constexpr int kThresholdFallback = 300;    
constexpr int kRoundsFallback = 2;         

 
constexpr int kWindowStartKey = 1223001;    
constexpr int kWindowRoundsKey = 1223002;   

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, int owner, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = ctx->find_pet_with_soulmark(owner, mark_id);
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

 
bool used_attack_skill(BattleContext* ctx, int owner) {
    if (!ctx || ctx->roundChoice[owner][0] != 1  ) {
        return false;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5) {
        return false;
    }
    return ctx->getPet(owner).skills[idx].type != SkillType::Attribute;
}

 
EffectResult k300_1223_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int wired_key = kWindowRoundsKey + 10000 + owner;    
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired_key, 1);

    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.amount <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
             
             
             
             
             
             
            if (!used_attack_skill(c, owner)) {
                return;    
            }
            const HostRow row = host_row(c, owner, kMarkId);
            const int threshold = row.valid ? db_at(row, 0, kThresholdFallback)
                                           : kThresholdFallback;
            const int rounds = row.valid ? db_at(row, 1, kRoundsFallback)
                                        : kRoundsFallback;
            if (threshold <= 0 || rounds <= 0) {
                return;
            }
            if (ev.amount >= threshold) {
                return;    
            }
             
             
             
             
             
             
            c->plugin_storage[kWindowStartKey + owner] = c->roundCount + 1;
            c->plugin_storage[kWindowRoundsKey + owner] = rounds;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k300_1223_before_skill_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const auto start_it = ctx->plugin_storage.find(kWindowStartKey + owner);
    const auto len_it = ctx->plugin_storage.find(kWindowRoundsKey + owner);
    if (start_it == ctx->plugin_storage.end() || len_it == ctx->plugin_storage.end()) {
        return EffectResult::kOk;    
    }
    const int start = any_int_or(start_it->second, -1);
    const int len = any_int_or(len_it->second, 0);
    if (len <= 0 || ctx->roundCount < start || ctx->roundCount >= start + len) {
        return EffectResult::kOk;    
    }
    ctx->ws.must_crit[owner] = true;    
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k300_1223_arm,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT, &k300_1223_before_skill_hit,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_SECOND_BEFORE_SKILL_HIT, &k300_1223_before_skill_hit,
                         false,  false, SoulScope::STAGE,
                         false)});
