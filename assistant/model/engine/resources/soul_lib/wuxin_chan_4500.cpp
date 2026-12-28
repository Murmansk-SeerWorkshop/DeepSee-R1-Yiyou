 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "ade_7d8d2da6_scales.h"

namespace {

 
 
 
constexpr int kWuxinChanMarkId = 2115;

struct WuxinRuntime {
    int grant_sid = 0;          
    bool watcher_registered = false;   
};

 
EffectResult soulmark_4500_arm_off_field_protect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_mark_in_roster(owner, kWuxinChanMarkId);
    if (host_slot < 0) {
        return EffectResult::kOk;    
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
    auto& storage = host.soulmark_storage;
    if (!storage.count(kWuxinChanMarkId)) {
        storage[kWuxinChanMarkId] = WuxinRuntime{};
    }
    WuxinRuntime& rt = std::any_cast<WuxinRuntime&>(storage[kWuxinChanMarkId]);

     
    rt.grant_sid = ctx->rule_center_.grant_off_field_protect(
        owner, kWuxinChanMarkId,  -1  );

     
    if (!rt.watcher_registered) {
        rt.watcher_registered = true;
        ctx->event_center_.register_watcher(
            EventType::EVENT_VANISH,
            owner,
            ctx->roundCount,
             0,   
             false,
            [owner, host_slot](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner || ev.slot != host_slot) {
                    return;    
                }
                auto& st = wctx->seerRobot[owner].elfPets[host_slot].soulmark_storage;
                if (!st.count(kWuxinChanMarkId)) {
                    return;
                }
                WuxinRuntime& rt = std::any_cast<WuxinRuntime&>(st[kWuxinChanMarkId]);
                if (rt.grant_sid > 0) {
                    wctx->rule_center_.revoke(rt.grant_sid);
                    rt.grant_sid = 0;
                }
                 
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kWuxinChanMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4500_arm_off_field_protect,
                               false,  false, SoulScope::ROSTER),
              ade_d8f17177_NODE(OPERATION_ENTER_EXIT_STAGE,ade_7d8d2da6::chan::enter),
              ade_d8f17177_NODE(BATTLE_FIRST_MOVE_RIGHT,ade_7d8d2da6::chan::dragon),
              ade_d8f17177_NODE(BATTLE_ROUND_END,ade_7d8d2da6::chan::respond),
              ade_d8f17177_NODE(BATTLE_OLD_ROUND_END_2,ade_7d8d2da6::chan::expire)});
