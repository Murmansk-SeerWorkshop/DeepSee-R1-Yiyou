 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../monika_runtime.h"

namespace {

constexpr int kMark = 2492;

inline bool onstage_2492(BattleContext* ctx, int owner) {
    return ctx->on_stage[owner] >= 0 && ctx->on_stage[owner] < 6
        && ctx->getPet(owner).soulMark.id == kMark;
}

bool selected_skill_is_attack(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1 || ctx->roundChoice[side][0] != 1) {
        return false;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(side).skills.size())) {
        return false;
    }
    return ctx->getPet(side).skills[static_cast<std::size_t>(idx)].type
        != SkillType::Attribute;
}

 
bool pp_transfer_chain(BattleContext* ctx, int owner) {
    const int prev_slot = ctx->prev_on_stage_slot[owner];
    if (prev_slot < 0 || prev_slot > 5) {
        return false;    
    }
    ElfPet& ally = ctx->seerRobot[owner].elfPets[prev_slot];
    if (ally.hp <= 0) {
        return false;    
    }
    bool any_qualifying = false;
    for (int i = 0; i < 5; ++i) {
        const bool qualifying = ally.skills[i].id > 0 && ally.skills[i].pp == 0
            && (i == 4 || ally.skills[i].maxPP > 0);    
        if (!qualifying) {
            continue;
        }
        any_qualifying = true;
         
        ElfPet& me = ctx->getPet(owner);
        if (me.skills[i].pp > 0) {
            me.skills[i].pp = 0;
        }
        if (g_core && g_core->pp_restore_slot) {
            g_core->pp_restore_slot(ctx, owner, prev_slot, i);
        }
    }
    if (!any_qualifying) {
        return false;
    }
    moni_bi_add(ctx, owner, prev_slot, 1);
    return true;
}

 
 
 
EffectResult monika_team_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner) == 5) {
        ctx->ws.optimal_elem_rounds[owner] = 2;
    }
    const int until = moni_pub_get(ctx->plugin_storage, kMoniBiPrioUntilBase + opp);
    if (until > 0 && ctx->roundCount <= until) {
        ctx->ws.priority_nullified[opp] = true;
    }
    return EffectResult::kOk;
}

 
 
void arm_law_guard(BattleContext* ctx, int owner) {
    if (moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner) <= 0) return;
    ctx->rule_center_.grant_seal(
        owner, ctx->on_stage[owner], kMark, 1 - owner, SealKind::SEAL_ATTACK, 1, 0, true,
        EffectScope::ON_STAGE,
        [owner](BattleContext* c, int user, int, bool) {
            if (!c->ws.nonnative_immune_armed[owner]) return false;
            const int n = moni_pub_get(c->plugin_storage, kMoniPubLv + owner);
            return n > 0 && roll_soul_gate(*c, kMark, 1, owner, user, std::min(25 * n, 100),
                                           100, ChanceSingleton::SkipDraw);
        });
}

void install_monika_bindings(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    if (ctx->plugin_storage.count(kMoniInstallBase + owner)) {
        return;
    }
    ctx->plugin_storage[kMoniInstallBase + owner] = 1;
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount, 0, false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == 1 - owner && !ev.used_attribute && onstage_2492(c, owner))
                arm_law_guard(c, owner);
        }, WatcherScope::TEAM, 0, 0, BattleCallbackCopy::Audited);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_PP_REDUCED, owner, ctx->roundCount, 0,  false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !ev.blocked || ev.target != owner) {
                return;
            }
            if (ev.actor != 1 - owner) {
                return;
            }
            const int opp = 1 - owner;
            wctx->ws.priority_nullified[opp] = true;
            moni_pub_set(wctx->plugin_storage, kMoniBiPrioUntilBase + opp,
                         wctx->roundCount + 1);
        },
        WatcherScope::TEAM, ctx->watcher_valid_id[owner], 0, BattleCallbackCopy::Audited);
    for (EventType event : {EventType::EVENT_DEATH, EventType::EVENT_VANISH}) {
        ctx->event_center_.register_watcher(
            event, owner, ctx->roundCount, 0, false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (ev.target != owner || ev.slot < 0 || ev.slot >= 6) return;
                moni_bi_clear(c, owner, ev.slot);
                if (c->seerRobot[owner].elfPets[ev.slot].soulMark.id == kMark) {
                    moni_set_law(c, owner, 0);
                }
            }, WatcherScope::TEAM, ctx->watcher_valid_id[owner], 0, BattleCallbackCopy::Audited);
    }
     
    for (bool attack : {true, false}) {
        ctx->register_default_damage_effect(
            DamagePhase::AMP_EXTRA, owner,
            attack ? DamageEffectCategory::AMP : DamageEffectCategory::MITIGATE,
            [attack](BattleContext* c, int side) {
                auto& d = c->resolvedDamage;
                if (!d.isRed || d.final <= 0 || (attack ? d.attackerId : d.defenderId) != side
                    || !moni_bi_active_layers(c, side)) return;
                int empty = 0;
                for (const auto& skill : c->getPet(side).skills) empty += skill.id > 0 && skill.pp == 0;
                const int percent = 100 + (attack ? 8 : -4) * empty;
                d.final = static_cast<int>(static_cast<long long>(d.final) * percent / 100);
            }, BattleCallbackCopy::Audited);
    }
     
    Effect e(249206, 0, owner,  0,
             EffectArgs(std::vector<int>{owner}), &monika_team_round_start);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_START, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = kMark;
    ce->scope_ = EffectScope::TEAM;
    ctx->passive_effects.register_effect(State::BATTLE_ROUND_START, owner, std::move(ce),
                                         ctx->round_effect_valid_id[owner]);
}

