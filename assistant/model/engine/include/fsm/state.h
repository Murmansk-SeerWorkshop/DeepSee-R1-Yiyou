#ifndef FSM_STATE_H
#define FSM_STATE_H

 
 
 

#include <cstdint>
#include <initializer_list>

enum class State {
 
GAME_START = -1,                         
OPERATION_ENTER_EXIT_STAGE,         
OPERATION_CHOOSE_SKILL_MEDICAMENT,  
OPERATION_PROTECTION_MECHANISM_1,   
OPERATION_ENTER_STAGE,              

 
BATTLE_ROUND_START,                         
BATTLE_FIRST_MOVE_RIGHT,                    
BATTLE_FIRST_ACTION_START,                  
BATTLE_FIRST_BEFORE_SKILL_HIT,              
BATTLE_FIRST_ON_SKILL_HIT,                  
BATTLE_FIRST_SKILL_EFFECT,                  
BATTLE_FIRST_ATTACK_DAMAGE,                 
BATTLE_FIRST_AFTER_ACTION,                  
BATTLE_FIRST_ACTION_END,                    
BATTLE_FIRST_AFTER_ACTION_END,              
BATTLE_FIRST_EXTRA_ACTION,                  
BATTLE_FIRST_MOVER_DEATH,                   
BATTLE_SECOND_ACTION_START,                 
BATTLE_SECOND_BEFORE_SKILL_HIT,             
BATTLE_SECOND_ON_SKILL_HIT,                 
BATTLE_SECOND_SKILL_EFFECT,                 
BATTLE_SECOND_ATTACK_DAMAGE,                
BATTLE_SECOND_AFTER_ACTION,                 
BATTLE_SECOND_ACTION_END,                   
BATTLE_SECOND_AFTER_ACTION_END,             
BATTLE_SECOND_EXTRA_ACTION,                 
BATTLE_ROUND_END,                           
BATTLE_SECOND_MOVER_DEATH,                  
BATTLE_OLD_ROUND_END_1,                     
BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS,     
BATTLE_ROUND_REDUCTION_NEW_ROUND_END,       
BATTLE_OLD_ROUND_END_2,                     
BATTLE_DEATH_TIMING,                        
BATTLE_DEFEAT_STATUS,                       
BATTLE_OPPONENT_DEFEAT_STATUS,              
BATTLE_NEW_DEFEAT_MECHANISM,                
OPERATION_PROTECTION_MECHANISM_2,           
BATTLE_AFTER_DEFEATED,                      
CHOOSE_AFTER_DEATH,                         
BATTLE_AFTER_DEFEATING_OPPONENT,            
BATTLE_ROUND_COMPLETION,                    
FINISHED                                    
};

 
 
 
 
 
 
 
 
inline uint64_t state_coverage_bit(State s) {
    return 1ULL << (static_cast<int>(s) + 1);
}
inline uint64_t coverage_all() {
    return ~0ULL;   
}
inline uint64_t coverage_union(std::initializer_list<State> states) {
    uint64_t mask = 0;
    for (State s : states) {
        mask |= state_coverage_bit(s);
    }
    return mask;
}

inline const char* state_name_cn(State state) {
    switch (state) {
        case State::GAME_START: return "游戏开始时";
        case State::OPERATION_ENTER_EXIT_STAGE: return "出战时/下场时";
        case State::OPERATION_CHOOSE_SKILL_MEDICAMENT: return "选择技能/药剂";
        case State::OPERATION_PROTECTION_MECHANISM_1: return "保护机制1";
        case State::OPERATION_ENTER_STAGE: return "登场时";
        case State::BATTLE_ROUND_START: return "回合开始时";
        case State::BATTLE_FIRST_MOVE_RIGHT: return "双方先手权结算";
        case State::BATTLE_FIRST_ACTION_START: return "先手方行动开始时";
        case State::BATTLE_FIRST_BEFORE_SKILL_HIT: return "先手方技能命中前";
        case State::BATTLE_FIRST_ON_SKILL_HIT: return "先手方技能命中时";
        case State::BATTLE_FIRST_SKILL_EFFECT: return "先手方技能效果结算";
        case State::BATTLE_FIRST_ATTACK_DAMAGE: return "先手方攻击伤害结算";
        case State::BATTLE_FIRST_AFTER_ACTION: return "先手方行动后";
        case State::BATTLE_FIRST_ACTION_END: return "先手方行动结束时";
        case State::BATTLE_FIRST_AFTER_ACTION_END: return "先手方行动结束后";
        case State::BATTLE_FIRST_EXTRA_ACTION: return "先手方额外行动";
        case State::BATTLE_FIRST_MOVER_DEATH: return "先手方死亡结算";
        case State::BATTLE_SECOND_ACTION_START: return "后手方行动开始时";
        case State::BATTLE_SECOND_BEFORE_SKILL_HIT: return "后手方技能命中前";
        case State::BATTLE_SECOND_ON_SKILL_HIT: return "后手方技能命中时";
        case State::BATTLE_SECOND_SKILL_EFFECT: return "后手方技能效果结算";
        case State::BATTLE_SECOND_ATTACK_DAMAGE: return "后手方攻击伤害结算";
        case State::BATTLE_SECOND_AFTER_ACTION: return "后手方行动后";
        case State::BATTLE_SECOND_ACTION_END: return "后手方行动结束时";
        case State::BATTLE_SECOND_AFTER_ACTION_END: return "后手方行动结束后";
        case State::BATTLE_SECOND_EXTRA_ACTION: return "后手方额外行动";
        case State::BATTLE_ROUND_END: return "回合结束时";
        case State::BATTLE_SECOND_MOVER_DEATH: return "后手方死亡结算";
        case State::BATTLE_OLD_ROUND_END_1: return "旧版回合结束后1";
        case State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS: return "回合扣减点";
        case State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END: return "新版回合结束后";
        case State::BATTLE_OLD_ROUND_END_2: return "旧版回合结束后2";
        case State::BATTLE_DEATH_TIMING: return "死亡时点";
        case State::BATTLE_DEFEAT_STATUS: return "新版未被击败/被击败时";
        case State::BATTLE_OPPONENT_DEFEAT_STATUS: return "新版未击败对手/击败对手时";
        case State::BATTLE_NEW_DEFEAT_MECHANISM: return "新版保护机制";
        case State::OPERATION_PROTECTION_MECHANISM_2: return "保护机制2";
        case State::BATTLE_AFTER_DEFEATED: return "被击败后";
        case State::CHOOSE_AFTER_DEATH: return "死后选择";
        case State::BATTLE_AFTER_DEFEATING_OPPONENT: return "击败对手后";
        case State::BATTLE_ROUND_COMPLETION: return "回合完成";
        case State::FINISHED: return "战斗结束";
        default: return "未知状态";
    }
}

#endif  
