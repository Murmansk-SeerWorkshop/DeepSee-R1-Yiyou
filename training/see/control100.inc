bool has_blocking_control_status(const BattleContext* ctx, int robot_id) {
    if (!ctx || robot_id < 0 || robot_id > 1) {
        return false;
    }

    for (int status_id = 0; status_id <= kOfficialAbnormalStatusMaxId; ++status_id) {
        if (!ctx->has_active_abnormal_status(robot_id, status_id)) {
            continue;
        }
        // effect_des 12（icon 3）寄生是弱化，不禁止行动。保留 3/4 两个寄生槽的
        // 既有结算分工，不能把随机附加到的 3 号标记当成控场。
        if (status_id == static_cast<int>(AbnormalStatusId::ParasitizeOpponent)) continue;
        if (!is_control_abnormal_status(static_cast<AbnormalStatusId>(status_id))) {
            continue;
        }
        // 狂信(41) 是**条件**禁行动（官方 effect_des 515）：
        //   「控制类异常状态，该状态下**对手为信仰对象时**自身无法行动」
        // → 跳过它，交给下面的专门判定；其余控制类照旧整段禁行动。
        if (status_id == static_cast<int>(AbnormalStatusId::Fanaticism)) {
            continue;
        }
        return true;
    }

    // 狂信：**只有"此刻在场的对手正好就是自己的信仰对象"时才禁行动**。
    // 两段式语义（语料）：「如果对手进入狂信后，信仰我方在场精灵时，如果此时我方切换为
    // **非信仰对象的精灵**，那么对手挂着狂信异常**依然可以正常出招**」——信仰对象是**存下来的引用**，
    // 判的是"当前在场上的是不是它"。所以不能把它当无条件控制类。
    if (ctx->has_active_abnormal_status(robot_id,
            static_cast<int>(AbnormalStatusId::Fanaticism))
        && ctx->opponent_is_faith_target(robot_id)) {
        return true;
    }
    return false;
}
