#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../oracle_runtime.h"
#include "../absorb.h"
#include "ade_fa7053b3_common.h"

namespace {

 
constexpr int kOracleMarkId = 2470;
constexpr int kWeaken = static_cast<int>(AbnormalStatusId::Weakness);   
constexpr int kStarBlessing = static_cast<int>(AbnormalStatusId::StarBlessing);   
constexpr int kStarWisdom = static_cast<int>(AbnormalStatusId::StarWisdom);       
constexpr int kStarRedemption = static_cast<int>(AbnormalStatusId::StarRedemption);   

 
int oracle_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

bool self_has_any_anomaly(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

 
EffectResult effect_2020_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args ? args.int_args[0] : -1;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (self_has_any_anomaly(ctx, owner)) {
        ctx->ws.preemptive_level[owner] += 3;
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1167_clear_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !g_core || !g_core->clear_stat_drops
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_drops(ctx, owner) <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    g_core->heal_amount(ctx, owner, std::max(1, oracle_max_hp(host)));
    return EffectResult::kOk;
}

 
 
EffectResult settle_1249(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];    
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const auto& hit = ctx->resolvedDamage;
    if (hit.attackerId != owner || hit.final <= 0) return EffectResult::kOk;
    auto& me = ctx->getPet(owner);
    const int before = me.hp;
    g_core->heal_amount(ctx, owner, hit.final * pct / 100);
     
    if (me.hp > before && ctx->getPet(1-owner).hp > 0 && self_has_any_anomaly(ctx, 1-owner))
        g_core->deal_pink_damage(ctx, 1-owner, me.hp-before, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

EffectResult effect_1249_lifesteal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count >= 3, 1249, args, "缺吸血百分数");
     
    const int owner = args.int_args[0];
    const auto at = ade_fa7053b3::after(ctx);
    Effect e(1249, 0, owner, 0, EffectArgs(std::vector<int>{owner, args.int_args[1], args.int_args[2]}),
             settle_1249);
    auto task = std::make_unique<ContinuousEffect>(e, at, owner, 1, ctx->roundCount);
    task->source_id_ = 1249;
    task->once_ = true;
    ctx->register_skill_effect(at, owner, std::move(task));
    return EffectResult::kOk;
}

 
EffectResult effect_2396_star_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args ? args.int_args[0] : -1;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    auto& count = ctx->getPet(owner).on_stage_storage[2396];
    const int uses = std::min(4, any_int_or(count) + 1);
    count = uses;
    Effect amp(2396, 0, owner, -1, EffectArgs(std::vector<int>{owner, 1-owner, 30 * uses}),
               &effect_set_damage_amp_extra);
    auto next = std::make_unique<ContinuousEffect>(amp, State::BATTLE_ROUND_START, owner,
                                                    -1, ctx->roundCount + 1);
    next->source_id_ = 2396;
    ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(next));
    return EffectResult::kOk;
}

 
EffectResult effect_2397_transfer(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args ? args.int_args[0] : -1;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    auto& marks = ctx->getPet(owner).on_stage_storage;
    const int layers = any_int_or(marks[2397]);
    marks.erase(2397);
    if (layers <= 0 || ctx->getPet(owner).hp <= 0) return EffectResult::kOk;
     
    std::vector<ChanceOption> pool{{kStarBlessing,1},{kStarWisdom,1},{kStarRedemption,1}};
    const auto all = pool;
    for (int i = 0; i < layers; ++i) {
        const int id = choose_skill_slot(*ctx, 2397, i, owner, owner, pool.empty() ? all : pool);
        if (!pool.empty()) std::erase_if(pool, [id](const auto& option){return option.id == id;});
        const int left = g_core->get_abnormal_status_end_round(ctx,owner,id) - ctx->roundCount;
        g_core->apply_anomaly_raw(ctx,owner,id,std::max(0,left)+3,owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2398_buff(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || args.int_args[3] <= 0) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    if (g_core->stat_change) {
        for (int slot = 0; slot < 6; ++slot) {
            g_core->stat_change(ctx, owner, slot, args.int_args[2]);
        }
    }
    if (self_has_any_anomaly(ctx, owner)) {
         
         
         
        const int prev = ctx->prev_on_stage_slot[owner];
        if (prev >= 0 && prev < 6) {
            ElfPet& ally = ctx->seerRobot[owner].elfPets[prev];
            if (ally.hp > 0) {
                const int max_hp = oracle_max_hp(ally);
                ally.hp = std::min(max_hp, ally.hp + std::max(1, max_hp / args.int_args[3]));
            }
        }
    } else {
        const int layers = oracle_pub_get(ctx->plugin_storage, kOraclePubZhie + (1 - owner));
        oracle_pub_set(ctx->plugin_storage, kOraclePubZhie + (1 - owner), std::min(5, layers + 1));
        oracle_sync_freeze(ctx, 1 - owner, std::min(5, layers + 1));
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2399_refresh_weaken(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
     
    const bool attr_sealed = ctx->rule_center_.has_seal_kind(0, SealKind::SEAL_ATTRIBUTE,
                                                             ctx->roundCount)
                          || ctx->rule_center_.has_seal_kind(1, SealKind::SEAL_ATTRIBUTE,
                                                             ctx->roundCount);
    if (!attr_sealed) {
        return EffectResult::kOk;
    }
     
    const int rounds = std::min(6, 1 + oracle_pub_get(ctx->plugin_storage,
                                                      kOraclePubSundial + owner));
    if (g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, opp, kWeaken) && g_core->set_anomaly_rounds) {
        g_core->set_anomaly_rounds(ctx, opp, kWeaken, rounds);
    }
     
    if (!self_has_any_anomaly(ctx, opp)) {
        const int layers = oracle_pub_get(ctx->plugin_storage, kOraclePubZhie + opp);
        oracle_pub_set(ctx->plugin_storage, kOraclePubZhie + opp, std::min(5, layers + 1));
        oracle_sync_freeze(ctx, opp, std::min(5, layers + 1));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2400_clear_record(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    ElfPet& opp = ctx->seerRobot[1 - owner].elfPets[ctx->on_stage[1 - owner]];
    if (opp.hp <= 0) {
        return EffectResult::kOk;
    }
    oracle_pub_set(ctx->plugin_storage, kOraclePubClearFirstUse + owner, 1);
    return EffectResult::kOk;
}

 
EffectResult effect_2401_vanish_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int vanishes = oracle_pub_get(ctx->plugin_storage, kOraclePubVanish + owner);
    if (vanishes <= 0) {
        return EffectResult::kOk;    
    }
    ctx->ws.damage_add_pct[owner] += 30 * vanishes;
     
    ade_fa7053b3::later(ctx,owner,2401,ade_fa7053b3::after(ctx),
        [](BattleContext* b, const EffectArgs& a) {
            const int s=a.int_args[0], t=1-s;
            if (b->getPet(t).hp > 0)
                absorb_hp::take(b,s,t,oracle_max_hp(b->getPet(t))*a.int_args[1]/100,DamageKind::PERCENT_VALUE);
            return EffectResult::kOk;
        }, {owner,std::min(100,10*vanishes)});
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2020, effect_2020_priority);
SKILL_EFFECT(1167, effect_1167_clear_heal);
SKILL_EFFECT(1249, effect_1249_lifesteal);
SKILL_EFFECT(2396, effect_2396_star_amp);
SKILL_EFFECT(2397, effect_2397_transfer);
SKILL_EFFECT(2398, effect_2398_buff);
SKILL_EFFECT(2399, effect_2399_refresh_weaken);
SKILL_EFFECT(2400, effect_2400_clear_record);
SKILL_EFFECT(2401, effect_2401_vanish_amp);
