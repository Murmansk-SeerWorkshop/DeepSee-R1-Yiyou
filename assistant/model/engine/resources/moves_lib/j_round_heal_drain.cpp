 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "use_window.h"
#include "../absorb.h"

namespace {

 

inline void drain_points(BattleContext* ctx, int owner, int opp, int points) {
    (void)absorb_hp::take(ctx, owner, opp, points, DamageKind::FIXED);
}

 
 
inline int heal_off_field_party(BattleContext* ctx, int side, int pts) {
    if (!ctx || pts <= 0) {
        return 0;
    }
    auto& pets = ctx->seerRobot[side].elfPets;
    int total = 0;
    const int n = static_cast<int>(pets.size()) < 6 ? static_cast<int>(pets.size()) : 6;
    for (int i = 0; i < n; ++i) {
        if (i == ctx->on_stage[side]) {
            continue;    
        }
        ElfPet& p = pets[i];
        if (p.hp <= 0) {
            continue;    
        }
        if (ctx->is_vanished(side, i)) {
            continue;    
        }
        int max_hp = p.numericalBase[NumericalPropertyIndex::HP];
        if (max_hp <= 0) {
            max_hp = p.numericalProperties[NumericalPropertyIndex::HP];
        }
        if (max_hp <= 0) {
            continue;
        }
        const int before = p.hp;
        p.hp = std::min(before + pts, max_hp);
        total += p.hp - before;
    }
    return total;
}

 
EffectResult effect_791_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int base = max_hp_of(ctx, self) / denom;
    if (base <= 0 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const bool low = ctx->getPet(self).hp < ctx->getPet(opp).hp;
    g_core->heal_amount(ctx, self, low ? base * 2 : base);
    return EffectResult::kOk;
}

EffectResult effect_791_round_heal_low(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 791, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 791, args,
                     "791 布局=[owner,target,回合,分母]（int_count>=4）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 791, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 791, args, "需要 回合/分母 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 791, rounds, {self, opp, denom},
                              &effect_791_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1875_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    const int base = max_hp / denom;
    if (base <= 0 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const bool low = 1LL * ctx->getPet(self).hp * std::max(1, low_denom) < max_hp;
    const int healed = heal_max_hp_fraction(ctx, self, denom)
                           + (low ? heal_max_hp_fraction(ctx, self, denom) : 0);
    if (healed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, self);
    }
    (void)base;
    return EffectResult::kOk;
}

EffectResult effect_1875_round_heal_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1875, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1875, args,
                     "1875 布局=[owner,target,回合,分母,低体分母]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1875,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && low_denom > 0, 1875, args,
                     "需要 回合/分母 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 1875, rounds, {self, opp, denom, low_denom},
                              &effect_1875_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1924_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->heal_amount || points <= 0) {
        return EffectResult::kOk;
    }
    const int before = ctx->getPet(self).hp;
    g_core->heal_amount(ctx, self, points);
    const int healed = ctx->getPet(self).hp - before;
    if (healed > 0 && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, healed);
    }
    return EffectResult::kOk;
}

EffectResult effect_1924_round_heal_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1924, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1924, args,
                     "1924 布局=[owner,target,回合,点数]（int_count>=4）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1924,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && points > 0, 1924, args, "需要 回合/点数 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1924, rounds, {self, opp, points},
                              &effect_1924_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1695_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int alt_denom = args.int_args[3];
    if (!executed_skill_this_round(ctx, self) || !g_core) return EffectResult::kOk;
     
    auto& stamp=ctx->getPet(self).on_stage_storage[1695001];
    if (any_int_or(stamp,-1)==ctx->roundCount) return EffectResult::kOk;
    stamp=ctx->roundCount;
    if (ctx->getPet(self).hp >= max_hp_of(ctx, self)) {
         
        const int max_hp = max_hp_of(ctx, self);
        if (max_hp / std::max(1, alt_denom) > 0 && g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, opp, max_hp / alt_denom, DamageKind::PERCENT_VALUE,
                                     self);
        }
        return EffectResult::kOk;
    }
    const int healed = heal_max_hp_fraction(ctx, self, denom);
    if (healed > 0 && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

EffectResult effect_1695_round_heal_full_alt(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1695, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1695, args,
                     "1695 布局=[owner,target,回合,分母,转变分母]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int alt_denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1695,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && alt_denom > 0, 1695, args,
                     "需要 回合/分母 > 0");
    const std::vector<int> tick{self, opp, denom, alt_denom};
    effect_1695_tick(ctx, EffectArgs(tick));
    for (const State st : {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT,
                           State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
         
        register_window_from_now(ctx, st, self, 1695, rounds, tick, &effect_1695_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1602_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    const int team_pts = args.int_args[3];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(self).hp >= max_hp_of(ctx, self)) {
        heal_off_field_party(ctx, self, team_pts);
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, self, denom);
    return EffectResult::kOk;
}

EffectResult effect_1602_round_heal_bench(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1602, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1602, args,
                     "1602 布局=[owner,target,回合,分母,场下点数]（int_count>=5）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int team_pts = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1602, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && team_pts > 0, 1602, args,
                     "需要 回合/分母/点数 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1602, rounds, {self, 1 - self, denom, team_pts},
                              &effect_1602_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1842_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    const int boosted = args.int_args[3];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const bool low = ctx->getPet(self).hp < ctx->getPet(opp).hp;
    drain_points(ctx, self, opp, low ? boosted : points);
    return EffectResult::kOk;
}

EffectResult effect_1842_round_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1842, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1842, args,
                     "1842 布局=[owner,target,回合,点数,提升点数]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int points = args.int_args[3];
    const int boosted = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1842,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && points > 0 && boosted > 0, 1842, args,
                     "需要 回合/点数 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 1842, rounds, {self, opp, points, boosted},
                              &effect_1842_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1983_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    (void)drain_points(ctx, self, opp, points);
    return EffectResult::kOk;
}

EffectResult effect_1983_round_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1983, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1983, args,
                     "1983 布局=[owner,target,回合,点数]（int_count>=4）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1983,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && points > 0, 1983, args, "需要 回合/点数 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1983, rounds, {self, opp, points},
                              &effect_1983_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1836_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
     
    const int base = max_hp_of(ctx, opp) / denom;
    if (base <= 0) {
        return EffectResult::kOk;
    }
    const bool low = 1LL * ctx->getPet(self).hp * low_denom < max_hp;
    if (low) {
         
        if (g_core && g_core->deal_pink_damage) {
            g_core->deal_pink_damage(ctx, opp, base * 2, DamageKind::PERCENT_VALUE, self);
        }
        return EffectResult::kOk;
    }
    if (g_core && g_core->drain_hp) {
        (void)g_core->drain_hp(ctx,  self,  opp, denom);
    }
    return EffectResult::kOk;
}

