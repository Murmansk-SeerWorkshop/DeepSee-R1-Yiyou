#ifndef PET_FACTORY_H
#define PET_FACTORY_H

#include <array>
#include <string>
#include <utility>
#include <vector>

#include <db/official_data_repository.h>
#include <entities/common_trait.h>
#include <entities/effect_param.h>
#include <entities/elf-pet.h>
#include <entities/seer-robot.h>

 
 
struct ResistConfig {
    bool enabled = false;
     
    std::array<int, 3> damage{};
     
    std::array<std::pair<int, int>, 3> control{};
    std::array<std::pair<int, int>, 3> uncontrol{};
    int complete_immunity = 0;    
};

 
 
 
struct CultivateConfig {
    bool cultivate = false;
    std::array<int, 6> ev{};              
    int nature_id = -1;                   
    std::array<int, 3> inscriptions{};    
    bool hp_cap20 = true;                 
    bool guild_boost = true;              
    bool annual_bonus = false;            
    int title_id = 0;                     
                                          
    ResistConfig resist;                  
};

struct BattlePetMessage {
    int pet_id = 0;
    std::array<int, 5> chosen_skills_id{};
    std::array<int, 6> numerical_base{};
    int common_trait_id = 0;   
     
     
     
    bool oracle_on = false;
     
     
     
    std::vector<EffectParamOverride> effect_params;
     
     
     
    DisabledEffects disabled_effects;
     
     
     
    CultivateConfig cultivate_cfg;
     
     
     
     
    bool trust_bar = false;
};

struct BattleCreateRequest {
    std::array<BattlePetMessage, 6> side1{};
    std::array<BattlePetMessage, 6> side2{};
     
     
    std::array<std::vector<int>, 2> equip_item_ids{};
     
     
     
    std::array<std::vector<int>, 2> standby_pet_ids{};
     
     
    bool boss_challenge = false;
     
     
    bool pvp_battle = false;
     
     
    std::array<MedicineStock, 2> medicines{};
};

BattleCreateRequest decode_battle_create_request(const std::vector<char>& payload);

class PetFactory {
public:
    static bool initialize_runtime_data(const std::string& db_path = official_data::kDefaultOfficialDatabasePath);
    static ElfPet create_pet(const BattlePetMessage& message);
     
     
    static ElfPet create_empty_pet();

     
     
     
     
     
    static bool pet_is_spirit_king(int pet_id);         
    static bool pet_has_hp_consume_kit(int pet_id);     

private:
    static std::array<Skills, 5> create_skills_for_pet(
        const official_data::MonsterRecord& monster,
        const std::array<int, 5>& chosen_skill_ids,
        bool oracle_on,
        const std::vector<EffectParamOverride>& effect_params = {},
        const DisabledEffects& disabled = {},
        bool trust_bar = false
    );
    static SoulMark create_soul_mark_for_pet(const official_data::MonsterRecord& monster,
                                             bool oracle_on,
                                             const DisabledEffects& disabled = {});
    static CommonTrait create_common_trait_for_pet(int common_trait_id);
     
     
     
    static numerical_properties create_numerical_base(
        const official_data::MonsterRecord& monster,
        const std::array<int, 6>& requested_base,
        const CultivateConfig& cultivate = {}
    );
     
     
    static void apply_resist_config(ElfPet& pet, const ResistConfig& resist);
};

class SeerRobotFactory {
public:
     
     
    static SeerRobot create_robot(
        const std::array<BattlePetMessage, 6>& party,
        const MedicineStock& medicines = {},
        const std::vector<int>& equip_item_ids = {}
    );
};

#endif  
