 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditBase = 1020310000;    
constexpr int kActionSelectSkill = 1;     

void j337_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

int j337_get_storage(BattleContext& ctx, int owner, int slot, int def = 0) {
    const auto it = ctx.plugin_storage.find(kAuditBase + owner * 16 + slot);
    if (it == ctx.plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

 
 
 
int j337_sync_side(BattleContext* ctx, int side, int remaining) {
    ElfPet& pet = ctx->getPet(side);
    int change = 0;
    int slot = 0;
    for (Skills& sk : pet.skills) {
        const int idx = slot++;
        if (sk.pp == -1 || sk.maxPP == -1) {
            continue;    
        }
        const int after = std::max(0, std::min(remaining, sk.maxPP));    
        const int before = sk.pp;
        if (after == before) {
            continue;
        }
        sk.pp = after;
        if (after < before) {
            change += before - after;
            ctx->event_center_.emit(BattleEvent{
                EventType::EVENT_PP_REDUCED,  -1, side,
                 before - after, static_cast<int>(ctx->currentState),
                 -1,  false,  idx});
        }
    }
    return change;
}

 
 
int j337_apply_branch(BattleContext* ctx, int owner, int target, int anomaly) {
    if (!g_core || !g_core->apply_anomaly_checked
        || !is_valid_abnormal_status_id(anomaly)) {
        return static_cast<int>(ApplyAnomalyResult::INVALID_PARAM);
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner,
         100, ChanceSource::Skill);
    return static_cast<int>(r);
}

}   

 
 
 
EffectResult effect_2031_pp_equalize_cond_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2031, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2031, args,
                     "2031 布局=[owner,target,对手阈值,对手码,自身阈值,自身码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int thr_opp = args.int_args[2];
    const int an_opp = args.int_args[3];
    const int thr_self = args.int_args[4];
    const int an_self = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2031, args, "需要 owner/target ∈ {0,1} 且异侧");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(an_opp) && is_valid_abnormal_status_id(an_self),
                     2031, args, "需要 异常码 ∈ [0,43]");
     
    for (int s = 0; s < 8; ++s) {
        j337_set_storage(ctx, kAuditBase + owner * 16 + s, (s == 5 || s == 6) ? -1 : 0);
    }
     
     
    if (ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return EffectResult::kOk;
    }
    const int skill_slot = ctx->roundChoice[owner][1];
    if (skill_slot < 0 || skill_slot >= 5) {
        return EffectResult::kOk;
    }
    const Skills& carrying = ctx->getPet(owner).skills[static_cast<std::size_t>(skill_slot)];
    if (carrying.pp == -1) {
        return EffectResult::kOk;    
    }
    const int remaining = carrying.pp;
    j337_set_storage(ctx, kAuditBase + owner * 16 + 0, remaining);
    j337_set_storage(ctx, kAuditBase + owner * 16 + 7, 1);
     
    const int change_opp = j337_sync_side(ctx, target, remaining);
    const int change_self = j337_sync_side(ctx, owner, remaining);
    j337_set_storage(ctx, kAuditBase + owner * 16 + 1, change_opp);
    j337_set_storage(ctx, kAuditBase + owner * 16 + 2, change_self);
     
    if (change_opp >= thr_opp) {
        j337_set_storage(ctx, kAuditBase + owner * 16 + 3, 1);
        j337_set_storage(ctx, kAuditBase + owner * 16 + 5,
                         j337_apply_branch(ctx, owner, target, an_opp));
    }
     
    if (change_self >= thr_self) {
        j337_set_storage(ctx, kAuditBase + owner * 16 + 4, 1);
        j337_set_storage(ctx, kAuditBase + owner * 16 + 6,
                         j337_apply_branch(ctx, owner, target, an_self));
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(2031, effect_2031_pp_equalize_cond_anomaly)
