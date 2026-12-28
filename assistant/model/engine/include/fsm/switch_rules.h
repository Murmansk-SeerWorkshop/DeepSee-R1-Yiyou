#pragma once

#include <fsm/battleContext.h>

 
 
 
 
 
 
 
 
 
 
 
 
inline bool is_active_switch_blocked(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return false;
    }
     
    for (int status_id = 0; status_id <= kOfficialAbnormalStatusMaxId; ++status_id) {
        if (!abnormal_status_blocks_active_switch(static_cast<AbnormalStatusId>(status_id))) {
            continue;
        }
        if (ctx->has_active_abnormal_status(robot_id, status_id)) {
            return true;
        }
    }
     
    return ctx->rule_center_.is_switch_locked(robot_id, ctx->roundCount);
}
