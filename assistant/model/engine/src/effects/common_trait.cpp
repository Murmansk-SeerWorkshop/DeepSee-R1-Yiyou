#include <effects/hardness_bypass.h>
#include <effects/common_trait_effects.h>

#include <numerical-calculation/calculation.h>    

#include <limits>
#include <stdexcept>

#include <effects/trait_state.h>
#include <entities/skills.h>
#include <fsm/battleContext.h>
#include <primitives/battle_primitives.h>

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

namespace {

 
enum class TraitChanceSubsite {
    Proc = 1,
    PoisonDuration = 2,
    CopiedPoisonProc = 3,
    CopiedPoisonDuration = 4,
};

ChancePoint trait_chance(TraitKind kind, TraitChanceSubsite subsite, int actor, int target) {
    return chance_site(ChanceSiteKind::Trait, static_cast<int>(kind),
                       static_cast<int>(subsite), actor, target);
}

 
 
bool instant_kill_gate(const BattleContext* ctx, int attacker_id) {
    if (ctx->ws.skill_exec_result[attacker_id] != SkillExecResult::HIT) {
        return false;    
    }
    if (ctx->ws.skill_type_view[attacker_id] == static_cast<int>(SkillType::Attribute)) {
        return false;    
    }
    return true;
}

 
 
 

 
void install_hardness(BattleContext* ctx, int owner) {
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_TRAIT,
        owner,
        DamageEffectCategory::MITIGATE,    
        [](BattleContext* c, int bucket_owner) {
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.defenderId != bucket_owner) {
                return;    
            }
            if (!damage.isRed || damage.final <= 0) {
                return;    
            }
            const std::optional<EffectiveTrait> trait =
                c->effective_common_trait(bucket_owner, TraitKind::Hardness);
            if (!trait || hardness_bypass::active(c, damage.attackerId)) {
                return;
            }
            const int pct = trait_hardness_pct(trait->star_level);
            if (pct <= 0) {
                return;
            }
            damage.final = checked_pct_mul(damage.final, -pct, "common_trait 坚硬");    
        }, BattleCallbackCopy::Audited);
}

 
void install_spirit(BattleContext* ctx, int owner) {
    ctx->register_default_damage_effect(
        DamagePhase::AMP_TRAIT,
        owner,
        DamageEffectCategory::AMP,
        [](BattleContext* c, int bucket_owner) {
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.attackerId != bucket_owner) {
                return;    
            }
            if (damage.final <= 0) {
                return;
            }
            const std::optional<EffectiveTrait> trait =
                c->effective_common_trait(bucket_owner, TraitKind::Spirit);
            if (!trait) {
                return;    
            }
             
             
             
            const int view_type = c->ws.skill_type_view[bucket_owner];
            if (trait->any_attack_type) {
                 
                if (view_type == static_cast<int>(SkillType::Attribute)) {
                    return;
                }
            } else if (view_type != trait_skill_type_from_official_code(trait->args[0])) {
                return;    
            }
            if (trait->args[1] == 0) {
                return;
            }
            damage.final = checked_pct_mul(damage.final, trait->args[1], "common_trait 精神/强袭");
        }, BattleCallbackCopy::Audited);
}

 
 
void install_single_element_amp(BattleContext* ctx, int owner) {
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_TRAIT,
        owner,
        DamageEffectCategory::AMP,
        [](BattleContext* c, int bucket_owner) {
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.attackerId != bucket_owner) {
                return;    
            }
            const auto& ws = c->ws;
            if (ws.skill_power_view[bucket_owner].rewritten || ws.combo_view[bucket_owner].rewritten
                || ws.combo_view[bucket_owner].value > 1) return;
            if (damage.final <= 0) {
                return;
            }
            const std::optional<EffectiveTrait> trait =
                c->effective_common_trait(bucket_owner, TraitKind::SingleElementAmp);
            if (!trait || trait->args[1] <= 0) {
                return;    
            }
             
            if (c->ws.skill_element_view[bucket_owner][0] != trait->args[0]) {
                return;
            }
            if (c->ws.skill_element_view[bucket_owner][1] != 0) {
                return;    
            }
            damage.final = checked_pct_mul(damage.final, trait->args[1], "common_trait 单属性增伤");    
        }, BattleCallbackCopy::Audited);
}

 
 
 
 
