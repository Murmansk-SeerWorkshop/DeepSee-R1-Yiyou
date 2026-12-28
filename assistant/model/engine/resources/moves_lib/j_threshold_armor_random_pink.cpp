 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1526AuditBase = 990152600;    

 
 
EffectResult effect_1664_first_move_threshold_armor(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1664, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1664, args,
                     "1664 布局=[self,target,门槛]");
    const int self = args.int_args[0];
    const int threshold = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1664, args, "owner 越界");
    const int opp = 1 - self;
    if (threshold <= 0) {
        return EffectResult::kOk;    
    }

     
     
     
    if (executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;
    }

     
     
    auto condition = [threshold](BattleContext*, int, int power, bool is_attribute_skill) {
        return !is_attribute_skill && power < threshold;
    };
    ctx->rule_center_.grant_seal(
         self,  -1,  1664,
         opp, SealKind::SEAL_ATTACK,
         0,  1,             
         false,                   
         EffectScope::ON_STAGE,        
         condition,
         0);                 

     
     
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, self, ctx->roundCount,  1,
         false,
        [self, opp, threshold](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != self || ev.target != opp) {
                return;    
            }
            auto refreshed = [threshold](BattleContext*, int, int power, bool is_attribute_skill) {
                return !is_attribute_skill && power < threshold;
            };
            c->rule_center_.grant_seal(
                self, -1, 1664, opp, SealKind::SEAL_ATTACK,
                 0,  2,         
                 false, EffectScope::ON_STAGE,
                 refreshed,  0);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1526_random_pink_range(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1526, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1526, args,
                     "1526 布局=[owner,target,lo,hi]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1526, args, "需要 owner/target ∈ {0,1} 且不同侧");

    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    EFFECT_ARG_GUARD(lo > 0 && hi >= lo, 1526, args, "需要 0 < lo <= hi");

     
    const int amount = choose_skill_range(*ctx, 1526, 0, owner, target, lo, hi,
                                          ChanceSingleton::SkipDraw);
    ctx->plugin_storage[k1526AuditBase + owner] = amount;    
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, target, amount);     
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult effect_900001_invalid_pp_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 900001, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 900001, args,
                     "900001 布局=[owner,target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     900001, args, "需要 owner/target ∈ {0,1} 且不同侧");
    if (g_core && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, target, 1);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1664, effect_1664_first_move_threshold_armor)
SKILL_EFFECT(1526, effect_1526_random_pink_range)
SKILL_EFFECT(900001, effect_900001_invalid_pp_reduce)
