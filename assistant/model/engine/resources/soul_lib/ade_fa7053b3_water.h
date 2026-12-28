#pragma once
#include "../ade_fa7053b3_marks.h"

 
 
inline bool ade_fa7053b3_water_blocks(BattleContext *ctx, int source, int target) {
    auto &roster = five::ledger(ctx, 1 - source);
    if (roster.count(253301) && ctx->find_mark_in_roster(1 - source, 2533) >= 0)
        five::ledger(ctx, source)[253310 + five::Water] = ctx->roundCount + 5;
    return target == source && five::left(ctx, source, five::Water) > 0;
}
