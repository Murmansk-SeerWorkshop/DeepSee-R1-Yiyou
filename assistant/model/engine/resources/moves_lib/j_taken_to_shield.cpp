 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "ade_3d4684ff_shields.h"

#include <algorithm>
#include <memory>

namespace {

 
 
EffectResult effect_1768_taken_attack_to_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1768, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1768, args,
                     "1768 布局=[owner,target,counts,cap]");
    const int self = args.int_args[0];
    const int counts = args.int_args[2];
    const int cap = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1768, args, "owner 越界");
    EFFECT_ARG_GUARD(counts > 0 && cap > 0, 1768, args, "需要 counts/cap > 0");
    self_shield::expire_on_leave(ctx, self, 1768, 1768);
    constexpr int shieldBudget = 1850005;
    ctx->getPet(self).on_stage_storage[shieldBudget]=std::array<int,2>{counts,cap};
    limited_skill::watch(ctx,self,1768,EventType::EVENT_TAKE_DAMAGE,WatcherScope::ON_STAGE,0,
        [self,shieldBudget](BattleContext* c,const BattleEvent& ev) {
            if (ev.target!=self || ev.damage_kind!=int(DamageKind::NORMAL) || ev.amount<=0)
                return false;
            auto& mem=c->getPet(self).on_stage_storage;
            auto budget=std::any_cast<std::array<int,2>>(&mem[shieldBudget]);
            if (!budget) return true;
            auto& [remaining,room]=*budget;
            const int add=std::min(ev.amount,room);
            c->getPet(self).shield_bank_.add(0,add,1768,0);
            room-=add;
            return --remaining==0 || room==0;
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1768, effect_1768_taken_attack_to_shield)
