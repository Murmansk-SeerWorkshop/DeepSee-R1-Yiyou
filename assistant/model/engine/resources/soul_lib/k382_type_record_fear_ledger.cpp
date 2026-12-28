 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 2501;
constexpr int kFearId = static_cast<int>(AbnormalStatusId::Fear);
constexpr int kFearDuration = 3;       
constexpr int kBonusBase = 200;        
constexpr int kBonusStep = 100;        
constexpr int kDrainStepPct = 10;      

 
struct K382Runtime {
    int last_type = -1;       
    int same_round = -1;      
    int atk_procs = 0;        
    int attr_procs = 0;       
};

K382Runtime& k382_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K382Runtime{};
    }
    return std::any_cast<K382Runtime&>(storage[kMarkId]);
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

 
 
 
bool foe_feared(BattleContext* ctx, int opp) {
    return g_core && g_core->has_active_anomaly &&
           g_core->has_active_anomaly(ctx, opp, kFearId);
}

int fear_remaining(BattleContext* ctx, int opp) {
    if (!g_core || !g_core->get_abnormal_status_end_round) {
        return 0;
    }
    const int end_round = g_core->get_abnormal_status_end_round(ctx, opp, kFearId);
    return end_round > ctx->roundCount ? end_round - ctx->roundCount : 0;
}

 
void shift_fear_rounds(BattleContext* ctx, int opp, int delta) {
    if (!g_core || !g_core->set_anomaly_rounds || !foe_feared(ctx, opp)) {
        return;
    }
    const int remaining = fear_remaining(ctx, opp);
    int next = remaining + delta;
    if (next < 0) {
        next = 0;
    }
    (void)g_core->set_anomaly_rounds(ctx, opp, kFearId, next);
}

 
bool foe_executed_this_round(const BattleContext* ctx, int opp) {
    if (!ctx || opp < 0 || opp > 1) {
        return false;
    }
    return ctx->skill_use_seq[opp] > ctx->ws.skill_use_seq_round_start[opp];
}

 
bool used_attack_skill(BattleContext* ctx, int side) {
    if (!ctx || ctx->roundChoice[side][0] != 1  ) {
        return false;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= 5) {
        return false;
    }
    return ctx->getPet(side).skills[idx].type != SkillType::Attribute;
}

 
EffectResult k382_2501_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    if (!foe_executed_this_round(ctx, opp)) {
        return EffectResult::kOk;    
    }
    const int type = ctx->ws.skill_type_view[opp];
    K382Runtime& rt = k382_runtime(ctx, owner);
    if (rt.last_type >= 0) {
        if (type == rt.last_type) {
            rt.same_round = ctx->roundCount;    
        } else {
             
             
             
             
             
            (void)g_core->apply_anomaly_checked(ctx, opp, kFearId, kFearDuration + 1,
                                                owner, 100, ChanceSource::SoulMark);
        }
    }
    rt.last_type = type;
    return EffectResult::kOk;
}

 
EffectResult k382_2501_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    K382Runtime& rt = k382_runtime(ctx, owner);
    if (rt.same_round < 0 || rt.same_round != ctx->roundCount - 1) {
        return EffectResult::kOk;
    }
    rt.same_round = -1;    
    const int opp = 1 - owner;
    ctx->ws.preemptive_level[opp] -= 1;
    return EffectResult::kOk;
}

 
constexpr int kWiredKeyBase = 990382000;    

EffectResult k382_2501_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->fixed_damage ||
                !g_core->set_anomaly_rounds) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int opp = 1 - owner;
            if (!foe_feared(c, opp)) {
                return;
            }
            int cap = 400;
            {
                const int slot = c->find_pet_with_soulmark(owner, kMarkId);
                if (slot >= 0 && slot <= 5) {
                    const auto& db =
                        c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
                    if (db.size() > 1 && db[1] > 0) {
                        cap = db[1];
                    }
                }
            }
            K382Runtime& rt = k382_runtime(c, owner);
            int bonus = kBonusBase + kBonusStep * rt.atk_procs;
            if (bonus > cap) {
                bonus = cap;
            }
            shift_fear_rounds(c, opp, -1);
            (void)g_core->fixed_damage(c, opp, bonus);
            ++rt.atk_procs;
        });
    return EffectResult::kOk;
}

 
EffectResult k382_2501_on_skill_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (used_attack_skill(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - owner;
    if (!foe_feared(ctx, opp)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int start_pct = db_at(row, 2, 40);
    const int floor_pct = db_at(row, 3, 20);
    K382Runtime& rt = k382_runtime(ctx, owner);
    int pct = start_pct - kDrainStepPct * rt.attr_procs;
    if (pct < floor_pct) {
        pct = floor_pct;
    }
    shift_fear_rounds(ctx, opp, +1);
    if (ctx->getPet(opp).hp > 0 && pct > 0) {
        (void)absorb_hp::take(ctx, owner, opp, resolve_pet_max_hp(ctx->getPet(opp)) * pct / 100, DamageKind::PERCENT_VALUE);
    }
    ++rt.attr_procs;
    return EffectResult::kOk;
}

}   

 
 
 
 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k382_2501_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k382_2501_round_end,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k382_2501_fmr,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_ON_SKILL_HIT, &k382_2501_on_skill_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_ON_SKILL_HIT, &k382_2501_on_skill_hit,
                         false,  false, SoulScope::STAGE,
                         true)});
