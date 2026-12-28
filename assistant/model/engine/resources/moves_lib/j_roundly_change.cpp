 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool j154_engine_slots(int code, int* out, int* count) {
    switch (code) {
        case 0: out[0] = 0; *count = 1; return true;    
        case 1: out[0] = 2; *count = 1; return true;
        case 2: out[0] = 3; *count = 1; return true;
        case 3: out[0] = 2; out[1] = 3; *count = 2; return true;
        case 4: out[0] = 4; *count = 1; return true;
        case 5: out[0] = 5; *count = 1; return true;
        default: return false;
    }
}

 
void j154_apply_once(BattleContext* ctx, int target, int slot_code, int delta, int owner) {
    if (!g_core) {
        return;
    }
    int slots[2] = {0, 0};
    int count = 0;
    if (!j154_engine_slots(slot_code, slots, &count)) {
        return;
    }
    for (int i = 0; i < count; ++i) {
        if (delta < 0) {
            if (g_core->stat_drop) {
                (void)g_core->stat_drop(ctx, target, slots[i], -delta, owner);
            }
        } else if (delta > 0) {
            if (g_core->stat_change) {
                (void)g_core->stat_change(ctx, target, slots[i], delta);
            }
        }
    }
}

 
 
EffectResult j154_roundly_change_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int slot_code = args.int_args[3];
    const int delta = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target) {
        return EffectResult::kOk;
    }
    j154_apply_once(ctx, target, slot_code, delta, owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_643_roundly_change(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 643, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 643, args,
                     "643 布局=[owner,target,chance,rounds,槽位码,delta]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int rounds = args.int_args[3];
    const int slot_code = args.int_args[4];
    const int delta = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     643, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && rounds > 0 && delta != 0, 643, args,
                     "需要 chance/rounds>0 delta≠0");
    int slots[2] = {0, 0};
    int count = 0;
    EFFECT_ARG_GUARD(j154_engine_slots(slot_code, slots, &count), 643, args,
                     "643 {2} 槽位码非法（0-5）");
    if (!roll_skill_percent(*ctx, 643, 0, owner, target, chance)) {
        return EffectResult::kOk;    
    }
     
    j154_apply_once(ctx, target, slot_code, delta, owner);
     
    if (rounds > 1) {
        (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 643,
                                          rounds - 1,
                                          std::vector<int>{owner, target, 0, slot_code, delta},
                                          &j154_roundly_change_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(643, effect_643_roundly_change)
