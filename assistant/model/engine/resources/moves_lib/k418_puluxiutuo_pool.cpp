 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <vector>

namespace {

 
constexpr int k1942ReleaseAudit = 1019420001;
constexpr int k1942PickAudit    = 1019420002;
constexpr int k1942LandAudit    = 1019420003;
constexpr int k1943ReleaseAudit = 1019430001;
constexpr int k1943PickAudit    = 1019430002;
constexpr int k1943LandAudit    = 1019430003;
constexpr int k1944ModeAudit    = 1019440001;
constexpr int k1944ExpiryAudit  = 1019440002;
constexpr int k1945ModeAudit    = 1019450001;
constexpr int k1945ExpiryAudit  = 1019450002;

 
constexpr int kHuiNengBase = 4696000;    
constexpr int kShiNengBase = 4696010;    

 
int k418_marker_expiry(const BattleContext* ctx, int base, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(base + side);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
bool k418_marker_held(const BattleContext* ctx, int base, int side) {
    if (!ctx) {
        return false;
    }
    const int expiry = k418_marker_expiry(ctx, base, side);
    return expiry > 0 && expiry >= ctx->roundCount;
}

 
int k418_marker_attach_or_refresh(BattleContext* ctx, int base, int side,
                                  int attach_rounds, int refresh_rounds) {
    const int now = ctx->roundCount;
    const bool held = k418_marker_held(ctx, base, side);
    const int expiry = now + (held ? refresh_rounds : attach_rounds) - 1;
    ctx->plugin_storage[base + side] = expiry;
    return held ? 2 : 1;
}

 
bool k418_marker_release(BattleContext* ctx, int base, int side) {
    if (!k418_marker_held(ctx, base, side)) {
        return false;
    }
    ctx->plugin_storage.erase(base + side);
    return true;
}

 
 
int k418_release_anomalies(BattleContext* ctx, int rule, int owner, int target, int kinds,
                           const int trio[3], int pick_audit, int land_audit) {
     
     
    ChanceOption pool[] = {{trio[0], 1}, {trio[1], 1}, {trio[2], 1}};
    int picked = 0;
    int chosen[3] = {-1, -1, -1};
    const int n = kinds < 3 ? kinds : 3;
    for (int i = 0; i < n; ++i) {
        const auto remaining = std::span<const ChanceOption>(pool + i, 3 - i);
        chosen[i] = choose_skill_slot(*ctx, rule, 0, owner, target, remaining);
        std::iter_swap(pool + i, std::find(pool + i, pool + 3, ChanceOption{chosen[i], 1}));
        picked |= (1 << chosen[i]);    
    }
    ctx->plugin_storage[pick_audit] = picked;
    int landed = 0;
    if (g_core && g_core->apply_anomaly_checked) {
        for (int i = 0; i < n; ++i) {
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                ctx, target, chosen[i], random_anomaly_duration(), owner, 100,
                ChanceSource::Skill);
            if (r == ApplyAnomalyResult::SUCCESS
                || r == ApplyAnomalyResult::REPLACED_EXISTING
                || r == ApplyAnomalyResult::DURATION_EXTENDED) {
                landed |= (1 << chosen[i]);
            }
        }
    }
    ctx->plugin_storage[land_audit] = landed;
    return landed;
}

 
EffectResult effect_1942_release_huineng_anomaly(BattleContext* ctx,
                                                 const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1942, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1942, args,
                     "1942 布局=[owner,target,随机附加种数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int kinds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1942, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(kinds >= 0 && kinds <= 3, 1942, args, "需要 种数∈[0,3]");
    const bool released = k418_marker_release(ctx, kHuiNengBase, owner);
    ctx->plugin_storage[k1942ReleaseAudit] = released ? 1 : 0;
    if (!released) {
        return EffectResult::kOk;    
    }
     
    static const int kTrio[3] = {static_cast<int>(AbnormalStatusId::Paralysis),    
                                 static_cast<int>(AbnormalStatusId::Fear),         
                                 static_cast<int>(AbnormalStatusId::Fatigue)};     
    k418_release_anomalies(ctx, 1942, owner, target, kinds, kTrio,
                           k1942PickAudit, k1942LandAudit);
    return EffectResult::kOk;
}

 
EffectResult effect_1943_release_shineng_anomaly(BattleContext* ctx,
                                                 const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1943, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1943, args,
                     "1943 布局=[owner,target,随机附加种数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int kinds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1943, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(kinds >= 0 && kinds <= 3, 1943, args, "需要 种数∈[0,3]");
    const bool released = k418_marker_release(ctx, kShiNengBase, target);
    ctx->plugin_storage[k1943ReleaseAudit] = released ? 1 : 0;
    if (!released) {
        return EffectResult::kOk;    
    }
    static const int kTrio[3] = {static_cast<int>(AbnormalStatusId::Icebound),      
                                 static_cast<int>(AbnormalStatusId::Incinerate),    
                                 static_cast<int>(AbnormalStatusId::Infection)};    
    k418_release_anomalies(ctx, 1943, owner, target, kinds, kTrio,
                           k1943PickAudit, k1943LandAudit);
    return EffectResult::kOk;
}

 
EffectResult effect_1944_huineng_attach_refresh(BattleContext* ctx,
                                                const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1944, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1944, args,
                     "1944 布局=[owner,target,附加回合,刷新回合]");
    const int owner = args.int_args[0];
    const int attach_rounds = args.int_args[2];
    const int refresh_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && attach_rounds > 0 && refresh_rounds > 0,
                     1944, args, "需要 owner∈{0,1} 且 两档回合>0");
    const int mode = k418_marker_attach_or_refresh(ctx, kHuiNengBase, owner,
                                                   attach_rounds, refresh_rounds);
    ctx->plugin_storage[k1944ModeAudit] = mode;
    ctx->plugin_storage[k1944ExpiryAudit] =
        k418_marker_expiry(ctx, kHuiNengBase, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1945_shineng_attach_refresh(BattleContext* ctx,
                                                const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1945, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1945, args,
                     "1945 布局=[owner,target,附加回合,刷新回合]");
    const int target = args.int_args[1];
    const int attach_rounds = args.int_args[2];
    const int refresh_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(target >= 0 && target <= 1 && attach_rounds > 0 && refresh_rounds > 0,
                     1945, args, "需要 target∈{0,1} 且 两档回合>0");
    const int mode = k418_marker_attach_or_refresh(ctx, kShiNengBase, target,
                                                   attach_rounds, refresh_rounds);
    ctx->plugin_storage[k1945ModeAudit] = mode;
    ctx->plugin_storage[k1945ExpiryAudit] =
        k418_marker_expiry(ctx, kShiNengBase, target);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1942, effect_1942_release_huineng_anomaly)
SKILL_EFFECT(1943, effect_1943_release_shineng_anomaly)
SKILL_EFFECT(1944, effect_1944_huineng_attach_refresh)
SKILL_EFFECT(1945, effect_1945_shineng_attach_refresh)
