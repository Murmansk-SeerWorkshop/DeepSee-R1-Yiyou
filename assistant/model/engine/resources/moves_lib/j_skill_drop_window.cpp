 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kLandAuditBase = 991393100;     
constexpr int kPinkAuditBase = 991393200;     
constexpr int kApplyAuditBase = 991393300;    

void j302_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

int j302_storage(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second, 0);
}

 
 
 
 
bool j302_drop_landed(StatDropResult r) {
    return r == StatDropResult::SUCCESS;
}

 
void j302_apply_once(BattleContext* ctx, int owner, int opp, int def_down, int spd_down,
                     int denom) {
    if (!ctx || !g_core) {
        return;
    }
    int attempted = 0;
    int landed = 0;
    if (def_down > 0 && g_core->stat_drop) {
        ++attempted;
        if (j302_drop_landed(g_core->stat_drop(
                ctx, opp, static_cast<int>(NumericalPropertyIndex::DEFENSE), def_down, owner))) {
            ++landed;
        }
    }
    if (spd_down > 0 && g_core->stat_drop) {
        ++attempted;
        if (j302_drop_landed(g_core->stat_drop(
                ctx, opp, static_cast<int>(NumericalPropertyIndex::SPEED), spd_down, owner))) {
            ++landed;
        }
    }
    j302_set_storage(ctx, kLandAuditBase + owner, landed);

    int pink = 0;
    if (attempted > 0 && landed == 0 && denom > 0 && g_core->deal_pink_damage) {
        pink = max_hp_of(ctx, opp) / denom;
        if (pink > 0) {
            (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::PERCENT_VALUE, owner);
        }
    }
    j302_set_storage(ctx, kPinkAuditBase + owner, pink);

    j302_set_storage(ctx, kApplyAuditBase + owner,
                     j302_storage(ctx, kApplyAuditBase + owner) + 1);
}

 
 
 
EffectResult j302_1393_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int def_down = args.int_args[2];
    const int spd_down = args.int_args[3];
    const int denom = args.int_args[4];
    const int start = args.int_args[5];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start) {
        return EffectResult::kOk;    
    }
    j302_apply_once(ctx, owner, opp, def_down, spd_down, denom);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1393_skill_drop_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1393, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1393, args,
                     "1393 布局=[owner,target,回合,防降,速降,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int def_down = args.int_args[3];
    const int spd_down = args.int_args[4];
    const int denom = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1393,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1393, args, "需要 回合 > 0");
     
    EFFECT_ARG_GUARD(def_down >= 0 && spd_down >= 0 && denom >= 0, 1393, args,
                     "需要 防降/速降/分母 ≥ 0");

     
    j302_apply_once(ctx, owner, opp, def_down, spd_down, denom);

     
     
    if (rounds > 1) {
        const std::vector<int> payload{owner, opp, def_down, spd_down, denom,
                                       ctx->roundCount + 1};
        for (const State st :
             {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
            (void)register_next_rounds_effect(ctx, st, owner, 1393, rounds - 1, payload,
                                              &j302_1393_tick);
        }
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1393, effect_1393_skill_drop_window)
