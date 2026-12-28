 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "foe_bound.h"
#include "common.h"
#include "../absorb.h"
#include "ade_d43d5761_carrier.h"
#include "ade_3d4684ff_shields.h"
#include "limited_skill.h"
#include "../nutao_runtime.h"

#include <any>

namespace {

 
int nutao_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
EffectResult effect_581_same_element(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& atk_pet = ctx->getPet(owner);
    ElfPet& def_pet = ctx->getPet(1 - owner);
     
    const int skill_elem = ctx->ws.skill_element_view[owner][0];
    const bool same = skill_elem == def_pet.elementalAttributes[0]
                   || skill_elem == def_pet.elementalAttributes[1];
    if (same && g_core && g_core->fixed_damage) {
        g_core->fixed_damage(ctx, target, amount);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_901_break_then(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const BreakResult br = g_core->break_round_effects(ctx, target);
    if (br != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
     
     
    static constexpr int kOfficialToEngine[6] = {0, 2, 1, 3, 4, 5};
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        if (delta == 0) {
            continue;
        }
        const int slot = kOfficialToEngine[i];
        if (delta > 0) {
            if (g_core->stat_change) {
                g_core->stat_change(ctx, owner, slot, delta);
            }
        } else if (g_core->stat_drop) {
            (void)g_core->stat_drop(ctx, owner, slot, -delta, owner);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1019_high_damage_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int rounds = args.int_args[3];
    if (ctx->resolvedDamage.attackerId != owner || ctx->resolvedDamage.final <= threshold) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->seal_skill) {
         
        foe_bound::in_rounds(ctx, owner, 1019, SealKind::SEAL_ATTRIBUTE, rounds, false);
    }
    return EffectResult::kOk;
}

 
EffectResult settle_1082_low_damage_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int pct = args.int_args[3];
    if (ctx->resolvedDamage.final >= threshold) {    
        return EffectResult::kOk;
    }
    if (g_core && g_core->deal_pink_damage) {
        const int max_hp = nutao_max_hp(ctx->getPet(owner));
        g_core->deal_pink_damage(ctx, target, max_hp * pct / 100, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1082_low_damage_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4)
        return EffectResult::kOk;
    const int side = args.int_args[0];
    const State st = ctx->is_second_mover(side) ? State::BATTLE_SECOND_AFTER_ACTION
                                                : State::BATTLE_FIRST_AFTER_ACTION;
    Effect e(1082, 0, side, -1, args, &settle_1082_low_damage_pink);
    auto ce = std::make_unique<ContinuousEffect>(e, st, side, 1, ctx->roundCount);
    ce->source_id_ = 1082;
    ctx->register_skill_effect(st, side, std::move(ce));
    return EffectResult::kOk;
}

 
EffectResult effect_1155_scaling_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base_pct = args.int_args[2];
    const int step = args.int_args[3];
    const int cap_pct = args.int_args[4];
    const int slot = ctx->executing_skill_slot(owner);
    if (slot < 0 || slot >= 5) return EffectResult::kOk;
    auto& store = ctx->getPet(owner).soulmark_storage;
    const int key = 1155000 + 2 * slot;
    const int seq = ctx->skill_use_seq[owner];
    const int uses = store.count(key+1) && any_int_or(store[key+1]) + 1 == seq
        ? any_int_or(store[key]) : 0;
    store[key+1] = seq;
    store[key] = uses + 1;
    int pct = base_pct + step * uses;    
    if (pct > cap_pct) {
        pct = cap_pct;
    }
    if (pct > 0 && g_core && g_core->deal_pink_damage) {
        const int max_hp = nutao_max_hp(ctx->getPet(owner));
        g_core->deal_pink_damage(ctx, target, max_hp * pct / 100, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1194_reverse_then_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (!g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, owner) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                         0, rounds,  0,  false,
                        EffectScope::ON_STAGE,  0,  1194);
    return EffectResult::kOk;
}

 
EffectResult effect_1232_reverse_mirror(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (!g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
     
    int drops[6] = {0, 0, 0, 0, 0, 0};
    int* levels = ctx->ability_levels[owner];
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount && i < 6; ++i) {
        if (levels[i] < 0) {
            drops[i] = -levels[i];
        }
    }
    if (g_core->stat_reversal(ctx, owner) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
    if (g_core->stat_drop) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount && i < 6; ++i) {
            if (drops[i] > 0) {
                g_core->stat_drop(ctx, target, i, drops[i], owner);
            }
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1326_buff_shield_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    int boost = delta;
    if (ctx->getPet(owner).shield_bank_.total() > 0) {
        boost *= 2;
    }
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    for (int stat = 0; stat < BattleContext::kAbilityLevelSlotCount; ++stat) {    
        g_core->stat_change(ctx, owner, stat, boost);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1399_break_or_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, target) != BreakResult::SUCCESS) return EffectResult::kOk;
    {
         
        const auto r = g_core->apply_anomaly_checked(ctx, target, args.int_args[2],
            random_anomaly_duration(), owner, 100, ChanceSource::Skill);
        if (anomaly_triggered(r)) return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  0,  0,
                         false, EffectScope::ON_STAGE,
                         args.int_args[3],  1399);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1751_shield_with_deathrattle(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int shield = args.int_args[2];
    const int dmg = args.int_args[3];
    const int chance = args.int_args[4];
    const int anomaly = args.int_args[5];
    if (shield <= 0) {
        return EffectResult::kOk;
    }
    const int source = 175100 + owner;
    ctx->getPet(owner).shield_bank_.add( 0, shield, source,  0);
    self_shield::expire_on_leave(ctx, owner, 1751, source);
    if (g_core) {
        limited_skill::watch(ctx, owner, 1751, EventType::EVENT_SHIELD_BROKEN,
            WatcherScope::ON_STAGE, 0,
            [owner, dmg, chance, anomaly, source](BattleContext* wctx, const BattleEvent& ev) {
                if (ev.target != owner) return false;
                if (!wctx) {
                    return false;
                }
                 
                if (wctx->getPet(owner).shield_bank_.quantity_of(source) > 0
                    && wctx->getPet(owner).shield_bank_.total() > 0) {
                    return false;    
                }
                if (!g_core || !g_core->fixed_damage) {
                    return false;
                }
                g_core->fixed_damage(wctx, 1 - owner, dmg);
                 
                if (is_valid_abnormal_status_id(anomaly) && g_core->apply_anomaly_checked) {
                    g_core->apply_anomaly_checked(wctx, 1 - owner, anomaly, random_anomaly_duration(),
                                                  owner, chance, ChanceSource::Skill);
                }
                return true;
            });
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2117_convert_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    const int from = args.int_args[2], to = args.int_args[3];
    if (!is_valid_abnormal_status_id(from) || !is_valid_abnormal_status_id(to) || from == to) {
        return EffectResult::kOk;
    }
    const int end = g_core->get_abnormal_status_end_round(ctx, target, from);
    if (end > ctx->roundCount) {
        const int prior = g_core->get_abnormal_status_end_round(ctx, target, to);
        g_core->set_abnormal_status_end_round(ctx, target, from, 0);
        g_core->set_abnormal_status_end_round(ctx, target, to, std::max(prior, end));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2262_sync_water(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int tears = nutao_tears(ctx, owner);
    const int water = nutao_pub_get(ctx->plugin_storage, kNutaoPubWater + owner);
    if (tears <= water) {
        return EffectResult::kOk;
    }
     
    const int total = std::min(8, water + tears);
    nutao_pub_set(ctx->plugin_storage, kNutaoPubWater + owner, total);
    if (total == 8) {
        nutao_pub_set(ctx->plugin_storage, kNutaoPubWaterLock + owner, total);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2263_consume_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per = args.int_count >= 3 && args.int_args[2] > 0 ? args.int_args[2] : 100;
    ElfPet& me = ctx->getPet(owner);
    const int total = me.shield_bank_.total();
    if (total <= 0) {
        return EffectResult::kOk;
    }
    int broken = 0;
    int consumed = 0;
    if (g_core->consume_shield) {
        consumed = g_core->consume_shield(ctx, owner, total, &broken);
    }
    if (consumed <= 0) {
        return EffectResult::kOk;
    }
    const int stacks = consumed / per;
    if (stacks <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->apply_anomaly) {
        for (int i = 0; i < stacks; ++i) {
            g_core->apply_anomaly(ctx, target,
                                  static_cast<int>(AbnormalStatusId::Frostbite), 2, owner);
        }
    }
    nutao_add_tears(ctx, owner, stacks);
    return EffectResult::kOk;
}

 
EffectResult effect_2264_haolou_qingtian(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_count >= 3 ? args.int_args[2] : 0;
    const int max_hp = nutao_max_hp(ctx->getPet(owner));
    const int base = max_hp * pct / 100;
    if (base <= 0) {
        return EffectResult::kOk;
    }
    const int water = nutao_effective_water(ctx->plugin_storage, owner);
    const int tears = nutao_tears(ctx, owner);

     
    const int true_part = base * water / 8;
    const int true_drain = true_part * tears / 4;
    const int pink_part = base - true_part;
    const int pink_drain = pink_part * tears / 4;
    if (pink_part > pink_drain && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, pink_part - pink_drain, DamageKind::PERCENT_VALUE, owner);
    }
    if (true_part > true_drain && g_core->deal_true_damage) {
        g_core->deal_true_damage(ctx, target, true_part - true_drain, owner);
    }
    (void)absorb_hp::take(ctx, owner, target, pink_drain, DamageKind::PERCENT_VALUE);
    (void)absorb_hp::take(ctx, owner, target, true_drain, DamageKind::TRUE_DMG);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(581, effect_581_same_element);
SKILL_EFFECT(901, effect_901_break_then);
SKILL_EFFECT(1019, effect_1019_high_damage_seal);
SKILL_EFFECT(1082, effect_1082_low_damage_pink);
SKILL_EFFECT(1155, effect_1155_scaling_pink);
SKILL_EFFECT(1194, effect_1194_reverse_then_immune);
SKILL_EFFECT(1232, effect_1232_reverse_mirror);
SKILL_EFFECT(1326, effect_1326_buff_shield_double);
SKILL_EFFECT(1399, effect_1399_break_or_immune);
SKILL_EFFECT(1751, effect_1751_shield_with_deathrattle);
SKILL_EFFECT(2117, effect_2117_convert_anomaly);
SKILL_EFFECT(2262, effect_2262_sync_water);
SKILL_EFFECT(2263, effect_2263_consume_shield);
SKILL_EFFECT(2264, effect_2264_haolou_qingtian);
