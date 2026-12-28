 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

struct StatMove {
    int target_offset;    
    int slot;             
    int delta;            
};

struct MonsterMoves {
    int monster_id;
    StatMove moves[2];
};

constexpr MonsterMoves kTable[] = {
    {2815, {{0, 1, +1}, {0, 4, +1}}},    
    {2823, {{0, 2, +1}, {0, 3, +1}}},    
    {2914, {{0, 0, +1}, {0, 4, +1}}},    
    {3064, {{0, 2, +2}, {0, 3, +2}}},    
    {3113, {{1, 4, -1}, {1, 5, -1}}},    
};

 

EffectResult k196_390_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 390)) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, 390);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const int monster_id = ctx->seerRobot[owner].elfPets[slot].soulMark.monster_id;
    for (const auto& entry : kTable) {
        if (entry.monster_id != monster_id) {
            continue;
        }
        for (const auto& move : entry.moves) {
            if (move.delta == 0) {
                continue;
            }
            if (move.delta > 0) {
                g_core->stat_change(ctx, owner, move.slot, move.delta);
            } else {
                g_core->stat_drop(ctx, ctx->opponent(owner), move.slot, -move.delta, owner);
            }
        }
        break;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(390, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &k196_390_round_start)});
