 
#include "ade_ce8a893d_xuan.h"
#include "common.h"

namespace {

 
 
EffectResult zhenwu_2553_grant_reclass_ticket(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
     
    ctx->rule_center_.grant_leave_cause_reclass(
        owner,
         2553,
        [owner](BattleContext* c, int, int, bool) -> bool {
            if (!c) {
                return false;
            }
            const int holder = c->find_mark_in_roster(owner, 2553);
            return holder >= 0 && c->seerRobot[owner].elfPets[holder].hp > 0;
        },
        EffectScope::TEAM);
    return EffectResult::kOk;
}

 
     
     
     
     
    SOUL_PROGRAM(2553, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,
                                        &zhenwu_2553_grant_reclass_ticket,
                                         true,  false, SoulScope::ROSTER),
        SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &ade_ce8a893d_xuan::open,true,false,SoulScope::ROSTER),
        SOUL_NODE(State::BATTLE_ROUND_START, &ade_ce8a893d_xuan::start,false,false,SoulScope::STAGE),
        SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT, &ade_ce8a893d_xuan::first,false,false,SoulScope::STAGE),
        SOUL_NODE(State::BATTLE_SECOND_AFTER_ACTION, &ade_ce8a893d_xuan::second,false,false,SoulScope::STAGE,true)});

}   