void install_crit_immunity(BattleContext* ctx, int owner) {
    ctx->register_default_damage_effect(
        DamagePhase::BLOCK,
        owner,
        DamageEffectCategory::MITIGATE,
        [](BattleContext* c, int bucket_owner) {
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.defenderId != bucket_owner) {
                return;    
            }
            if (!damage.isCrit || damage.final <= 0) {
                return;    
            }
            const std::optional<EffectiveTrait> trait =
                c->effective_common_trait(bucket_owner, TraitKind::CritImmunity);
            if (!trait) {
                return;    
            }
            if (!trait_proc_roll(*trait, *c, bucket_owner, bucket_owner)) {
                return;
            }
            damage.final = 0;    
        }, BattleCallbackCopy::Audited);
}

 
 
 
void install_absorb(BattleContext* ctx, int owner) {
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_FLAT,
        owner,
        DamageEffectCategory::MITIGATE,
        [](BattleContext* c, int bucket_owner) {
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.defenderId != bucket_owner) {
                return;    
            }
            if (!damage.isRed || damage.final <= 0) {
                return;    
            }
            const std::optional<EffectiveTrait> trait =
                c->effective_common_trait(bucket_owner, TraitKind::Absorb);
            if (!trait || trait->args[1] <= 0) {
                return;    
            }
            if (!trait_proc_roll(*trait, *c, bucket_owner, bucket_owner)) {
                return;
            }
            damage.final = std::max(0, damage.final - trait->args[1]);
        }, BattleCallbackCopy::Audited);
}

}   

static void trait_attempt(BattleContext& ctx,int actor,int rate) {
    if (rate>0 && ctx.event_center_.has_watchers(EventType::EVENT_TRAIT_ATTEMPT))
        ctx.event_center_.emit({EventType::EVENT_TRAIT_ATTEMPT,actor,1-actor,rate});
}

bool trait_proc_roll(const EffectiveTrait& t, BattleContext& ctx, int actor, int target) {
     
    if (t.proc_forced && t.kind != TraitKind::VoidDodge) {
        return true;
    }
    const int permille = trait_proc_permille(t);
    if (t.proc_zeroed_le50 && permille > 0 && permille <= 500) {
        return false;
    }
    if (permille <= 0 || permille >= 1000) {
        return permille >= 1000;    
    }
    trait_attempt(ctx,actor,permille);
    return ctx.roll_legacy_gate(permille, 1000,
                                trait_chance(t.kind, TraitChanceSubsite::Proc, actor, target),
                                ChanceSingleton::SkipDraw);
}

 
 
 
 
 
 
void trait_passive_stat_drop_hook(BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1) {
        return;
    }
    if (ctx->ws.skill_exec_result[attacker_id] != SkillExecResult::HIT) {
        return;    
    }
    if (ctx->ws.skill_type_view[attacker_id] != static_cast<int>(SkillType::Special)) {
        return;    
    }
    const int defender_id = 1 - attacker_id;
    const EffectiveTrait& def_own = ctx->trait_state_[defender_id].own;
    if (def_own.kind != TraitKind::PassiveStatDrop
        || ctx->is_trait_suppressed(defender_id, def_own.kind)) {
        return;
    }
    const int stat = trait_stat_index_from_code(def_own.args[0]);
    if (stat < 0 || !trait_proc_roll(def_own, *ctx, defender_id, attacker_id)) {
        return;    
    }
    (void)stat_drop(ctx, attacker_id, stat, 1, defender_id);    
}

 
 
 
 
 
 
void trait_pre_hit_stat_boost_hook(BattleContext* ctx, int actor_id) {
    if (!ctx || actor_id < 0 || actor_id > 1) {
        return;
    }
     
    const int defender_id = 1 - actor_id;
    const EffectiveTrait& def_own = ctx->trait_state_[defender_id].own;
    if (def_own.kind != TraitKind::PassiveStatBoost
        || ctx->is_trait_suppressed(defender_id, def_own.kind)) {
        return;
    }
    const int stat = trait_stat_index_from_code(def_own.args[0]);
    if (stat < 0 || !trait_proc_roll(def_own, *ctx, defender_id, defender_id)) {
        return;    
    }
    (void)stat_change(ctx, defender_id, stat, 1);    
}


 
 
 
 
 
 
void trait_survive_lethal_hook(BattleContext* ctx, int defender_id) {
    if (!ctx || defender_id < 0 || defender_id > 1) {
        return;
    }
     
    if (ctx->resolvedDamage.defenderId != defender_id || ctx->resolvedDamage.final <= 0) {
        return;
    }
    ElfPet& defender = ctx->seerRobot[defender_id].elfPets[ctx->on_stage[defender_id]];
    const EffectiveTrait& own = ctx->trait_state_[defender_id].own;
    if (own.kind != TraitKind::Tenacious && own.kind != TraitKind::Revival) {
        return;
    }
    if (ctx->is_trait_suppressed(defender_id, own.kind)) {
        return;
    }
    if (own.kind == TraitKind::Tenacious) {
         
        if (defender.hp > 0 || !trait_proc_roll(own, *ctx, defender_id, defender_id)) {
            return;    
        }
        defender.hp = own.args[1] > 0 ? own.args[1] : 1;    
        return;
    }
     
    const int denom = own.args[0] > 0 ? own.args[0] : 8;
    const int max_hp = defender.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0 || defender.hp > max_hp / denom) {
        return;
    }
    if (!trait_proc_roll(own, *ctx, defender_id, defender_id)) {
        return;
    }
    defender.hp = max_hp;
}

