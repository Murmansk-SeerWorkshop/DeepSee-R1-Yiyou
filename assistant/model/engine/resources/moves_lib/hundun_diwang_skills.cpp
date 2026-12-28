#include "use_window.h"
#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "foe_bound.h"
#include "common.h"
#include "../absorb.h"
#include "official_levels.h"
#include "limited_skill.h"
#include "../diwang_runtime.h"

#include <any>

namespace {

 
int diwang_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
EffectResult effect_605_hp_compare_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int cmp = args.int_args[2];       
    const int base = args.int_args[3];      
    const int pct = args.int_args[4];
    ElfPet& me = ctx->getPet(owner);
    ElfPet& opp = ctx->getPet(1 - owner);
    const bool lower = me.hp < opp.hp;
    if ((cmp == 1 && !lower) || (cmp == 2 && lower)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->deal_pink_damage) {
        const int amount = diwang_max_hp(me) * pct / 100;
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    }
    (void)base;
    return EffectResult::kOk;
}

 
EffectResult effect_1052_clear_then_buff(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int delta = args.int_args[2];
    if (!g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
     
    const int cleared = g_core->clear_stat_boosts_as
                            ? g_core->clear_stat_boosts_as(ctx, target, owner)
                            : g_core->clear_stat_boosts(ctx, target);
    if (cleared > 0 && g_core->stat_change) {
        all_stats_up(ctx, owner, delta);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1087_reverse_then_invalid(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (!g_core->stat_reversal
        || g_core->stat_reversal(ctx, owner) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
     
    ctx->grant_skill_invalid(owner, target, ctx->on_stage[owner], 1087, SealKind::SEAL_ALL,
                             0, rounds, false, EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
    return EffectResult::kOk;
}

 
 
EffectResult defeat_seal_1128(BattleContext* ctx, const EffectArgs& args) {
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (ctx->getPet(target).hp > 0) {
        return EffectResult::kOk;    
    }
    g_core->seal_skill(ctx, owner, target,  1128,  false,
                        true, args.int_args[2],  0,
                        false,  ctx->on_stage[owner],
                       EffectScope::ON_STAGE,  true,  100,
                        false);
    return EffectResult::kOk;
}
EffectResult effect_1128_defeat_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_OPPONENT_DEFEAT_STATUS, args.int_args[0], 1128, 1,
                          std::vector<int>(args.int_args, args.int_args + 3), &defeat_seal_1128);
    return EffectResult::kOk;
}

 
EffectResult effect_1280_scaling_current_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base_pct = args.int_args[2];
    const int step = args.int_args[3];
    const int cap_pct = args.int_args[4];
    auto& store = ctx->getPet(owner).soulmark_storage;
    const int key = 1280000 + owner;
    const int uses = store.count(key) ? any_int_or(store[key]) : 0;
    store[key] = uses + 1;
    int pct = base_pct + step * uses;
    if (pct > cap_pct) {
        pct = cap_pct;
    }
    if (g_core && g_core->deal_pink_damage) {
        ElfPet& me = ctx->getPet(owner);
        g_core->deal_pink_damage(ctx, target, me.hp * pct / 100, DamageKind::PERCENT_VALUE,
                                 owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1281_explode_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    ElfPet& me = ctx->getPet(owner);
    const int total = me.shield_bank_.total();
    if (total <= 0 || !g_core->consume_shield) {
        return EffectResult::kOk;
    }
    int broken = 0;
    g_core->consume_shield(ctx, owner, total, &broken);    
    if (g_core->fixed_damage) {
        g_core->fixed_damage(ctx, target, total);
    }
    const int max_hp = diwang_max_hp(me);
    if (total > 300) {
        if (g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, target, max_hp / 3, DamageKind::PERCENT_VALUE, owner);
        }
    } else if (total > 0) {
        if (g_core->heal_amount) {
            g_core->heal_amount(ctx, owner, max_hp / 3);
        }
        if (g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, target, max_hp / 3, DamageKind::PERCENT_VALUE, owner);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1626_reflect_absorbed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (!ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
    const int absorbed = ctx->ws.shield_damage_absorbed[owner][ctx->on_stage[owner]];
    if (absorbed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, absorbed * pct / 100, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1752_shield_drain_deathrattle(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int shield = args.int_args[2];
    const int drain = args.int_args[3];
    const int slots = args.int_args[4];
    if (shield <= 0) {
        return EffectResult::kOk;
    }
    const int source = 1752000 + owner;
    auto& bank = ctx->getPet(owner).shield_bank_;
     
    if (ctx->getPet(owner).soulMark.id == 2411 && bank.quantity_of(source) > 0) {
        bank.refresh_source(source, shield);
        return EffectResult::kOk;
    }
    bank.add( 0, shield, source,  0);
    limited_skill::watch(ctx, owner, 1752, EventType::EVENT_SHIELD_BROKEN,
        WatcherScope::ON_STAGE, 0,
        [owner, drain, slots, source](BattleContext* wctx, const BattleEvent& ev) {
            if (ev.target != owner) return false;
            if (!wctx || !g_core || !g_core->fixed_damage || !g_core->pp_zero_slot) {
                return false;
            }
            ElfPet& me = wctx->getPet(owner);
            if (me.shield_bank_.quantity_of(source) > 0 && me.shield_bank_.total() > 0) {
                return false;    
            }
            (void)absorb_hp::take(wctx, owner, 1 - owner, drain, DamageKind::FIXED);
             
            int idx[5] = {0, 1, 2, 3, 4};
            for (int i = 4; i > 0; --i) {
                const int j = choose_skill_range(*wctx, 1752, 0, owner, 1 - owner, 0, i);
                const int t = idx[i];
                idx[i] = idx[j];
                idx[j] = t;
            }
            for (int i = 0; i < slots && i < 5; ++i) {
                g_core->pp_zero_slot(wctx, 1 - owner, idx[i],  owner);
            }
            return true;
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1803_on_invalid(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core ||
        !g_core->heal_amount) return EffectResult::kOk;
    const int owner = args.int_args[0];
    ElfPet& me = ctx->getPet(owner);
    const int max_hp = diwang_max_hp(me);
    int heal = max_hp / 3;
    int rounds = 2;
    if (2LL * me.hp < max_hp) {
        heal *= 2;           
    } else if (2LL * me.hp > max_hp) {
        rounds += 1;         
    }
    g_core->heal_amount(ctx, owner, heal);
    foe_bound::seal(ctx, owner, 1803, SealKind::SEAL_ATTRIBUTE_HIT, rounds,  false,
                    ctx->round_effect_start_round(owner, rounds));    
    return EffectResult::kOk;
}

 
EffectResult effect_2318_explode_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    ElfPet& me = ctx->getPet(owner);
    const int total = me.shield_bank_.total();
    if (total <= 0 || !g_core->consume_shield || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    int broken = 0;
    g_core->consume_shield(ctx, owner, total, &broken);
    const int bonus = total / 400 * 40;
    g_core->deal_pink_damage(ctx, target, total + bonus, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_2319_fifth(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int per_gu = args.int_args[3];
    ElfPet& me = ctx->getPet(owner);
    const int def_sum = me.numericalBase[NumericalPropertyIndex::DEFENSE]
                      + me.numericalBase[NumericalPropertyIndex::SPECIAL_DEFENSE];
    const int opp = 1 - owner;
    const int gu = diwang_gu_count(ctx, opp);
    const int amount = def_sum * (pct + gu * per_gu) / 100;
    if (g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    }
     
    if (ctx->resolvedPink.final <= 0) {
        diwang_add_zhang(ctx, owner);
        diwang_plant_gu(ctx, opp, diwang_pub_get(ctx->plugin_storage, kDiwangPubZhang + owner));
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_2320_after_action(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 11 || !g_core || !g_core->stat_drop
        || ctx->roundCount < args.int_args[10]) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (!used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    bool attempted = false;
    bool landed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int delta = args.int_args[3 + i];
        if (delta == 0) continue;
        const int stat = official_levels::slot[i];
        if (delta < 0) {
            const auto r = g_core->stat_drop(ctx, target, stat, -delta, owner);
            attempted |= r != StatDropResult::INVALID_PARAM;
            landed |= r == StatDropResult::SUCCESS;
        } else if (g_core->stat_change) {
            const auto r = g_core->stat_change(ctx, target, stat, delta);
            attempted |= r != StatChangeResult::INVALID_PARAM;
            landed |= r == StatChangeResult::SUCCESS;
        }
    }
     
    if (!attempted || landed) return EffectResult::kOk;
    const int invalid_rounds = args.int_args[9];
    foe_bound::seal(ctx, owner, 2320, SealKind::SEAL_ATTACK, invalid_rounds,  false,
                    ctx->roundCount + 1);    
    return EffectResult::kOk;
}

 
 
EffectResult effect_2320_pill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 10) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];           
    const int invalid_rounds = args.int_args[9];   
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || rounds <= 0 || invalid_rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    const int start = ctx->roundCount;
    std::vector<int> payload(args.int_args, args.int_args + 10);
    payload.push_back(start);
    register_window_from_now(ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 2320, rounds,
                          payload, &effect_2320_after_action);
    register_window_from_now(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 2320, rounds,
                          payload, &effect_2320_after_action);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(605, effect_605_hp_compare_pink);
SKILL_EFFECT(1052, effect_1052_clear_then_buff);
SKILL_EFFECT(1087, effect_1087_reverse_then_invalid);
SKILL_EFFECT(1128, effect_1128_defeat_seal);
SKILL_EFFECT(1280, effect_1280_scaling_current_hp);
SKILL_EFFECT(1281, effect_1281_explode_shield);
SKILL_EFFECT(1626, effect_1626_reflect_absorbed);
SKILL_EFFECT(1752, effect_1752_shield_drain_deathrattle);
SKILL_EFFECT(1803, effect_1803_on_invalid);
SKILL_EFFECT(2318, effect_2318_explode_shield);
SKILL_EFFECT(2319, effect_2319_fifth);
SKILL_EFFECT(2320, effect_2320_pill);
