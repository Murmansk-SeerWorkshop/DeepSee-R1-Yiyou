// Reuse the pinned FSM's own TU-local switch path. When the simulation has
// already completed a round, submitting a second end-of-round would tick all
// durations and run all end effects twice. Only process the observed switch.
#include "src/fsm/battleFsm.cpp"

void observed_switch(BattleContext& c,int side,int slot,bool death){
    perform_switch(&c,side,slot,death?SwitchCause::DEATH:SwitchCause::ACTIVE);
    c.event_center_.drain(&c,c.roundCount);
}
