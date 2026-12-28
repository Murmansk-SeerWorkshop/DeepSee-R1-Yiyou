#ifndef FSM_BATTLE_MUTATE_H
#define FSM_BATTLE_MUTATE_H

#include <string>

#include <fsm/battleContext.h>

 
 
 
 
 
 
 
 
 
 
 
 
 
namespace battle_mutate {

struct Outcome {
    bool ok = false;
    std::string note;    
    std::string err;     
};

 
 
Outcome set_hp(BattleContext& ctx, int side, int slot, int value);

 
Outcome set_pp(BattleContext& ctx, int side, int slot, int skill, int value);

 
Outcome set_level(BattleContext& ctx, int side, int stat, int value);

 
 
Outcome apply_anomaly(BattleContext& ctx, int side, int id, int rounds);

 
Outcome cure_anomaly(BattleContext& ctx, int side, int id);

 
 
Outcome attach_mark(BattleContext& ctx, int src_side, int dst_side);

 
Outcome clear_marks(BattleContext& ctx, int side);

}   

#endif   
