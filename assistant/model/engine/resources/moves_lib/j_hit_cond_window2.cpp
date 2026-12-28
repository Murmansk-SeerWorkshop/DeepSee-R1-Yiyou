 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kSemanticToEngine[6] = {0, 2, 1, 3, 4, 5};

 
int j132_drop_once(BattleContext* ctx, int owner, int target, const int* vals) {
    if (!g_core || !g_core->stat_drop) {
        return 0;
    }
    int landed = 0;
    for (int i = 0; i < 6; ++i) {
        if (vals[i] >= 0) {
            continue;    
        }
        if (g_core->stat_drop(ctx, target, kSemanticToEngine[i], -vals[i], owner) ==
            StatDropResult::SUCCESS) {
            ++landed;
        }
    }
    return landed;
}

 
void j132_fallback_max_hp(BattleContext* ctx, int target, int denom) {
    if (!g_core || !g_core->reduce_max_hp_flat || denom <= 0) {
        return;
    }
    (void)g_core->reduce_max_hp_flat(ctx, target, ctx->on_stage[target], max_hp_of(ctx, target) / denom,
                                     1);
}

 
EffectResult j132_hit_window_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 9) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[8];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target || denom <= 0) {
        return EffectResult::kOk;
    }
    if (j132_drop_once(ctx, owner, target, args.int_args + 2) == 0) {
        j132_fallback_max_hp(ctx, target, denom);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1028_hit_cond_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1028, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 10, 1028, args,
                     "1028 布局=[owner,target,rounds,语义序六槽,denom]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[9];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1028, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 1028, args, "需要 回合/分母 > 0");
    if (ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
     
    if (j132_drop_once(ctx, owner, target, args.int_args + 3) == 0) {
        j132_fallback_max_hp(ctx, target, denom);
    }
     
    if (rounds > 1) {
        std::vector<int> payload{owner, target};
        for (int i = 0; i < 6; ++i) {
            payload.push_back(args.int_args[3 + i]);
        }
        payload.push_back(denom);
        (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1028,
                                          rounds - 1, std::move(payload),
                                          &j132_hit_window_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1028, effect_1028_hit_cond_window)