void install_common_trait_effects(BattleContext* ctx) {
    if (!ctx) {
        return;
    }
    for (int owner = 0; owner < 2; ++owner) {
        install_hardness(ctx, owner);
        install_spirit(ctx, owner);
        install_single_element_amp(ctx, owner);
        install_absorb(ctx, owner);
        install_crit_immunity(ctx, owner);
    }
}

void trait_instant_kill_zero_hook(BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1) {
        return;
    }
    if (!instant_kill_gate(ctx, attacker_id)) {
        return;
    }
     
     
    const int defender_id = 1 - attacker_id;
    const auto try_force_zero = [&]() {
        ElfPet& defender = ctx->seerRobot[defender_id].elfPets[ctx->on_stage[defender_id]];
        if (defender.hp <= 0) {
            return;
        }
         
        (void)force_hp_to_zero(ctx, defender_id, attacker_id);
    };
     
     
     
     
     
     
     
     
     
     
     
     
     
    int permille = ctx->ws.instant_kill_permille_bonus[attacker_id];
    bool forced = false;
    const std::optional<EffectiveTrait> trait =
        ctx->effective_common_trait(attacker_id, TraitKind::InstantKill,
                                     true);
    if (trait) {
        const int base = trait_proc_permille(*trait);
        const bool zeroed =
            trait->proc_zeroed_le50 && base > 0 && base <= 500;
        if (!zeroed && !trait->proc_forced) trait_attempt(*ctx,attacker_id,base);
        permille += zeroed ? 0 : base;
        forced = trait->proc_forced;    
    }
     
     
    if (!forced) {
        if (permille <= 0) {
            return;
        }
        if (permille < 1000 && !ctx->roll_legacy_gate(
                permille, 1000,
                trait_chance(TraitKind::InstantKill, TraitChanceSubsite::Proc, attacker_id, defender_id),
                ChanceSingleton::SkipDraw)) {
            return;
        }
    }
    try_force_zero();
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
void trait_extra_damage_hook(BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1) {
        return;
    }
    TraitKind want = TraitKind::None;
    const int skill_type = ctx->ws.skill_type_view[attacker_id];
    if (skill_type == static_cast<int>(SkillType::Physical)) {
        want = TraitKind::ExtraDamagePhysical;    
    } else if (skill_type == static_cast<int>(SkillType::Special)) {
        want = TraitKind::ExtraDamageSpecial;     
    } else {
        return;    
    }
    const std::optional<EffectiveTrait> trait = ctx->effective_common_trait(attacker_id, want);
    if (!trait || trait->args[1] <= 0) {
        return;    
    }
    const int defender_id = 1 - attacker_id;
    if (!trait_proc_roll(*trait, *ctx, attacker_id, defender_id)) {
        return;
    }
    if (ctx->getPet(defender_id).hp <= 0) {
        return;
    }
    (void)deal_damage(ctx, defender_id, trait->args[1], DamageKind::NORMAL, attacker_id);
}

