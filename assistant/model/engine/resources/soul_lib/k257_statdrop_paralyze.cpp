 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 357;
constexpr int kParalysis = static_cast<int>(AbnormalStatusId::Paralysis);   
constexpr int kChanceAuditBase = 991457000;    

 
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

 
int flow_mover(BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    if (ctx->currentState == State::BATTLE_FIRST_BEFORE_SKILL_HIT) {
        return ctx->is_second_mover(0) ? 1 : 0;
    }
    if (ctx->currentState == State::BATTLE_SECOND_BEFORE_SKILL_HIT) {
        if (ctx->is_second_mover(0) == ctx->is_second_mover(1)) {
            return -1;
        }
        return ctx->is_second_mover(0) ? 0 : 1;
    }
    return -1;
}

 
bool opp_has_stat_drop(BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return true;
        }
    }
    return false;
}

 
EffectResult k257_357_before_skill_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int mover = flow_mover(ctx);
    if (mover < 0 || mover != owner) {
        return EffectResult::kOk;    
    }
     
    const int idx = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (idx < 0 || idx >= static_cast<int>(skills.size())
        || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
        return EffectResult::kOk;
    }
     
    const int opp = ctx->opponent(owner);
    if (!opp_has_stat_drop(ctx, opp)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int chance = db_at(row, 3, 30);    
    if (chance <= 0) {
        return EffectResult::kOk;
    }
     
    ctx->plugin_storage[kChanceAuditBase + owner] = chance;
    (void)g_core->apply_anomaly_checked(ctx, opp, kParalysis,
                                         random_anomaly_duration(), owner,
                                         chance, ChanceSource::SoulMark);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT,
                        &k257_357_before_skill_hit,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_BEFORE_SKILL_HIT,
                        &k257_357_before_skill_hit,
                         false,  false, SoulScope::STAGE,
                         true)});
