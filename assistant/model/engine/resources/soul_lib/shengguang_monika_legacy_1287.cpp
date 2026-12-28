 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../monika_runtime.h"

namespace {

constexpr int kMarkLegacy = 1287;
constexpr int kLegacyNzCap = 4;              
constexpr int kLegacyImmuneSrcId = 12871;    

inline bool onstage_1287(BattleContext* ctx, int owner) {
    return ctx->on_stage[owner] >= 0 && ctx->on_stage[owner] < 6
        && ctx->getPet(owner).soulMark.id == kMarkLegacy;
}

inline int nz_get(BattleContext* ctx, int owner) {
    return moni_pub_get(ctx->plugin_storage, kMoniPubNz + owner);
}

 
 
bool chose_skill_this_round(const BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->roundChoice[side][0] == 1;
}

bool selected_skill_is_attack(BattleContext* ctx, int side) {
    if (!chose_skill_this_round(ctx, side)) {
        return false;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(side).skills.size())) {
        return false;
    }
    return ctx->getPet(side).skills[static_cast<std::size_t>(idx)].type
        != SkillType::Attribute;
}

 
void monika_legacy_on_enter(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1 || !onstage_1287(ctx, owner)) {
        return;
    }
    auto& oss = ctx->getPet(owner).on_stage_storage;
    if (oss.count(kMarkLegacy)) {
        return;    
    }
    oss[kMarkLegacy] = true;
     
     
    ElfPet& me = ctx->getPet(owner);
    const bool first = !me.soulmark_storage.count(2492101);
    me.soulmark_storage[2492101] = 1;
    const int gain = first ? 4 : 2;
    moni_pub_set(ctx->plugin_storage, kMoniPubNz + owner,
                 gain > kLegacyNzCap ? kLegacyNzCap : gain);
}

EffectResult monika_legacy_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_1287(ctx, owner)) {
        return EffectResult::kOk;
    }
    const int nz = nz_get(ctx, owner);
    if (nz <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  1, kLegacyImmuneSrcId,
                         false, EffectScope::ON_STAGE,
                         0,  1287, ImmunityTier::Modern,
                         nullptr, [owner](BattleContext* c, int) {
                            return roll_soul_gate(*c, kMarkLegacy, 0, owner, owner, 25, 100);
                        });
     
     
    int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = 8;
            break;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult monika_legacy_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_1287(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (nz_get(ctx, owner) > 0 && selected_skill_is_attack(ctx, owner)) {
        ctx->ws.preemptive_level[owner] += 1;
    }
    return EffectResult::kOk;
}

 
 
EffectResult monika_legacy_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_1287(ctx, owner)) {
        return EffectResult::kOk;
    }
    const bool selected = ctx->roundChoice[owner][0] == 1  ;
    const bool used = selected && ctx->ws.skill_pp_cost_consumed[owner];
    int nz = nz_get(ctx, owner);
    nz = used ? (nz > 0 ? nz - 1 : 0)
              : (nz < kLegacyNzCap ? nz + 1 : kLegacyNzCap);
    moni_pub_set(ctx->plugin_storage, kMoniPubNz + owner, nz);
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(1287, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &monika_legacy_round_start),
                    SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &monika_legacy_move_right),
                    SoulMarkNodeRef(State::BATTLE_ROUND_END, &monika_legacy_round_end)});
SOUL_MARK_HOOKS(1287, &monika_legacy_on_enter, nullptr);