EffectResult effect_1836_round_drain_alt(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1836, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1836, args,
                     "1836 布局=[owner,target,回合,分母,低体分母]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1836,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && low_denom > 0, 1836, args,
                     "需要 回合/分母 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1836, rounds, {self, opp, denom, low_denom},
                              &effect_1836_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2021_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    const int low_denom = args.int_args[3];
    const int alt_points = args.int_args[4];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const bool low =
        ctx->getPet(self).hp < max_hp_of(ctx, self) / std::max(1, low_denom);
    if (low) {
         
        (void)drain_points(ctx, self, opp, alt_points);
        return EffectResult::kOk;
    }
    if (g_core && g_core->heal_amount && points > 0) {
        (void)g_core->heal_amount(ctx, self, points);
    }
    return EffectResult::kOk;
}

EffectResult effect_2021_round_heal_alt(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2021, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2021, args,
                     "2021 布局=[owner,target,回合,点数,低体分母,转变点数]（int_count>=6）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int points = args.int_args[3];
    const int low_denom = args.int_args[4];
    const int alt_points = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 2021,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && points > 0 && low_denom > 0 && alt_points > 0, 2021, args,
                     "需要 参数 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 2021, rounds,
                              {self, opp, points, low_denom, alt_points}, &effect_2021_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1839_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, self, denom);
    return EffectResult::kOk;
}

EffectResult effect_1839_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int drain_denom = args.int_args[2];
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->drain_hp) {
        (void)g_core->drain_hp(ctx, self, opp, drain_denom);
    }
    return EffectResult::kOk;
}

EffectResult effect_1839_round_heal_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1839, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1839, args,
                     "1839 布局=[owner,target,回合,分母,吸取分母]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int drain_denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1839,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && drain_denom > 0, 1839, args,
                     "需要 回合/分母 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 1839, rounds, {self, opp, denom},
                              &effect_1839_heal_tick);
    }
     
    register_window_from_now(ctx, State::BATTLE_OLD_ROUND_END_1, self, 1839, rounds,
                          {self, opp, drain_denom}, &effect_1839_drain_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_2007_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    (void)heal_max_hp_fraction(ctx, self, denom);
    return EffectResult::kOk;
}

EffectResult effect_2007_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int drain_pts = args.int_args[2];
     
    bool boosted = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            boosted = true;
        }
    }
    if (!boosted) {
        return EffectResult::kOk;
    }
    drain_points(ctx, self, opp, drain_pts);
    if (drain_pts > 0) {
         
        ctx->getPet(opp).shield_bank_.add( 0, drain_pts,  2007,
                                           0);
    }
    return EffectResult::kOk;
}

EffectResult effect_2007_round_heal_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2007, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2007, args,
                     "2007 布局=[owner,target,回合,分母,吸取点数]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int drain_pts = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 2007,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && drain_pts > 0, 2007, args,
                     "需要 回合/分母/点数 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 2007, rounds, {self, opp, denom},
                              &effect_2007_heal_tick);
    }
    register_round_effect(ctx, State::BATTLE_OLD_ROUND_END_1, self, 2007, rounds,
                          {self, opp, drain_pts}, &effect_2007_drain_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1785_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int team_pts = args.int_args[3];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(self).hp >= max_hp_of(ctx, self)) {
        heal_off_field_party(ctx, self, team_pts);
    }
    if (g_core && g_core->drain_hp) {
        (void)g_core->drain_hp(ctx, self, opp, denom);
    }
    return EffectResult::kOk;
}

EffectResult effect_1785_round_drain_bench(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1785, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1785, args,
                     "1785 布局=[owner,target,回合,分母,场下点数]（int_count>=5）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int team_pts = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1785,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && team_pts > 0, 1785, args,
                     "需要 回合/分母/点数 > 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 1785, rounds, {self, opp, denom, team_pts},
                              &effect_1785_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(791, effect_791_round_heal_low)
SKILL_EFFECT(1875, effect_1875_round_heal_pink)
SKILL_EFFECT(1924, effect_1924_round_heal_fixed)
SKILL_EFFECT(1695, effect_1695_round_heal_full_alt)
SKILL_EFFECT(1602, effect_1602_round_heal_bench)
SKILL_EFFECT(1842, effect_1842_round_drain)
SKILL_EFFECT(1983, effect_1983_round_drain)
SKILL_EFFECT(1836, effect_1836_round_drain_alt)
SKILL_EFFECT(2021, effect_2021_round_heal_alt)
SKILL_EFFECT(1839, effect_1839_round_heal_drain)
SKILL_EFFECT(2007, effect_2007_round_heal_drain)
SKILL_EFFECT(1785, effect_1785_round_drain_bench)
