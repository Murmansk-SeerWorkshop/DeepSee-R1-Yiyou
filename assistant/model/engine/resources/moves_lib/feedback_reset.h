#pragma once
#include "common.h"

 
inline void finish_drop_feedback(BattleContext* c, int side, bool landed) {
    if (!landed || !c->is_immune(side, ImmunityType::STAT_DROP_LOCK, c->currentState)) {
        g_core->clear_stat_drops(c, side);
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int level = c->ability_levels[side][i];
        if (level < 0) g_core->stat_change(c, side, i, -level);
    }
}
