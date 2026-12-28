#ifndef SEER_ROBOT_H
#define SEER_ROBOT_H

#include <array>
#include <map>
#include <utility>
#include <vector>
#include <entities/elf-pet.h>

class BattleContext;

 
 
 
 
 
 
using MedicineStock = std::map<int, int>;

class SeerRobot
{
    public:
    SeerRobot(std::array<ElfPet, 6> elfPets_, MedicineStock medicines_ = {})
     :elfPets(elfPets_), medicines(std::move(medicines_)) {}
    ~SeerRobot() = default;
     
     
    bool use_medicine(BattleContext* ctx, int robot_id, int item_id);
    std::array<ElfPet, 6> elfPets;
    MedicineStock medicines;
     
     
     
     
    std::vector<int> equip_item_ids;
    int allive() const {
        int alive = 0;
        for (const auto &pet : elfPets) {
            if (pet.hp > 0)
                ++alive;
        }
        return alive;
    }
    };

#endif  
