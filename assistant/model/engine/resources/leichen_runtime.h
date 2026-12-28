#ifndef LEICHEN_RUNTIME_H
#define LEICHEN_RUNTIME_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <any>
#include <map>
#include <string>

 
constexpr int kLeiChenStateKey = 4440;        
constexpr int kLeiChenAwakenEndKey = 4441;    
constexpr int kLeiChenFlagsKey = 4442;        

 
constexpr int kChenLvBase = 4443000;          
constexpr int k2289FloorArmBase = 1022891000;   
 
constexpr int k2576WinBase = 1025761000;       
constexpr int k2576ArmBase = 1025761100;       
constexpr int k2591BoostArmBase = 1025911000;  
constexpr int kLeiYiCapArmKey = 4444;          
 
 
 
 

 
constexpr int k2289AuditBase = 1022890000;
constexpr int k2290AuditBase = 1022900000;
constexpr int k2376AuditBase = 1023760000;

 
 
constexpr int kLeiChenSlotCount = 4;          

 
 
constexpr int kZhenAwakenOrders[4][4] = {
    {0, 3, 1, 2},    
    {2, 1, 3, 0},    
    {3, 2, 0, 1},    
    {1, 0, 2, 3},    
};

 
 
inline int leichen_int_or(const std::any& a, int fallback = 0) {
    if (const int* p = std::any_cast<int>(&a)) {
        return *p;
    }
    return fallback;
}
inline int leichen_state_of(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kLeiChenStateKey);
    return it == pet.on_stage_storage.end() ? 0 : leichen_int_or(it->second);
}
inline void leichen_set_state(ElfPet& pet, int state) {
    pet.on_stage_storage[kLeiChenStateKey] = state;
}
inline int leichen_awaken_end_of(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kLeiChenAwakenEndKey);
    return it == pet.on_stage_storage.end() ? 0 : leichen_int_or(it->second);
}
inline void leichen_set_awaken_end(ElfPet& pet, int end_round) {
    pet.on_stage_storage[kLeiChenAwakenEndKey] = end_round;
}
inline int leichen_flags_of(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kLeiChenFlagsKey);
    return it == pet.on_stage_storage.end() ? 0 : leichen_int_or(it->second);
}
inline void leichen_set_flags(ElfPet& pet, int flags) {
    pet.on_stage_storage[kLeiChenFlagsKey] = flags;
}

 
inline int leichen_bitmap(int state) { return state & 0x0F; }
inline int leichen_seq_len(int state) {
    int n = 0;
    for (int b = leichen_bitmap(state); b; b &= b - 1) {
        ++n;
    }
    return n;
}
inline int leichen_seq_slot(int state, int i) {
    return (state >> (8 + 2 * i)) & 0x03;
}
 
inline int leichen_light_slot(int state, int slot) {
    const int len = leichen_seq_len(state);
    const int bitmap = leichen_bitmap(state) | (1 << slot);
    int seq = state & 0xFF00;    
    seq |= (slot & 0x03) << (8 + 2 * len);
    return bitmap | seq;
}

 
inline constexpr int kLeiChenResetState = 0;

 
 
inline int leichen_pop_last(ElfPet& pet) {
    const int state = leichen_state_of(pet);
    const int len = leichen_seq_len(state);
    if (len <= 0) {
        return -1;
    }
    const int slot = leichen_seq_slot(state, len - 1);
    int bitmap = leichen_bitmap(state) & ~(1 << slot);
    int seq = state & 0xFF00;
    seq &= ~(0x03 << (8 + 2 * (len - 1)));    
    pet.on_stage_storage[kLeiChenStateKey] = bitmap | seq;
    return slot;
}

 
inline bool leichen_awaken_active(const ElfPet& pet, int round_count) {
    const int end_round = leichen_awaken_end_of(pet);
    return end_round > 0 && round_count <= end_round;
}

 
inline int chenlv_of(const std::map<int, std::any>& storage, int side) {
    auto it = storage.find(kChenLvBase + side);
    return it == storage.end() ? 0 : leichen_int_or(it->second);
}
inline void chenlv_set(std::map<int, std::any>& storage, int side, int value) {
    storage[kChenLvBase + side] = value < 0 ? 0 : (value > 4 ? 4 : value);
}

 
 
inline bool leichen_named_lei(const std::string& name) {
    return name.size() >= 3
        && static_cast<unsigned char>(name[0]) == 0xE9
        && static_cast<unsigned char>(name[1]) == 0x9B
        && static_cast<unsigned char>(name[2]) == 0xB7;
}

 
enum class LeiNames { No, Unknown, Yes };
constexpr int kPublicLeiParalysis = 992548015;   
constexpr int kPublicLeiLit = 992548016;  
inline LeiNames leichen_names(const ElfPet& pet) {
    bool missing=false;
    for (const auto& skill:pet.skills) {
        if (skill.id<=0 || skill.name.empty()) missing=true;
        else if (!leichen_named_lei(skill.name)) return LeiNames::No;
    }
    return missing ? LeiNames::Unknown : LeiNames::Yes;
}
inline bool leichen_all_named_lei(const ElfPet& pet) {
    const auto names=leichen_names(pet);
    if (names!=LeiNames::Unknown) return names==LeiNames::Yes;
    return pet.soulmark_storage.contains(kPublicLeiParalysis);
}

 
 
 
inline int leichen_lit_count(const ElfPet& pet,
                             const std::map<int, std::any>& storage, int side) {
    const int chenlv = chenlv_of(storage, side);
     
     
    if (pet.id == 4946 && leichen_awaken_end_of(pet) > 0) {
        const auto proof = pet.on_stage_storage.find(kPublicLeiLit);
        if (proof != pet.on_stage_storage.end())
            return leichen_int_or(proof->second) + (chenlv > 4 ? 4 : chenlv);
    }
    return leichen_seq_len(leichen_state_of(pet)) + (chenlv > 4 ? 4 : chenlv);
}

#endif   
