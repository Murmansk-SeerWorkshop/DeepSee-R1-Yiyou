 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../oracle_runtime.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

namespace {

 
 
 
constexpr int kOracleMarkId = 2470;
constexpr int kWeaken = static_cast<int>(AbnormalStatusId::Weakness);   
constexpr int kShieldSource = 41250;                                    
constexpr int kLockSource = 41251;                                      

OracleRuntime& oracle_rt(BattleContext* ctx, int side) {
    const int key = kOracleMarkId * 100 + side;
    auto& storage = ctx->plugin_storage;
    auto it = storage.find(key);
    if (it == storage.end()) {
        it = storage.emplace(key, OracleRuntime{}).first;
    }
    return std::any_cast<OracleRuntime&>(it->second);
}

int sundial_layers(BattleContext* ctx, int side) {
    return oracle_pub_get(ctx->plugin_storage, kOraclePubSundial + side);
}

int zhie_layers(BattleContext* ctx, int holder_side) {
    return oracle_pub_get(ctx->plugin_storage, kOraclePubZhie + holder_side);
}

void zhie_set(BattleContext* ctx, int holder_side, int layers) {
    const int clamped = layers < 0 ? 0 : (layers > 5 ? 5 : layers);
    oracle_pub_set(ctx->plugin_storage, kOraclePubZhie + holder_side, clamped);
    oracle_sync_freeze(ctx, holder_side, clamped);
}

void zhie_add(BattleContext* ctx, int holder_side, int n) {
    zhie_set(ctx, holder_side, zhie_layers(ctx, holder_side) + n);
}

 
EffectResult track_holder(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) return EffectResult::kOk;
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) return EffectResult::kOk;
    auto& st = oracle_rt(ctx, side);
    if (st.tracking_holder) return EffectResult::kOk;
    st.tracking_holder = true;
    st.holder_enter_round = ctx->roundCount;
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, side, ctx->roundCount, 0, false,
        [side](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == 1 - side) {
                oracle_rt(c, side).holder_enter_round = c->roundCount;
            }
             
            if (ev.actor == 1 - side && zhie_layers(c, 1 - side) > 0) {
                zhie_set(c, 1 - side, 0);
            }
        }, WatcherScope::TEAM);
    return EffectResult::kOk;
}

bool zhie_halves_now(BattleContext* ctx, int holder_side) {
    const int layers = zhie_layers(ctx, holder_side);
    return layers > 0 && ctx->roundCount - oracle_rt(ctx, 1 - holder_side).holder_enter_round < layers;
}

std::vector<int> non_restriction_pool() {
    std::vector<int> pool = anomaly_pool_all();
    pool.erase(std::remove_if(pool.begin(), pool.end(),
                              [](int id) {
                                  return is_restriction_abnormal_status(
                                      static_cast<AbnormalStatusId>(id));
                              }),
               pool.end());
    return pool;
}

