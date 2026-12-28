#ifndef FSM_STATE_SNAPSHOT_H
#define FSM_STATE_SNAPSHOT_H

#include <string_view>

class BattleContext;

namespace fsm {

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
bool snapshot_enabled() noexcept;
void snapshot_record(const BattleContext& ctx, std::string_view phase);

}   

#endif  
