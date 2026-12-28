#ifndef SERVER_BATTLE_INIT_H
#define SERVER_BATTLE_INIT_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <array>
#include <string>

#include <entities/pet_factory.h>

namespace server {

 
bool decode_lineup_json(const std::string& text, BattleCreateRequest& out, std::string& err);

 
bool decode_party_json(const std::string& text, std::array<BattlePetMessage, 6>& out,
                       std::string& err);

}   

#endif   