bool selected_skill_type(BattleContext* ctx, int side, int* type_out) {
    if (!ctx || side < 0 || side > 1 || ctx->roundChoice[side][0] != 1  ) {
        return false;
    }
    const int idx = ctx->roundChoice[side][1];
    ElfPet& pet = ctx->getPet(side);
    if (idx < 0 || idx >= static_cast<int>(pet.skills.size())) {
        return false;
    }
    if (type_out) {
        *type_out = static_cast<int>(pet.skills[static_cast<std::size_t>(idx)].type);
    }
    return true;
}

 
bool side_has_any_anomaly(BattleContext* ctx, int side) {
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

 
void grant_pp1_lock(BattleContext* ctx, int side) {
     
    const auto& record = oracle_rt(ctx, side);
    const int left = std::min(sundial_layers(ctx, side) + record.extra_lock_budget, 10)
        - record.lock_triggers_used;
    if (left <= 0) return;
    auto cond = [side](BattleContext* c, int user, int, bool) -> bool {
        if (!c || user != 1 - side) {
            return false;
        }
        OracleRuntime& st = oracle_rt(c, side);
        const int budget = std::min(sundial_layers(c, side) + st.extra_lock_budget, 10);
        if (st.lock_triggers_used >= budget) {
            return false;
        }
        if (c->roundChoice[user][0] != 1  ) {
            return false;
        }
        const int idx = c->roundChoice[user][1];
        ElfPet& offender = c->seerRobot[user].elfPets[c->on_stage[user]];
        if (idx < 0 || idx >= static_cast<int>(offender.skills.size())) {
            return false;
        }
        const Skills& chosen = offender.skills[static_cast<std::size_t>(idx)];
        const bool pp1 = (chosen.pp == 1);
        bool same_type = false;
        if (!pp1) {
             
            for (const Skills& sk : offender.skills) {
                if (sk.pp == 1 && sk.type == chosen.type) {
                    same_type = true;
                    break;
                }
            }
        }
        if (!pp1 && !same_type) {
            return false;
        }
        ++st.lock_triggers_used;
        return true;
    };
     
     
    ctx->rule_center_.grant_seal(
         side,  -1,  kLockSource,
         1 - side, SealKind::SEAL_ALL,  left,  0,
         false, EffectScope::ON_STAGE, std::move(cond),
         0,  false);
}

 
EffectResult oracle_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    OracleRuntime& st = oracle_rt(ctx, side);
     
    st.gained_this_presence = false;
    st.pp_restore_budget = sundial_layers(ctx, side);
    st.pp_restored_this_round = false;
    st.lock_triggers_used = 0;
    st.extra_lock_budget = 0;
    st.arm_heal_phase_end = false;
    st.arm_weaken_phase_end = false;
    st.last_skill_type = -1;
    grant_pp1_lock(ctx, side);

    if (!st.watchers_registered) {
        st.watchers_registered = true;
         
        const int holder = 1 - side;
        ctx->register_pink_damage_effect(
            PinkDamagePhase::AMP, holder,
            [holder](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != holder || c->resolvedPink.actor != holder
                    || c->resolvedPink.final <= 0) {
                    return;
                }
                if (!zhie_halves_now(c, holder)) {
                    return;
                }
                c->resolvedPink.final = c->resolvedPink.final * 50 / 100;
            },
            EffectScope::TEAM);
        ctx->register_damage_effect(
            DamagePhase::REDUCE_PCT, holder, DamageEffectCategory::MITIGATE,
            [holder](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != holder) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != holder || !d.isRed || d.isTrueDamage || d.final <= 0) {
                    return;
                }
                if (!zhie_halves_now(c, holder)) {
                    return;
                }
                d.reduce_extra(50);
            },
            EffectScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH, side, ctx->roundCount, 0, false,
            [side](BattleContext* c, const BattleEvent& e) {
                if (e.actor != side || e.target != 1-side || e.slot != c->on_stage[1-side] ||
                    c->getPet(side).soulMark.id != kOracleMarkId) return;
                c->getPet(side).on_stage_storage[2397] = zhie_layers(c, 1-side);
            }, WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
