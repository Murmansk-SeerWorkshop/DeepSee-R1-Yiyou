 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k675ArmedAuditBase = 996750000;      
constexpr int k675TickGrantAuditBase = 996750100;  

 
 
bool crit_invalid_condition(BattleContext* c, int user, int, bool is_attribute_skill) {
    if (c == nullptr || is_attribute_skill) {
        return false;    
    }
    if (!c->crit_happened[user]) {
        return false;    
    }
    if (c->ws.attack_credential[user].must_hit) {
        return false;    
    }
    return true;
}

 
 
EffectResult crit_invalid_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_seal(
         owner,  -1,  675,
         target, SealKind::SEAL_ATTACK,
         0,  1,             
         false,                   
         EffectScope::ON_STAGE,        
         crit_invalid_condition,
         0);                 
    const auto it = ctx->plugin_storage.find(k675TickGrantAuditBase + owner);
    ctx->plugin_storage[k675TickGrantAuditBase + owner] =
        (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0)) + 1;
    return EffectResult::kOk;
}

 
 
EffectResult effect_675_crit_invalid_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 675, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 675, args,
                     "675 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     675, args, "需要 owner/target ∈ {0,1} 且不同侧");
     
    if (rounds <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 675, rounds,
                                {owner, target}, &crit_invalid_tick);
    const auto it = ctx->plugin_storage.find(k675ArmedAuditBase + owner);
    ctx->plugin_storage[k675ArmedAuditBase + owner] =
        (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0)) + 1;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(675, effect_675_crit_invalid_window)
