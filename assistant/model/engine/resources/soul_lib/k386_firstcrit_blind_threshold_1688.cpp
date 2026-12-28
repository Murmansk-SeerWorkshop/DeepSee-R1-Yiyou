 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1688;
constexpr int kBlindId = static_cast<int>(AbnormalStatusId::Blind);
constexpr int kWiredKeyBase = 990386000;        
constexpr int kNextCritStampBase = 990386100;   
constexpr int kFirstRoundActiveBase = 990386200;  
 
 
 
 

 
struct K386Runtime {
    int epoch = -1;
    int entry_round = -1;     
    bool blind_done = false;  
};

K386Runtime& runtime_of(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K386Runtime{};
    }
    return std::any_cast<K386Runtime&>(storage[kMarkId]);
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

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    const auto* p = std::any_cast<int>(&it->second);
    return p ? *p : 0;
}

 
bool used_attack_this_round(const BattleContext* ctx, int side) {
    if (ctx->skill_use_seq[side] <= ctx->ws.skill_use_seq_round_start[side]) {
        return false;    
    }
    return ctx->ws.skill_type_view[side] != static_cast<int>(SkillType::Attribute);
}

 
 
 
 
 
EffectResult k386_1688_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage ||
        !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    K386Runtime& rt = runtime_of(ctx, owner);
    if (rt.epoch != ctx->pipeline_valid_id[owner]) {
        rt = K386Runtime{};
        rt.epoch = ctx->pipeline_valid_id[owner];
        ctx->plugin_storage.erase(kFirstRoundActiveBase + owner);    
    }
    const int wired_key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired_key, 1);
    const HostRow row = host_row(ctx, a, kMarkId);
    const int low_gate = db_at(row, 3, 300);
    const int high_gate = db_at(row, 5, 300);
    const int denom = db_at(row, 6, 3);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, low_gate, high_gate, denom](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core ||
                !g_core->deal_pink_damage || !g_core->apply_anomaly_checked) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            K386Runtime& rt = runtime_of(c, owner);
            if (rt.epoch != c->pipeline_valid_id[owner]) {
                return;    
            }
             
            if (read_int(c, kFirstRoundActiveBase + owner) && !rt.blind_done) {
                rt.blind_done = true;
                (void)g_core->apply_anomaly_checked(
                    c, 1 - owner, kBlindId, random_anomaly_duration(), owner, 100,
                    ChanceSource::SoulMark);
            }
             
            if (d.final < low_gate) {
                c->plugin_storage[kNextCritStampBase + owner] = 1;
            }
            if (d.final > high_gate) {
                const int amount =
                    resolve_pet_max_hp(c->getPet(1 - owner)) / denom;
                if (amount > 0) {
                    (void)g_core->deal_pink_damage(c, 1 - owner, amount,
                                                   DamageKind::FIXED, owner);
                }
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k386_1688_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    K386Runtime& rt = runtime_of(ctx, a.owner);
    if (rt.entry_round < 0) {
        rt.entry_round = ctx->roundCount;    
    }
     
     
     
    return EffectResult::kOk;
}

 
EffectResult k386_1688_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K386Runtime& rt = runtime_of(ctx, owner);
    if (rt.entry_round == ctx->roundCount) {
        ctx->ws.must_crit[owner] = true;    
        ctx->plugin_storage[kFirstRoundActiveBase + owner] = 1;   
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kNextCritStampBase + owner);
    if (it != ctx->plugin_storage.end()) {
        ctx->plugin_storage.erase(it);    
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

 
EffectResult k386_1688_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    K386Runtime& rt = runtime_of(ctx, owner);
    if (!read_int(ctx, kFirstRoundActiveBase + owner)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.erase(kFirstRoundActiveBase + owner);   
    if (used_attack_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    for (int i = 0; i < 6; ++i) {
        (void)g_core->stat_change(ctx, owner, i, 1);    
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k386_1688_enter,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k386_1688_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k386_1688_fmr,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k386_1688_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
