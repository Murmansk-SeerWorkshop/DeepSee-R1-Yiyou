#pragma once
#include "common.h"

namespace pets_a {
 
 
template<SoulNodeFn Fn>
EffectResult on_stage(BattleContext* ctx,const SoulNodeArgs& a) {
    if(!ctx || a.owner<0 || a.owner>1 || a.host_slot<0 || a.host_slot>=6 ||
       ctx->on_stage[a.owner]!=a.host_slot) return EffectResult::kOk;
    return Fn(ctx,a);
}
}
