 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k193AppliedSeqBase = 991930100;

 
int storage_int(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
bool has_anomaly_active(BattleContext* ctx, int side, int status_id) {
    return ctx && side >= 0 && side <= 1 && status_id >= 0
        && status_id < kOfficialAbnormalStatusSlotCount
        && ctx->roundCount < ctx->abnormal_status_end_round[side][status_id];
}

 
EffectResult effect_193_status_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 193, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 193, args,
                     "193 布局=[owner,target,status]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int status = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 193,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(status), 193, args,
                     "193 {0} 异常码越界");
    if (!has_anomaly_active(ctx, opp, status)) {
        return EffectResult::kOk;    
    }
     
    const int key = k193AppliedSeqBase + owner;
    const int seq = ctx->skill_use_seq[owner];
    if (storage_int(ctx, key, -1) == seq) {
        return EffectResult::kOk;    
    }
    set_storage_int(ctx, key, seq);
    amp_extra(ctx, owner, 100);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(193, effect_193_status_double)
