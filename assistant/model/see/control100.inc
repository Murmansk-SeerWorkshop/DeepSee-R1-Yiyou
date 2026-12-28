bool has_blocking_control_status(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return false;
    }

    for (int status_id = 0; status_id <= kOfficialAbnormalStatusMaxId; ++status_id) {
        if (!ctx->has_active_abnormal_status(robot_id, status_id)) {
            continue;
        }
         
         
        if (status_id == static_cast<int>(AbnormalStatusId::ParasitizeOpponent)) continue;
        if (!is_control_abnormal_status(static_cast<AbnormalStatusId>(status_id))) {
            continue;
        }
         
         
         
        if (status_id == static_cast<int>(AbnormalStatusId::Fanaticism)) {
            continue;
        }
        return true;
    }

     
     
     
     
    if (ctx->has_active_abnormal_status(robot_id,
            static_cast<int>(AbnormalStatusId::Fanaticism))
        && ctx->opponent_is_faith_target(robot_id)) {
        return true;
    }
    return false;
}
