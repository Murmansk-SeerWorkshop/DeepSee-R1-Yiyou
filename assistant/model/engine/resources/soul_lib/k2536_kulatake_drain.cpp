 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 2152;
constexpr int kDrainSlotsFallback = 4;     
constexpr int kDrainLevelFallback = 1;     
constexpr int kPpDrainFallback = 2;       
constexpr int kFixedFallback = 300;        
constexpr int kFifthSkillSlot = 4;         

constexpr int kPreemptFlagBase = 992152000;    
constexpr int kFixedFlagBase = 992152100;      
constexpr int kTookDamageBase = 992152200;     
constexpr int kPickMaskBase = 992152400;       

 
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

int flag_get(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second, 0);
}

 
EffectResult k2536_2152_on_skill_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    const int idx = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (idx < 0 || idx >= static_cast<int>(skills.size())) {
        return EffectResult::kOk;
    }
    const bool is_attribute = skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute;
    const HostRow row = host_row(ctx, a, kMarkId);
    const int opp = ctx->opponent(owner);

    if (!is_attribute) {
         
        const int slots = db_at(row, 0, kDrainSlotsFallback);
        const int level = db_at(row, 1, kDrainLevelFallback);
        if (slots <= 0 || level <= 0 || !g_core || !g_core->stat_drop || !g_core->stat_change) {
            return EffectResult::kOk;
        }
        int picked[6] = {};
        int done = 0;
        int guard = 0;
        while (done < slots && guard < 100) {
            ++guard;
            const int slot = choose_soul_range(*ctx, kMarkId, 0, owner, opp, 0, 5);
            if (picked[slot]) {
                continue;    
            }
            picked[slot] = 1;
            ++done;
            ctx->plugin_storage[kPickMaskBase + owner] =
                ctx->plugin_storage.count(kPickMaskBase + owner)
                    ? (any_int_or(ctx->plugin_storage[kPickMaskBase + owner]) | (1 << slot))
                    : (1 << slot);    
             
             
            if (g_core->stat_drop(ctx, opp, slot, level, owner) == StatDropResult::SUCCESS) {
                (void)g_core->stat_change(ctx, owner, slot, level);
            }
             
             
        }
        return EffectResult::kOk;
    }

     
    const int pp_down = db_at(row, 2, kPpDrainFallback);
    if (pp_down <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& foe = ctx->getPet(opp);
    if (foe.skills.size() <= static_cast<std::size_t>(kFifthSkillSlot)) {
        return EffectResult::kOk;
    }
    Skills& fifth = foe.skills[static_cast<std::size_t>(kFifthSkillSlot)];
    if (fifth.pp == -1) {
        return EffectResult::kOk;    
    }
    const int before = fifth.pp;
    fifth.pp = std::max(0, fifth.pp - pp_down);
    if (fifth.pp != before) {
         
        ctx->event_center_.emit(BattleEvent{
            EventType::EVENT_PP_REDUCED,  owner, opp,
             before - fifth.pp, static_cast<int>(ctx->currentState),
             -1,  false,  kFifthSkillSlot});
    }
    return EffectResult::kOk;
}

 
EffectResult k2536_2152_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const bool took_damage = flag_get(ctx, kTookDamageBase + owner) == 1;
    if (!took_damage) {
        ctx->plugin_storage[kPreemptFlagBase + owner] = 1;    
    } else {
        ctx->plugin_storage[kFixedFlagBase + owner] = ctx->roundCount + 1;   
    }
    return EffectResult::kOk;
}

 
EffectResult k2536_2152_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int key = kPreemptFlagBase + owner;
    if (!ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(key);    
    ctx->ws.preemptive_level[owner] += 1;    
    return EffectResult::kOk;
}

 
EffectResult k2536_2152_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int key = kFixedFlagBase + owner;
    const int armed_round = flag_get(ctx, key);
    if (armed_round <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(key);    
    if (armed_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int fixed = db_at(row, 4, kFixedFallback);
    if (fixed <= 0) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, opp, fixed, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
EffectResult k2536_2152_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired_key = 992152300 + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired_key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.amount <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            wctx->plugin_storage[kTookDamageBase + owner] = 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k2536_2152_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_ON_SKILL_HIT, &k2536_2152_on_skill_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_ON_SKILL_HIT, &k2536_2152_on_skill_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k2536_2152_round_end,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k2536_2152_fmr,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k2536_2152_skill_effect,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k2536_2152_skill_effect,
                         false,  false, SoulScope::STAGE,
                         true)});
