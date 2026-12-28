 
#include "common.h"
#include "ade_d43d5761_dragons.h"
SOUL_PROGRAM(2447, {
    SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,&dragons09::deploy,true,false,SoulScope::ROSTER),
    SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,&dragons09::enter),
    SoulMarkNodeRef(State::BATTLE_ROUND_START,&dragons09::snapshot,false,false,SoulScope::ROSTER),
    SoulMarkNodeRef(State::BATTLE_ROUND_START,&dragons09::start),
    SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2,&dragons09::end)});
