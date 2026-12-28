// 官库 effect_icon 1838、1660、856、1864。只取铭心之誓伙伴版文森特。
#include "add06_helpers.h"
#include "pets_a_stage.h"
#include <effects/burn_perception.h>
#include "../moves_lib/add09_carrier.h"

namespace {
using Node = const SoulNodeArgs&;
using C = BattleContext;
constexpr auto ok = EffectResult::kOk;
constexpr int cleanses = 1840001; // 全场累计，换下不清
constexpr int priorityRound = 1840002;
constexpr int immuneRound = 1840003;

bool apply(C* c, int s, AbnormalStatusId status, int chance = 100,
           int duration = random_anomaly_duration()) {
    return anomaly_triggered(g_core->apply_anomaly_checked(
        c, 1-s, int(status), duration, s, chance, ChanceSource::SoulMark));
}

EffectResult crabStart(C* c, Node a) {
    auto& p = c->getPet(a.owner);
    const auto& row = p.soulMark.args.owned_int_args;
    auto& count = p.soulmark_storage[cleanses];
    if (any_int_or(count) >= row.at(2) || !c->has_any_active_abnormal_status(a.owner)) return ok;
    if (g_core->dispel_active_anomalies(c, a.owner) <= 0) return ok;
    count = any_int_or(count) + 1;
    g_core->raise_max_hp_pct(c, a.owner, a.host_slot, row.at(0));
    for (int i = 0; i < 6; ++i) g_core->stat_change(c, a.owner, i, row.at(1));
    return ok;
}

EffectResult crabAfter(C* c, Node a) {
    int s = a.owner, t = a.opp;
    if (c->is_boss_challenge || !add06::used(c,s) || c->getPet(t).hp <= 0) return ok;
    const int gap = c->getPet(s).hp - c->getPet(t).hp;
    if (gap > 0) {
        const int pct = c->getPet(s).soulMark.args.owned_int_args.at(3);
        g_core->deal_pink_damage(c,t,int(1LL*gap*pct/100),DamageKind::PERCENT_VALUE,s);
    } else if (gap < 0) {
        constexpr std::array choices{AbnormalStatusId::Burn, AbnormalStatusId::Frostbite,
                                     AbnormalStatusId::Poison};
        apply(c,s,choices[choose_soul_range(*c,2233,0,s,t,0,2)]);
    }
    return ok;
}

EffectResult forestStart(C* c, Node a) {
    if (c->is_boss_challenge) return ok;
    const auto& row = c->getPet(a.owner).soulMark.args.owned_int_args;
    if (!apply(c,a.owner,AbnormalStatusId::Poison,row.at(0))) {
        g_core->dispel_active_anomalies(c,a.owner);
        g_core->heal_amount(c,a.owner,row.at(1));
    }
    return ok;
}

EffectResult forestEnd(C* c, Node a) {
    if (c->is_boss_challenge || c->getPet(a.opp).hp <= 0) return ok;
    if (g_core->has_active_anomaly(c,a.opp,int(AbnormalStatusId::Poison))) {
        apply(c,a.owner,AbnormalStatusId::Parasite,c->getPet(a.owner).soulMark.args.owned_int_args.at(2));
    } else {
        g_core->break_round_effects(c,a.opp);
    }
    return ok;
}

EffectResult wingStart(C* c, Node a) {
    if (c->is_boss_challenge) return ok;
    auto& p = c->getPet(a.owner);
    const auto& row = p.soulMark.args.owned_int_args;
    g_core->stat_drop(c,a.opp,4,row.at(0),a.owner);
    g_core->stat_drop(c,a.opp,5,row.at(1),a.owner);
    // 走攻击伤害免疫通道，使携带效果 2190[10] 收到实际挡下的数值。
    if (any_int_or(p.on_stage_storage[immuneRound],-1) == c->roundCount) {
        c->grant_immunity(a.owner,ImmunityType::DAMAGE,attack_damage_coverage(),0,
                          row.at(3),0,true,EffectScope::ON_STAGE,0,1145);
    }
    return ok;
}

EffectResult wingPriority(C* c, Node a) {
    auto& p = c->getPet(a.owner);
    if (any_int_or(p.on_stage_storage[priorityRound],-1) == c->roundCount)
        c->ws.preemptive_level[a.owner] += p.soulMark.args.owned_int_args.at(2);
    return ok;
}

EffectResult wingEnd(C* c, Node a) {
    if (c->is_boss_challenge) return ok;
    auto& mem = c->getPet(a.owner).on_stage_storage;
    mem[c->ws.round_taken_attack_damage[a.owner] > 0 ? immuneRound : priorityRound] = c->roundCount + 1;
    return ok;
}

EffectResult flameEnter(C* c, Node a) {
    if (c->is_boss_challenge) return ok;
    const int s = a.owner, t = a.opp;
    // 消强、吸强共享 STAT_CLEAR，实时检查对手而非登场时快照。
    c->grant_immunity(s,ImmunityType::STAT_CLEAR,coverage_all(),0,0,0,true,
                      EffectScope::ON_STAGE,0,2259,ImmunityTier::Modern,
                      [t](const C* b,int) {
                          return is_burn_effective(b,t);
                      });
    c->register_damage_effect(DamagePhase::BLOCK,s,DamageEffectCategory::BLOCK,
        [](C* b,int owner) {
            auto& d = b->resolvedDamage;
            if (d.attackerId != 1-owner || d.skip_routine_block ||
                b->ws.attack_credential[1-owner].ignore_attack_immunity ||
                !is_burn_effective(b,owner)) return;
            const int amount = d.final;
            if (try_block_current_red_damage(b,owner) && b->getPet(owner).hp < b->getPet(1-owner).hp)
                g_core->heal_amount(b,owner,amount);
        },EffectScope::ON_STAGE,BattleCallbackCopy::Audited);
    const auto& foe = c->getPet(t);
    if (foe.hp == resolve_pet_max_hp(foe)) {
        const auto& row = c->getPet(s).soulMark.args.owned_int_args;
        int rounds = row.at(0);
        for (const auto& sk : foe.skills)
            if (sk.id > 0 && sk.maxPP > 0 && sk.pp == sk.maxPP) rounds += row.at(1);
        apply(c,s,AbnormalStatusId::Burn,100,rounds);
    }
    return ok;
}

EffectResult flameAfter(C* c, Node a) {
    const int s = a.owner, t = a.opp;
    if (c->is_boss_challenge || !add06::attack(c,s) || c->getPet(t).hp <= 0) return ok;
    const bool burning = is_burn_effective(c,t);
    apply(c,s,burning ? AbnormalStatusId::Blind : AbnormalStatusId::Burn);
    if (!c->ws.round_taken_attack_damage[t] || is_burn_effective(c,s))
        apply(c,s,AbnormalStatusId::Incinerate);
    int types = 0;
    for (int i=0; i<kOfficialAbnormalStatusSlotCount; ++i)
        if (g_core->has_active_anomaly(c,t,i)) ++types;
    if (types) g_core->drain_hp_amount(c,s,t,types*c->getPet(s).soulMark.args.owned_int_args.at(2));
    return ok;
}
}

#define STAGE184(time,fn) SOUL_NODE(State::time,&pets_a::on_stage<fn>,false,false,SoulScope::STAGE,true)
SOUL_PROGRAM(2233,{
    STAGE184(BATTLE_ROUND_START,crabStart),
    STAGE184(BATTLE_FIRST_AFTER_ACTION,crabAfter),
    STAGE184(BATTLE_SECOND_AFTER_ACTION,crabAfter)
});
SOUL_PROGRAM(2045,{
    STAGE184(BATTLE_ROUND_START,forestStart),
    STAGE184(BATTLE_ROUND_END,forestEnd)
});
SOUL_PROGRAM(1145,{
    STAGE184(BATTLE_ROUND_START,wingStart),
    STAGE184(BATTLE_FIRST_MOVE_RIGHT,wingPriority),
    STAGE184(BATTLE_ROUND_REDUCTION_NEW_ROUND_END,wingEnd)
});
SOUL_PROGRAM(2259,{
    STAGE184(OPERATION_ENTER_EXIT_STAGE,flameEnter),
    STAGE184(BATTLE_FIRST_AFTER_ACTION,flameAfter),
    STAGE184(BATTLE_SECOND_AFTER_ACTION,flameAfter)
});
#undef STAGE184
