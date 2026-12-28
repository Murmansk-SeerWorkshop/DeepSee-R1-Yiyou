 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool has_anomaly_active(BattleContext* ctx, int side, int status_id) {
    return ctx && side >= 0 && side <= 1 && status_id >= 0
        && status_id < kOfficialAbnormalStatusSlotCount
        && ctx->roundCount < ctx->abnormal_status_end_round[side][status_id];
}

 
int official_stat_to_engine_slot(int official) {
    switch (official) {
        case 0: return 0;
        case 1: return 2;
        case 2: return 1;
        case 3: return 3;
        case 4: return 4;
        case 5: return 5;
        default: return -1;
    }
}

 
EffectResult effect_182_anomaly_gate_self_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 182, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 182, args,
                     "182 布局=[owner,target,status,stat,chance,levels]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int status = args.int_args[2];
    const int official_stat = args.int_args[3];
    const int chance = args.int_args[4];
    const int levels = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 182,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(status), 182, args, "182 {0} 异常码越界");
    EFFECT_ARG_GUARD(levels > 0, 182, args, "182 {3} 增量需 > 0");
    const int slot = official_stat_to_engine_slot(official_stat);
    EFFECT_ARG_GUARD(slot >= 0, 182, args, "182 {1} 能力码超出官方码序（0-5）");

    if (!has_anomaly_active(ctx, opp, status)) {
        return EffectResult::kOk;    
    }
     
    if (chance <= 0) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 182, 0, owner, owner, chance)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_change(ctx, owner, slot, levels);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(182, effect_182_anomaly_gate_self_boost)