void trait_contact_poison_hook(BattleContext* ctx, int attacker_id) {
    if (!ctx || attacker_id < 0 || attacker_id > 1) {
        return;
    }
    if (ctx->ws.skill_exec_result[attacker_id] != SkillExecResult::HIT) {
        return;    
    }
    const int skill_type = ctx->ws.skill_type_view[attacker_id];
    if (skill_type != static_cast<int>(SkillType::Physical)
        && skill_type != static_cast<int>(SkillType::Special)) {
        return;    
    }
    const bool is_physical = (skill_type == static_cast<int>(SkillType::Physical));
    const int defender_id = 1 - attacker_id;

     
     
     
    for (const TraitOverlay& overlay : ctx->trait_state_[attacker_id].copies) {
        const EffectiveTrait& t = overlay.trait;
        if (!t.modern_anomaly_channel) {
            continue;
        }
        const bool is_poison = (t.kind == TraitKind::ActivePoisonPhysical
                                || t.kind == TraitKind::ActivePoisonSpecial
                                || t.kind == TraitKind::PassivePoison);
        if (!is_poison) {
            continue;
        }
         
         
         
        if (overlay.source_valid_id != 0
            && overlay.source_valid_id != ctx->round_effect_valid_id[overlay.source_owner]) {
            continue;
        }
        if (overlay.source_slot >= 0 && overlay.source_owner >= 0
            && ctx->on_stage[overlay.source_owner] != overlay.source_slot) {
            continue;
        }
        if (t.kind != TraitKind::PassivePoison) {
             
            if (!t.any_attack_type
                && t.kind != (is_physical ? TraitKind::ActivePoisonPhysical
                                          : TraitKind::ActivePoisonSpecial)) {
                continue;
            }
        } else {
            continue;    
        }
        if (!is_valid_abnormal_status_id(t.args[1])) {
            continue;
        }
         
         
         
         
         
         
         
         
        const int declared_pct = t.proc_forced ? 100 : trait_proc_permille(t) / 10;
        const int gated_pct = ctx->rewrite_anomaly_chance(defender_id, attacker_id, declared_pct,
                                                          ChanceSource::Trait);
        trait_attempt(*ctx,attacker_id,gated_pct*10);
        if (!ctx->roll_legacy_gate(
                gated_pct, 100,
                trait_chance(t.kind, TraitChanceSubsite::CopiedPoisonProc, attacker_id, defender_id),
                ChanceSingleton::SkipDraw)) {
            continue;
        }
        if (ctx->getPet(defender_id).hp <= 0) {
            continue;
        }
        const int duration = ctx->choose_legacy_range(
            2, 3, trait_chance(t.kind, TraitChanceSubsite::CopiedPoisonDuration, attacker_id, defender_id),
            ChanceSingleton::ConsumeDraw);
        (void)apply_anomaly(ctx, defender_id, t.args[1], duration, attacker_id);    
    }

     
     
     
     
    const EffectiveTrait& atk_own = ctx->trait_state_[attacker_id].own;
    const TraitKind active_want = is_physical ? TraitKind::ActivePoisonPhysical
                                              : TraitKind::ActivePoisonSpecial;
    if (atk_own.kind == active_want && !ctx->is_trait_suppressed(attacker_id, atk_own.kind)
        && is_valid_abnormal_status_id(atk_own.args[1])) {
         
        const int declared_pct = atk_own.proc_forced ? 100 : trait_proc_permille(atk_own) / 10;
        const int gated_pct = ctx->rewrite_anomaly_chance(defender_id, attacker_id, declared_pct,
                                                          ChanceSource::Trait);
        trait_attempt(*ctx,attacker_id,gated_pct*10);
        if (ctx->roll_legacy_gate(
                gated_pct, 100,
                trait_chance(atk_own.kind, TraitChanceSubsite::Proc, attacker_id, defender_id),
                ChanceSingleton::SkipDraw)) {
            const ElfPet& defender = ctx->seerRobot[defender_id].elfPets[ctx->on_stage[defender_id]];
            if (defender.hp > 0) {
                const int duration = ctx->choose_legacy_range(
                    2, 3, trait_chance(atk_own.kind, TraitChanceSubsite::PoisonDuration, attacker_id, defender_id),
                    ChanceSingleton::ConsumeDraw);
                (void)apply_anomaly_ancient(ctx, defender_id, atk_own.args[1], duration,
                                            attacker_id);
            }
        }
    }

     
     
    if (is_physical) {
        const EffectiveTrait& def_own = ctx->trait_state_[defender_id].own;
        if (def_own.kind == TraitKind::PassivePoison
            && !ctx->is_trait_suppressed(defender_id, def_own.kind)
            && is_valid_abnormal_status_id(def_own.args[1])) {
             
             
             
            const int declared_pct = def_own.proc_forced ? 100
                                                         : trait_proc_permille(def_own) / 10;
            const int gated_pct = ctx->rewrite_anomaly_chance(attacker_id, defender_id,
                                                              declared_pct, ChanceSource::Trait);
        trait_attempt(*ctx,defender_id,gated_pct*10);
            if (ctx->roll_legacy_gate(
                    gated_pct, 100,
                    trait_chance(def_own.kind, TraitChanceSubsite::Proc, defender_id, attacker_id),
                    ChanceSingleton::SkipDraw)) {
                const ElfPet& attacker = ctx->seerRobot[attacker_id].elfPets[ctx->on_stage[attacker_id]];
                if (attacker.hp > 0) {
                    const int duration = ctx->choose_legacy_range(
                        2, 3, trait_chance(def_own.kind, TraitChanceSubsite::PoisonDuration, defender_id, attacker_id),
                        ChanceSingleton::ConsumeDraw);
                    (void)apply_anomaly_raw(ctx, attacker_id, def_own.args[1], duration,
                                            defender_id);
                }
            }
        }
    }
}
