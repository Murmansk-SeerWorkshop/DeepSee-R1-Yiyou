#ifndef ELF_PET_H
#define ELF_PET_H

#include <any>
#include <array>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include <entities/common_trait.h>
#include <entities/elemental-attributes.h>
#include <entities/mark.h>
#include <abnormal-system/resistance-system.h>
#include <entities/numerical-properties.h>
#include <entities/shield_bank.h>
#include <entities/skills.h>
#include <entities/soul_mark.h>

enum class Gender {
    MALE = 0,
    FEMALE = 1,
    NONE = 2
};

 
 
 
 
 
 
struct DamageResist {
    int crit_pct = 0;       
    int fixed_pct = 0;      
    int percent_pct = 0;    
};

class ElfPet {
public:
    ElfPet() = delete;

    ElfPet(int id,
           std::string name,
           std::array<int, 2> elemental_attributes,
           int soul_seal,
           Gender gender,
           SoulMark soul_mark,
           CommonTrait common_trait,
           numerical_properties numerical_base,
           int initial_hp,
           int shield,
           int cover,
           bool is_locked,
           std::array<Skills, 5> skills)
        : elementalAttributes(std::move(elemental_attributes))
        , soulSeal(soul_seal)
        , gender(gender)
        , soulMark(std::move(soul_mark))
        , commonTrait(std::move(common_trait))
        , numericalBase(numerical_base)
        , numericalProperties(numerical_base)
        , hp(numericalProperties[NumericalPropertyIndex::HP])
        , speed_priority(0)
        , shield(shield)
        , cover(cover)
        , is_locked(is_locked)
        , skills(std::move(skills))
        , id(id)
        , name(std::move(name)) {
        hp = initial_hp;
    }

    ElfPet(const ElfPet& other)
        : elementalAttributes(other.elementalAttributes)
        , soulSeal(other.soulSeal)
        , gender(other.gender)
        , soulMark(other.soulMark)
        , commonTrait(other.commonTrait)
        , resistance(other.resistance)
        , damage_resist(other.damage_resist)
        , numericalBase(other.numericalBase)
        , numericalProperties(other.numericalProperties)
        , hp(numericalProperties[NumericalPropertyIndex::HP])
        , speed_priority(other.speed_priority)
        , shield(other.shield)
        , cover(other.cover)
        , shield_bank_(other.shield_bank_)
        , hood_bank_(other.hood_bank_)
        , is_spirit_king(other.is_spirit_king)
        , has_hp_consume_kit(other.has_hp_consume_kit)
        , damage_suppress_mask(other.damage_suppress_mask)
        , is_locked(other.is_locked)
        , skills(other.skills)
        , marks(other.marks)
        , soulmark_storage(other.soulmark_storage)
        , on_stage_storage(other.on_stage_storage)
        , id(other.id)
        , name(other.name) {}

     
    ElfPet(ElfPet&& other)
        : elementalAttributes(std::move(other.elementalAttributes))
        , soulSeal(other.soulSeal)
        , gender(other.gender)
        , soulMark(std::move(other.soulMark))
        , commonTrait(std::move(other.commonTrait))
        , resistance(std::move(other.resistance))
        , damage_resist(std::move(other.damage_resist))
        , numericalBase(other.numericalBase)
        , numericalProperties(other.numericalProperties)
        , hp(numericalProperties[NumericalPropertyIndex::HP])
        , speed_priority(other.speed_priority)
        , shield(other.shield)
        , cover(other.cover)
        , shield_bank_(other.shield_bank_)
        , hood_bank_(other.hood_bank_)
        , is_spirit_king(other.is_spirit_king)
        , has_hp_consume_kit(other.has_hp_consume_kit)
        , damage_suppress_mask(other.damage_suppress_mask)
        , is_locked(other.is_locked)
        , skills(std::move(other.skills))
        , marks(std::move(other.marks))
        , soulmark_storage(std::move(other.soulmark_storage))
        , on_stage_storage(std::move(other.on_stage_storage))
        , id(other.id)
        , name(std::move(other.name)) {}

    ElfPet& operator=(const ElfPet& other) {
        if (this == &other) {
            return *this;
        }
        elementalAttributes = other.elementalAttributes;
        soulSeal = other.soulSeal;
        gender = other.gender;
        soulMark = other.soulMark;
        commonTrait = other.commonTrait;
        numericalBase = other.numericalBase;
        numericalProperties = other.numericalProperties;
        speed_priority = other.speed_priority;
        shield = other.shield;
        cover = other.cover;
        shield_bank_ = other.shield_bank_;
        hood_bank_ = other.hood_bank_;
        is_spirit_king = other.is_spirit_king;
        has_hp_consume_kit = other.has_hp_consume_kit;
        damage_suppress_mask = other.damage_suppress_mask;
        is_locked = other.is_locked;
        skills = other.skills;
        marks = other.marks;
        soulmark_storage = other.soulmark_storage;
        on_stage_storage = other.on_stage_storage;
        resistance = other.resistance;
        damage_resist = other.damage_resist;
        id = other.id;
        name = other.name;
        return *this;
    }

    ElfPet& operator=(ElfPet&& other) {
        if (this == &other) {
            return *this;
        }
        elementalAttributes = std::move(other.elementalAttributes);
        soulSeal = other.soulSeal;
        gender = other.gender;
        soulMark = std::move(other.soulMark);
        commonTrait = std::move(other.commonTrait);
        numericalBase = other.numericalBase;
        numericalProperties = other.numericalProperties;
        speed_priority = other.speed_priority;
        shield = other.shield;
        cover = other.cover;
        shield_bank_ = other.shield_bank_;
        hood_bank_ = other.hood_bank_;
        is_spirit_king = other.is_spirit_king;
        has_hp_consume_kit = other.has_hp_consume_kit;
        damage_suppress_mask = other.damage_suppress_mask;
        is_locked = other.is_locked;
        skills = std::move(other.skills);
        marks = std::move(other.marks);
        soulmark_storage = std::move(other.soulmark_storage);
        on_stage_storage = std::move(other.on_stage_storage);
        resistance = std::move(other.resistance);
        damage_resist = std::move(other.damage_resist);
        id = other.id;
        name = std::move(other.name);
        return *this;
    }

    ~ElfPet() = default;

    std::array<int, 2> elementalAttributes{};
    int soulSeal = 0;
    Gender gender = Gender::NONE;
    SoulMark soulMark;
    CommonTrait commonTrait;
    ResistanceSystem resistance;   
    DamageResist damage_resist;    
    numerical_properties numericalBase, numericalProperties;
    int& hp = numericalProperties[NumericalPropertyIndex::HP];
     
     
     
    int speed_priority = 0;
    int shield = 0;       
    int cover = 0;
    ShieldBank shield_bank_;   
    ShieldBank hood_bank_;     
     
     
     
     
    bool is_spirit_king = false;
     
    bool has_hp_consume_kit = false;
    int damage_suppress_mask = 0;   
    bool is_locked = false;
    std::array<Skills, 5> skills;
    std::vector<Mark> marks;

     
     
     
     
     
     
     
     
    std::map<int, std::any> soulmark_storage;
    std::map<int, std::any> on_stage_storage;

    int id = -1;
    std::string name;
};

#endif  
