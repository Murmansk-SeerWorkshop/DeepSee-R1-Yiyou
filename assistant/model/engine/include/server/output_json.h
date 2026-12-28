#ifndef SERVER_OUTPUT_JSON_H
#define SERVER_OUTPUT_JSON_H

 
 
 
 
 
 
 
 
 

#include <server/legal_actions.h>

#include <string>
#include <vector>

class BattleContext;
struct StateSample;

namespace server {

 
std::string json_escape(const std::string& in);

 
const char* event_type_name(int event_type);

 
std::string tape_to_json(int match_id, const std::vector<StateSample>& samples);

 
std::string legal_actions_to_json(const LegalActions& legal);

 
 
std::string input_required_to_json(int match_id, BattleContext& ctx, int player,
                                   const std::string& snapshot_json);

 
std::string room_info_to_json(int match_id, int seat, int seat_count, bool solo);

 
 
 
 
std::string battle_over_to_json(int match_id, BattleContext& ctx, const std::string& snapshot_json,
                                const std::string& reason);

 
 
 
 
 
 
 
 
 
 

struct RegistryDump {
    std::string json;       
    std::size_t moves = 0;
    std::size_t soul = 0;
    std::size_t suit = 0;
};

 
RegistryDump build_registry_dump();

 
 
std::string version_fingerprint_json();

}   

#endif   
