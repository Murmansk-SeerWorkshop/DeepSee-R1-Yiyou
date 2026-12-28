#ifndef SERVER_LEGAL_ACTIONS_H
#define SERVER_LEGAL_ACTIONS_H

 
 
 
 
 
 
 
 
 
 

#include <string>
#include <vector>

class BattleContext;

namespace server {

struct LegalSkill {
    int index = -1;
    int id = -1;
    std::string name;
    int pp = 0;
    int max_pp = 0;
    bool usable = false;
    std::string reason;   
};

struct LegalPet {
    int slot = -1;
    int id = -1;
    std::string name;
    int hp = 0;
    int max_hp = 0;
    bool on_stage = false;
    bool usable = false;
    std::string reason;   
};

struct LegalMedicine {
    int index = -1;      
    int item_id = -1;    
    std::string name;    
    int count = 0;
    bool usable = false;
};

struct LegalActions {
     
    bool can_act = false;
    std::string reason;

     
     
     
    bool prospective = false;

     
     
    bool must_choose_pet = false;

     
     
     
    bool can_skip = true;

     
     
     
     
     
    bool expel_locked = false;

    std::vector<LegalSkill> skills;
    std::vector<LegalPet> pets;
    std::vector<LegalMedicine> medicines;
};

 
 
bool player_must_switch_pet(const BattleContext& ctx, int player);

 
 
 
bool has_any_legal_action(const LegalActions& legal);

 
LegalActions compute_legal_actions(const BattleContext& ctx, int player);

}   

#endif   
