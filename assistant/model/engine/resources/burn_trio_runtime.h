#ifndef BURN_TRIO_RUNTIME_H
#define BURN_TRIO_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <any>
#include <map>

#include <abnormal-system/abnormal-types.h>
#include <abnormal-system/resistance-system.h>
#include <entities/elf-pet.h>
#include <fsm/battleContext.h>

 
constexpr int kXitaoPetId = 4622;
constexpr int kXitaoMarkId = 2217;
constexpr int kZhiyanPetId = 4696;
constexpr int kZhiyanMarkId = 2300;
constexpr int kYanshouPetId = 4875;
constexpr int kYanshouMarkId = 2481;

 
constexpr int kXitaoZhanYiStacksKey = 2217;    
constexpr int kXitaoDestinyGuardKey = 2218;    

 
constexpr int kYanshouShenjuRoundsKey = 4875001;  
constexpr int kYanshouFirstMoverRoundKey = 2482;  
 
 
constexpr int kMiwenDrainBonusKey = 8370;

 
 
constexpr int kXitaoPipelineWiredKey = 462201;
constexpr int kYanshouPipelineWiredKey = 487501;
 
constexpr int kXitaoHealBlockTicketBase = 221700;
 
constexpr int kZhiyanHoodWatcherKey = 469601;
 
constexpr int kZhiyanHoodBreakFiredKey = 469602;

 
constexpr int kZhanYiCap = 20;               
constexpr int kZhanYiDestinyThreshold = 10;  
constexpr int kShenjuMaxRounds = 8;          
constexpr int kElementFire = 3;              

 
inline int xitao_zhanyi_stacks(const ElfPet& pet) {
    auto it = pet.soulmark_storage.find(kXitaoZhanYiStacksKey);
    return it == pet.soulmark_storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void xitao_set_zhanyi_stacks(ElfPet& pet, int stacks) {
    if (stacks < 0) {
        stacks = 0;
    }
    if (stacks > kZhanYiCap) {
        stacks = kZhanYiCap;
    }
    pet.soulmark_storage[kXitaoZhanYiStacksKey] = stacks;
}

inline bool xitao_has_destiny_guard(const ElfPet& pet) {
    auto it = pet.soulmark_storage.find(kXitaoDestinyGuardKey);
    return it != pet.soulmark_storage.end() && std::any_cast<int>(it->second) != 0;
}

inline void xitao_set_destiny_guard(ElfPet& pet) {
    pet.soulmark_storage[kXitaoDestinyGuardKey] = 1;
}

 
 
 
inline void xitao_apply_destiny_guard(ElfPet& pet) {
    ResistanceSystem& res = pet.resistance;
    for (int i = 0; i < kResistanceSlotCount; ++i) {
        const auto ctrl = res.getControlSlot(i);
        if (ctrl.second > 0 && ctrl.second < 100) {
            res.setControlSlot(i, ctrl.first, 100);
        }
        const auto unctrl = res.getUncontrolSlot(i);
        if (unctrl.second > 0 && unctrl.second < 100) {
            res.setUncontrolSlot(i, unctrl.first, 100);
        }
    }
    res.setCompleteImmunity(0);
}

 
inline int miwen_drain_bonus(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kMiwenDrainBonusKey);
    return it == pet.on_stage_storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void miwen_set_drain_bonus(ElfPet& pet, int bonus) {
    pet.on_stage_storage[kMiwenDrainBonusKey] = bonus;
}

 
 
 
 
constexpr int kMiwenImmuneRemainKey = 205902;

inline int miwen_immune_remain(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kMiwenImmuneRemainKey);
    return it == pet.on_stage_storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void miwen_set_immune_remain(ElfPet& pet, int remain) {
    pet.on_stage_storage[kMiwenImmuneRemainKey] = remain;
}

 
inline int yanshou_shenju_rounds(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kYanshouShenjuRoundsKey);
    return it == pet.on_stage_storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void yanshou_set_shenju_rounds(ElfPet& pet, int rounds) {
    if (rounds < 0) {
        rounds = 0;
    }
    if (rounds > kShenjuMaxRounds) {
        rounds = kShenjuMaxRounds;
    }
    pet.on_stage_storage[kYanshouShenjuRoundsKey] = rounds;
}

 
inline void yanshou_gain_shenju(ElfPet& pet, int base_rounds) {
    const int cur = yanshou_shenju_rounds(pet);
    yanshou_set_shenju_rounds(pet, cur > 0 ? cur + base_rounds : base_rounds);
}

inline int yanshou_first_mover_round(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kYanshouFirstMoverRoundKey);
    return it == pet.on_stage_storage.end() ? -1 : std::any_cast<int>(it->second);
}

inline void yanshou_set_first_mover_round(ElfPet& pet, int round) {
    pet.on_stage_storage[kYanshouFirstMoverRoundKey] = round;
}

#endif   
