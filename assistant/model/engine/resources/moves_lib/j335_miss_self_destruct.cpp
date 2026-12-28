 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k72ExecAudit   = 1007200001;    
constexpr int k72ResultAudit = 1007200002;    

}   

 
 
 
 
EffectResult effect_72_miss_self_destruct(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 72, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 72, args,
                     "72 布局=[owner,target]（register_branch 绑定）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 72, args, "需要 owner∈{0,1}");
    if (!g_core || !g_core->defeat_pet) {
        return EffectResult::kOk;
    }
    const int slot = ctx->on_stage[self];
    ElfPet& me = ctx->seerRobot[self].elfPets[slot];
    if (me.hp <= 0) {
        return EffectResult::kOk;    
    }
    me.hp = 0;    
    const DefeatResult r = g_core->defeat_pet(ctx, self, slot,  1 - self,
                                              DefeatCause::HP_CONSUME);
    ctx->plugin_storage[k72ExecAudit + self] = 1;
    ctx->plugin_storage[k72ResultAudit + self] = static_cast<int>(r);
    return EffectResult::kOk;
}

 
SKILL_EFFECT(72, effect_72_miss_self_destruct)