EffectResult oracle_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    OracleRuntime& st = oracle_rt(ctx, side);
    ElfPet& host = ctx->seerRobot[side].elfPets[ctx->on_stage[side]];
    if (host.soulMark.id != kOracleMarkId) {
        return EffectResult::kOk;
    }
    host.on_stage_storage.erase(2397);
    st.pp_restored_this_round = false;
    st.arm_heal_phase_end = false;
    st.arm_weaken_phase_end = false;

     
    int pp_loss = 0;
    for (const Skills& sk : host.skills) {
        if (sk.pp >= 0 && sk.maxPP > 0) {
            pp_loss += std::max(0, sk.maxPP - sk.pp);
        }
    }
     
    int deaths = 0;
    for (const auto& team : ctx->seerRobot)
        for (const auto& p : team.elfPets)
            if (p.id > 0 && p.hp <= 0) ++deaths;
    oracle_pub_set(ctx->plugin_storage, kOraclePubVanish + side, deaths);
    const int threshold = std::max(1, 12 - deaths);
    if (pp_loss >= threshold && st.pp_restore_budget > 0 && !st.pp_restored_this_round) {
        --st.pp_restore_budget;
        st.pp_restored_this_round = true;
        host.hp = resolve_pet_max_hp(host);
        for (Skills& sk : host.skills) {
            if (sk.pp >= 0 && sk.maxPP > 0) {
                sk.pp = sk.maxPP;
            }
        }
        ++st.extra_lock_budget;    
    }

     
    const bool field_anomaly =
        side_has_any_anomaly(ctx, 0) || side_has_any_anomaly(ctx, 1);
    if (field_anomaly) {
        const int shield = std::max(1, resolve_pet_max_hp(host) / 3);
        host.shield_bank_.add(ShieldBank::kSoulShieldPriority, shield, kShieldSource,  1);
        zhie_add(ctx, 1 - side, 1);
    } else {
        st.arm_heal_phase_end = true;
    }

     
    st.arm_weaken_phase_end = !st.gained_this_presence;

    grant_pp1_lock(ctx, side);    
    return EffectResult::kOk;
}

 
EffectResult oracle_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    OracleRuntime& st = oracle_rt(ctx, side);
    if (st.arm_heal_phase_end) {
        st.arm_heal_phase_end = false;
        for (int s = 0; s < 2; ++s) {
            ElfPet& pet = ctx->seerRobot[s].elfPets[ctx->on_stage[s]];
            const int shield = pet.shield_bank_.total();
            if (shield > 0 && g_core && g_core->heal_amount) {
                g_core->heal_amount(ctx, s, shield);
            }
        }
    }
     
    if (st.arm_weaken_phase_end && !st.gained_this_presence && ctx->getPet(1 - side).hp > 0) {
        st.arm_weaken_phase_end = false;
        if (g_core && g_core->apply_anomaly) {
             
             
            auto result = g_core->apply_anomaly(ctx, 1 - side, kWeaken,  1 + 1,  side);
            if (!anomaly_triggered(result)) zhie_add(ctx, 1 - side, 3);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult oracle_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    OracleRuntime& st = oracle_rt(ctx, side);
    int cur_type = -1;
    if (!selected_skill_type(ctx, side, &cur_type)) {
        return EffectResult::kOk;
    }
     
    const bool clear = oracle_pub_get(ctx->plugin_storage, kOraclePubClearFirstUse + side) != 0;
    oracle_pub_set(ctx->plugin_storage, kOraclePubClearFirstUse + side, 0);
    const int last_type = st.last_skill_type;
    const int opp = 1 - side;
    ElfPet& me = ctx->getPet(side);
    if (last_type < 0) {
         
        const int layers = sundial_layers(ctx, side);
        if (layers < 5) {
            oracle_pub_set(ctx->plugin_storage, kOraclePubSundial + side, layers + 1);
            st.gained_this_presence = true;
            grant_pp1_lock(ctx, side);
            ++st.pp_restore_budget;  
        }
    } else {
         
        if (cur_type != last_type) {
            const int max_hp = resolve_pet_max_hp(me);
            if (max_hp > 0 && g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(ctx, side, std::max(1, max_hp / 3));
                const int healed = ctx->ws.last_heal_amount[side];
                if (healed > 0 && g_core->deal_pink_damage) {
                    (void)g_core->deal_pink_damage(ctx, opp, healed,
                                                   DamageKind::PERCENT_VALUE, side);
                }
            }
        }
         
        int landed = 0;
        if (g_core && g_core->attach_random_anomalies) {
            const RandomAnomalyResult res = g_core->attach_random_anomalies(
                ctx, opp, non_restriction_pool(),  1,  100,
                side, ChanceSource::SoulMark);
            landed = res.landed;
        }
        if (landed == 0 && g_core && g_core->drain_hp) {
            (void)g_core->drain_hp(ctx, side, opp, 3);
        }
    }
    st.last_skill_type = clear && ctx->getPet(opp).hp > 0 ? -1 : cur_type;
    return EffectResult::kOk;
}

 
EffectResult oracle_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int side = resolve_owner_from_args(ctx, args);
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    int cur_type = -1;
    if (!selected_skill_type(ctx, side, &cur_type)) {
        return EffectResult::kOk;
    }
    const int last_type = oracle_rt(ctx, side).last_skill_type;
    if (last_type < 0 || cur_type != last_type) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[side] += 1;
    ctx->ws.damage_add_pct[side] += 50;
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kOracleMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &track_holder,
                               false,  true, SoulScope::ROSTER),
              SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &oracle_enter,
                               false,  true, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &oracle_round_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &oracle_round_end,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &oracle_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &oracle_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &oracle_move_right,
                               false,  false, SoulScope::STAGE)});