void arm_law_immunity(BattleContext* ctx, int owner, int lv, ChanceSingleton draw) {
     
     
     
     
     
    if (lv > 0) {
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                             0,  0,  2492100,
                             false, EffectScope::ON_STAGE,
                             0,  2492, ImmunityTier::Modern,
                             nullptr, [owner, draw](BattleContext* c, int) {
                                const int n =
                                    moni_pub_get(c->plugin_storage, kMoniPubLv + owner);
                                return n > 0 && roll_soul_gate(*c, kMark, 0, owner, owner, 25 * n, 100, draw);
                            });
    }
}

 
 
void monika_on_enter(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
     
     
     
    if (!onstage_2492(ctx, owner)) {
        return;
    }
    install_monika_bindings(ctx, owner);
    auto& oss = ctx->getPet(owner).on_stage_storage;
    if (oss.count(kMark)) {
        return;
    }
    oss[kMark] = true;
     
    const int cur = moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner);
    moni_set_law(ctx, owner, std::max(cur, 4));
     
    arm_law_immunity(ctx, owner, moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner), ChanceSingleton::SkipDraw);
    pp_transfer_chain(ctx, owner);
    moni_bi_clear_dead(ctx, owner);
    moni_bi_sync_pub(ctx, owner);
}

EffectResult monika_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_2492(ctx, owner)) {
        return EffectResult::kOk;
    }
    const int lv = moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner);
     
    ctx->ignore_pp[owner] = lv > 0;
    arm_law_guard(ctx, owner);
    arm_law_immunity(ctx, owner, lv, ChanceSingleton::ConsumeDraw);
     
    if (const int until = moni_pub_get(ctx->plugin_storage, kMoniPubOptUntil + owner);
        until > 0 && ctx->roundCount <= until && ctx->ws.optimal_elem_rounds[owner] == 0) {
        ctx->ws.optimal_elem_rounds[owner] = 1;
    }
     
     
    if (lv > 0) {
        int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
        for (int i = 0; i < 4; ++i) {
            if (slots[i] == 0) {
                slots[i] = 8 * lv;
                break;
            }
        }
    }
    return EffectResult::kOk;
}

 
EffectResult monika_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_2492(ctx, owner)) {
        return EffectResult::kOk;
    }
    const int lv = moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner);
    if (lv > 0 && selected_skill_is_attack(ctx, owner)) {
        ctx->ws.preemptive_level[owner] += lv;
    }
    return EffectResult::kOk;
}

EffectResult monika_phase_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_2492(ctx, owner)) {
        return EffectResult::kOk;
    }
    const int lv = moni_pub_get(ctx->plugin_storage, kMoniPubLv + owner);
    if (lv <= 0) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const bool selected = ctx->roundChoice[opp][0] == 1  ;
    const int extra = (lv >= 5) ? 1 : 0;    
    if (!selected) {
         
        if (lv < 5) {
            moni_set_law(ctx, owner, lv - 1);
        }
        if (ctx->getPet(opp).hp > 0 && g_core && g_core->apply_anomaly) {
            const auto result = g_core->apply_anomaly(
                ctx, opp, static_cast<int>(AbnormalStatusId::Silence), 2 + extra, owner);
             
             
            if (result != ApplyAnomalyResult::SUCCESS &&
                result != ApplyAnomalyResult::REPLACED_EXISTING &&
                result != ApplyAnomalyResult::DURATION_EXTENDED &&
                result != ApplyAnomalyResult::CONVERTED) {
                moni_pub_set(ctx->plugin_storage, kMoniPubOptUntil + owner,
                             ctx->roundCount + 1 + extra);
            }
        }
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(2492, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &monika_round_start),
                    SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &monika_move_right),
                    SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &monika_phase_end)});
SOUL_MARK_HOOKS(2492, &monika_on_enter, nullptr);
