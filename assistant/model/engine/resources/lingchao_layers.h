#ifndef LINGCHAO_LAYERS_H
#define LINGCHAO_LAYERS_H

 
 
 
 
 
 
 
 
 
 
 
 
 

#include <any>
#include <map>

#include <fsm/battleContext.h>

 
 
constexpr int kLingchaoMingqiKey = 990459921;    
constexpr int kLingchaoHunluoKey = 990459922;    
constexpr int kLingchaoLayerSum = 4;             

 
inline int lingchao_layers(BattleContext* ctx, int side, int slot, int which_key) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return 0;
    }
    auto& storage = ctx->seerRobot[side].elfPets[slot].soulmark_storage;
    auto it = storage.find(which_key);
    return it == storage.end() ? 0 : std::any_cast<int>(it->second);
}

 
inline void lingchao_set_layers(BattleContext* ctx, int side, int slot, int mingqi, int hunluo) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return;
    }
    auto& storage = ctx->seerRobot[side].elfPets[slot].soulmark_storage;
    storage[kLingchaoMingqiKey] = mingqi;
    storage[kLingchaoHunluoKey] = hunluo;
}

 
inline int lingchao_find_slot(const BattleContext* ctx, int side, int mark_id) {
    if (!ctx || side < 0 || side > 1) {
        return -1;
    }
    for (int slot = 0; slot < 6; ++slot) {
        const ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
        if (!ctx->is_vanished(side, slot) && pet.soulMark.id == mark_id) {
            return slot;
        }
    }
    return -1;
}

#endif   
