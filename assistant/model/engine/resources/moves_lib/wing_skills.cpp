 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include "../hamo_wing_runtime.h"

namespace {

 
 
bool wing_host(BattleContext* ctx, int owner, int* out_slot = nullptr) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    const int slot = ctx->on_stage[owner];
    if (ctx->seerRobot[owner].elfPets[slot].soulMark.id != 866) {
        return false;
    }
    if (out_slot) {
        *out_slot = slot;
    }
    return true;
}

}   

 
EffectResult effect_860_gain_layers(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int n = args.int_args[2];
    int slot = -1;
    if (n <= 0 || !wing_host(ctx, owner, &slot)) {
        return EffectResult::kOk;
    }
    wing_adjust_layers(ctx, owner, slot, n);
    return EffectResult::kOk;
}

 
EffectResult effect_862_consume_layers_power(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int per_layer = args.int_args[2];
    int slot = -1;
    if (per_layer <= 0 || !wing_host(ctx, owner, &slot)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    const int layers = wing_layers(host.soulmark_storage);
    if (layers <= 0) {
        return EffectResult::kOk;
    }
    const bool fifth_exempt = layers >= 6 && ctx->executing_skill_slot(owner) == 4;
    if (!fifth_exempt) {
        wing_consume_all_layers(ctx, owner, slot);
    }
     
     
    ctx->ws.skill_power_view[owner] += per_layer * layers;
    return EffectResult::kOk;
}

 
EffectResult effect_865_gain_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int n = args.int_args[2];
    int slot = -1;
    if (n <= 0 || !wing_host(ctx, owner, &slot)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    if (hamo_wing_get(host.soulmark_storage, kWingKillRoundKey, -1) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    wing_adjust_layers(ctx, owner, slot, n);
    return EffectResult::kOk;
}

 
EffectResult effect_866_gain_by_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int on_crit = args.int_args[2];
    const int otherwise = args.int_args[3];
    int slot = -1;
    if (!wing_host(ctx, owner, &slot)) {
        return EffectResult::kOk;
    }
    const int n = ctx->crit_happened[owner] ? on_crit : otherwise;
    if (n > 0) {
        wing_adjust_layers(ctx, owner, slot, n);
    }
    return EffectResult::kOk;
}

 
SKILL_EFFECT(860, effect_860_gain_layers);
SKILL_EFFECT(862, effect_862_consume_layers_power);
SKILL_EFFECT(866, effect_866_gain_by_crit);
 
 
SKILL_EFFECT(865, effect_865_gain_on_kill);
