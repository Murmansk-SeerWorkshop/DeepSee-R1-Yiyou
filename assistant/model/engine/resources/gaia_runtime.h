#ifndef GAIA_RUNTIME_H
#define GAIA_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include <any>

#include <entities/elf-pet.h>

 
constexpr int kGaiaInterceptorGuardKey = 3056;

 
constexpr int kGaiaOnStageActedKey = 3057;

 
 
 
 
constexpr int kGaiaPubReflectBase = 3056100;
 
constexpr int kGaiaResolvingKey = 3056200;

 
constexpr int kGaiaPetId = 3056;
 
 
 
constexpr int kGaiaMarkId = 736;

inline int gaia_interceptor_guard(const ElfPet& pet) {
    auto it = pet.soulmark_storage.find(kGaiaInterceptorGuardKey);
    return it == pet.soulmark_storage.end() ? 0 : std::any_cast<int>(it->second);
}

inline void gaia_set_interceptor_guard(ElfPet& pet, int id) {
    pet.soulmark_storage[kGaiaInterceptorGuardKey] = id;
}

inline bool gaia_has_acted_on_stage(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kGaiaOnStageActedKey);
    return it != pet.on_stage_storage.end() && std::any_cast<int>(it->second) != 0;
}

inline void gaia_set_acted_on_stage(ElfPet& pet) {
    pet.on_stage_storage[kGaiaOnStageActedKey] = 1;
}

#endif   
