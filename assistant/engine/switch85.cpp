 
 
 
#include "src/fsm/battleFsm.cpp"

void observed_switch(BattleContext& c,int side,int slot,bool death){
    perform_switch(&c,side,slot,death?SwitchCause::DEATH:SwitchCause::ACTIVE);
    c.event_center_.drain(&c,c.roundCount);
}
