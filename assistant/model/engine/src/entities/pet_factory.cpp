#include <cstdint>
#include <entities/pet_factory.h>

#include <db/type_audit.h>
#include <effects/effect.h>
#include <effects/effect_meta.h>
#include <entities/common_trait.h>
#include <entities/elemental-attributes.h>
#include <entities/soul_mark_manager.h>
#include <entities/suit_manager.h>

#include <algorithm>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace {

constexpr std::size_t kBattlePartySize = 6;
constexpr std::size_t kBattlePetIntCount = 13;   
constexpr std::size_t kBattleCreateRequestIntCount = kBattlePartySize * 2 * kBattlePetIntCount;

std::string build_invalid_skill_message(int pet_id, const std::string& pet_name, int skill_id) {
    std::ostringstream oss;
    oss << "skill " << skill_id << " does not belong to pet "
        << pet_id << " (" << pet_name << ")";
    return oss.str();
}

 
 
 
 
 
Gender map_gender(int raw_gender) {
    switch (raw_gender) {
        case 1: return Gender::MALE;
        case 2: return Gender::FEMALE;
        default: return Gender::NONE;
    }
}

}  

BattleCreateRequest decode_battle_create_request(const std::vector<char>& payload) {
    const std::size_t base_bytes = kBattleCreateRequestIntCount * sizeof(int);
     
     
     
    if (payload.size() != base_bytes &&
        payload.size() < base_bytes + 2 * sizeof(int)) {
        throw std::runtime_error(
            "invalid battle create payload size: expected " +
            std::to_string(base_bytes) +
            " bytes (or with equipment tail), got " + std::to_string(payload.size())
        );
    }

     
    auto be32_to_host = [](uint32_t v) {
        return ((v & 0xFFu) << 24) | ((v & 0xFF00u) << 8) | ((v >> 8) & 0xFF00u) | ((v >> 24) & 0xFFu);
    };
    auto read_int = [&](std::size_t offset) {
        uint32_t raw = 0;
        std::memcpy(&raw, payload.data() + offset, sizeof(raw));
        return static_cast<int>(be32_to_host(raw));
    };

    BattleCreateRequest request;
    std::size_t cursor = 0;

    const auto fill_pet = [&](BattlePetMessage& pet) {
        pet.pet_id = read_int(cursor);
        cursor += sizeof(int);
        for (std::size_t i = 0; i < pet.chosen_skills_id.size(); ++i) {
            pet.chosen_skills_id[i] = read_int(cursor);
            cursor += sizeof(int);
        }
        for (std::size_t i = 0; i < pet.numerical_base.size(); ++i) {
            pet.numerical_base[i] = read_int(cursor);
            cursor += sizeof(int);
        }
        pet.common_trait_id = read_int(cursor);
        cursor += sizeof(int);
    };

    for (auto& pet : request.side1) {
        fill_pet(pet);
    }
    for (auto& pet : request.side2) {
        fill_pet(pet);
    }

    if (payload.size() > base_bytes) {
        if ((payload.size() - base_bytes) % sizeof(int) != 0) {
            throw std::runtime_error("invalid battle create equipment tail: unaligned size");
        }
        const auto fill_equip = [&](std::vector<int>& out) {
            if (cursor + sizeof(int) > payload.size()) {
                throw std::runtime_error("invalid battle create equipment tail: truncated count");
            }
            const int count = read_int(cursor);
            cursor += sizeof(int);
            if (count < 0 || cursor + static_cast<std::size_t>(count) * sizeof(int) > payload.size()) {
                throw std::runtime_error("invalid battle create equipment tail: truncated pieces");
            }
            out.reserve(out.size() + static_cast<std::size_t>(count));
            for (int i = 0; i < count; i++) {
                out.push_back(read_int(cursor));
                cursor += sizeof(int);
            }
        };
        fill_equip(request.equip_item_ids[0]);
        fill_equip(request.equip_item_ids[1]);

         
         
         
        if (payload.size() > cursor) {
            if (cursor + sizeof(int) > payload.size()) {
                throw std::runtime_error("invalid battle create oracle tail: truncated count");
            }
            const int count = read_int(cursor);
            cursor += sizeof(int);
            if (count < 0 || cursor + static_cast<std::size_t>(count) * sizeof(int) > payload.size()) {
                throw std::runtime_error("invalid battle create oracle tail: truncated flags");
            }
            if (count < 0 || count > 12) {
                throw std::runtime_error("invalid battle create oracle tail: flag count out of range");
            }
            std::array<BattlePetMessage*, 12> pets{};
            for (std::size_t i = 0; i < request.side1.size(); ++i) {
                pets[i] = &request.side1[i];
                pets[6 + i] = &request.side2[i];
            }
            for (int i = 0; i < count; ++i) {
                pets[static_cast<std::size_t>(i)]->oracle_on = read_int(cursor) != 0;
                cursor += sizeof(int);
            }
        }
         
         
        if (payload.size() > cursor) {
            const auto fill_standby = [&](std::vector<int>& out) {
                if (cursor + sizeof(int) > payload.size()) {
                    throw std::runtime_error("invalid battle create standby tail: truncated count");
                }
                const int n = read_int(cursor);
                cursor += sizeof(int);
                if (n < 0 || n > 6
                    || cursor + static_cast<std::size_t>(n) * sizeof(int) > payload.size()) {
                    throw std::runtime_error("invalid battle create standby tail: bad count");
                }
                for (int i = 0; i < n; ++i) {
                    out.push_back(read_int(cursor));
                    cursor += sizeof(int);
                }
            };
            fill_standby(request.standby_pet_ids[0]);
            fill_standby(request.standby_pet_ids[1]);
        }

         
         
         
         
         
         
         
         
         
         
        if (payload.size() > cursor) {
            constexpr std::size_t kResistInts = 3 + 6 + 6 + 1;
            constexpr std::size_t kCultivateBlockInts = 6 + 1 + 3 + 1 + kResistInts;
            if (cursor + sizeof(int) > payload.size()) {
                throw std::runtime_error("invalid battle create cultivate tail: truncated mask");
            }
            const int mask = read_int(cursor);
            cursor += sizeof(int);
            if (mask < 0 || mask > 0xFFF) {
                throw std::runtime_error("invalid battle create cultivate tail: bad mask");
            }
            std::array<BattlePetMessage*, 12> pets{};
            for (std::size_t i = 0; i < request.side1.size(); ++i) {
                pets[i] = &request.side1[i];
                pets[6 + i] = &request.side2[i];
            }
            const auto read_resist = [&](ResistConfig& resist) {
                resist.enabled = true;
                resist.damage = {read_int(cursor), read_int(cursor + sizeof(int)),
                                 read_int(cursor + 2 * sizeof(int))};
                cursor += 3 * sizeof(int);
                for (int slot = 0; slot < 3; ++slot) {
                    const int c_id = read_int(cursor);
                    const int c_pct = read_int(cursor + sizeof(int));
                    cursor += 2 * sizeof(int);
                    resist.control[static_cast<std::size_t>(slot)] = {c_id, c_pct};
                }
                for (int slot = 0; slot < 3; ++slot) {
                    const int u_id = read_int(cursor);
                    const int u_pct = read_int(cursor + sizeof(int));
                    cursor += 2 * sizeof(int);
                    resist.uncontrol[static_cast<std::size_t>(slot)] = {u_id, u_pct};
                }
                resist.complete_immunity = read_int(cursor);
                cursor += sizeof(int);
            };
            for (int i = 0; i < 12; ++i) {
                if ((mask & (1 << i)) == 0) {
                    continue;
                }
                if (cursor + kCultivateBlockInts * sizeof(int) > payload.size()) {
                    throw std::runtime_error("invalid battle create cultivate tail: truncated block");
                }
                CultivateConfig cfg;    
                for (int s = 0; s < 6; ++s) {
                    cfg.ev[static_cast<std::size_t>(s)] = read_int(cursor);
                    cursor += sizeof(int);
                }
                cfg.nature_id = read_int(cursor);
                cursor += sizeof(int);
                for (int s = 0; s < 3; ++s) {
                    cfg.inscriptions[static_cast<std::size_t>(s)] = read_int(cursor);
                    cursor += sizeof(int);
                }
                const int flags = read_int(cursor);
                cursor += sizeof(int);
                cfg.cultivate = (flags & 0x1) != 0;
                cfg.hp_cap20 = (flags & 0x2) != 0;
                cfg.guild_boost = (flags & 0x4) != 0;
                if ((flags & 0x8) != 0) {
                    read_resist(cfg.resist);
                }
                pets[static_cast<std::size_t>(i)]->cultivate_cfg = cfg;
            }
        }
        if (payload.size() != cursor) {
            throw std::runtime_error(
                "invalid battle create payload trailing bytes: expected " +
                std::to_string(cursor) + " bytes total, got " + std::to_string(payload.size())
            );
        }
    }

    return request;
}

bool PetFactory::initialize_runtime_data(const std::string& db_path) {
    if (!official_data::OfficialDataStore::instance().initialize(db_path)) {
        std::cerr << "Failed to initialize official data store" << std::endl;
        std::cerr << "Error: " << official_data::OfficialDataStore::instance().repository().last_error() << std::endl;
        return false;
    }

     
     
     
    ElementalAttributes().loadElementalAttributes();

     
     
     
    official_data::OfficialDataStore::instance().repository().audit_type_references();

     
     
    if (!EffectMetaCatalog::instance().build()) {
        std::cerr << "Warning: effect meta catalog not built (effect_info empty?)" << std::endl;
    }

     
    EffectFactory::getInstance("resources/moves_lib");
    SoulMarkManager::getInstance("resources/soul_lib");
     
    SuitManager::getInstance("resources/suit_lib");

     
     
     
     
     
     
     
     
    const std::string collision_report = id_collision::audit_now();
    if (!collision_report.empty()) {
        std::cerr << "[WARN] [registry] 效果 id 撞号审计（已备案存量，不阻断启动）：\n"
                  << collision_report << std::endl;
    }

     
     
     
     
     
    const std::string type_audit_report = type_audit::audit_now();
    if (!type_audit_report.empty()) {
        std::cerr << "[WARN] [type_audit] 未知属性引用审计（全部已备案，不阻断启动）：\n"
                  << type_audit_report << std::endl;
    }
    return true;
}

ElfPet PetFactory::create_empty_pet() {
     
    numerical_properties zero{};
    zero[NumericalPropertyIndex::HP] = 0;
    return ElfPet(-1, "空位", {0, 0},  0, Gender::NONE, SoulMark{},
                  CommonTrait{}, zero,  0,  0,  0,
                   false,
                  {Skills{Skills::EmptyPetTag{}}, Skills{Skills::EmptyPetTag{}},
                   Skills{Skills::EmptyPetTag{}}, Skills{Skills::EmptyPetTag{}},
                   Skills{Skills::EmptyPetTag{}}});
}

namespace {

 
const official_data::SoulMarkDisplayRecord& pick_soul_display(
    const official_data::MonsterRecord& monster,
    const std::vector<official_data::SoulMarkDisplayRecord>& displays,
    bool oracle_on) {
    const bool oracle_versions = !monster.oracle_moves.empty() && displays.size() >= 2;
    return oracle_versions && !oracle_on ? displays.front() : displays.back();
}

 
 
 
void apply_awakened_race(const official_data::OfficialDataRepository& repo,
                         official_data::MonsterRecord& monster, bool oracle_on) {
    if (!oracle_on && !monster.oracle_moves.empty()) {
        return;
    }
    const auto displays = repo.load_soul_mark_displays_by_monster(monster.id);
    if (displays.empty()) {
        return;
    }
    const auto race = repo.load_awakened_race(
        monster.id, pick_soul_display(monster, displays, oracle_on).icon_id);
    if (!race) {
        return;
    }
    monster.atk = (*race)[0];
    monster.sp_atk = (*race)[1];
    monster.def = (*race)[2];
    monster.sp_def = (*race)[3];
    monster.spd = (*race)[4];
    monster.hp = (*race)[5];
}

}   

ElfPet PetFactory::create_pet(const BattlePetMessage& message) {
     
    if (message.pet_id < 0) {
        return create_empty_pet();
    }
    auto& store = official_data::OfficialDataStore::instance();
    if (!store.ready() && !store.initialize()) {
        throw std::runtime_error("failed to initialize official data store");
    }

    std::optional<official_data::MonsterRecord> monster = store.repository().load_monster(message.pet_id);
    if (!monster) {
        throw std::runtime_error("failed to load monster with id: " + std::to_string(message.pet_id));
    }
    apply_awakened_race(store.repository(), *monster, message.oracle_on);

    const CultivateConfig& cultivate = message.cultivate_cfg;
    auto soul = create_soul_mark_for_pet(*monster, message.oracle_on, message.disabled_effects);
    auto numerical_base = create_numerical_base(*monster, message.numerical_base, cultivate);
     
    if (cultivate.cultivate && soul.id == 1272) {
        int hp_bonus = cultivate.ev[4] / 4;
        for (int id : cultivate.inscriptions) {
            if (id <= 0) continue;
            const auto mark = store.repository().load_mintmark(id).value();
            hp_bonus += (mark.type == 3 ? mark.stat_max : mark.stat_arg)[4];
        }
        numerical_base[NumericalPropertyIndex::HP] += hp_bonus;
    }
    const int hp = numerical_base[NumericalPropertyIndex::HP];
    const std::array<int, 2> element = {monster->type, monster->secondary_type};

    ElfPet pet = ElfPet(
        monster->id,
        monster->name,
        element,
        monster->soul_mark_id,
        map_gender(monster->gender),
        std::move(soul),
        create_common_trait_for_pet(message.common_trait_id),
        numerical_base,
        hp,
        0,
        0,
        false,
        create_skills_for_pet(*monster, message.chosen_skills_id, message.oracle_on,
                              message.effect_params, message.disabled_effects, message.trust_bar)
    );
     
    apply_resist_config(pet, cultivate.resist);
     
     
    if (store.repository().pet_has_move_effect(monster->id, 760)) {
        pet.is_spirit_king = true;
    }
    if (store.repository().pet_has_move_effect(monster->id, 1551)) {
        pet.has_hp_consume_kit = true;
    }
    return pet;
}

bool PetFactory::pet_is_spirit_king(int pet_id) {
    auto& store = official_data::OfficialDataStore::instance();
    if (!store.ready() || pet_id <= 0) {
        return false;
    }
    return store.repository().pet_has_move_effect(pet_id, 760);
}

bool PetFactory::pet_has_hp_consume_kit(int pet_id) {
    auto& store = official_data::OfficialDataStore::instance();
    if (!store.ready() || pet_id <= 0) {
        return false;
    }
    return store.repository().pet_has_move_effect(pet_id, 1551);
}

std::array<Skills, 5> PetFactory::create_skills_for_pet(
    const official_data::MonsterRecord& monster,
    const std::array<int, 5>& chosen_skill_ids,
    bool oracle_on,
    const std::vector<EffectParamOverride>& effect_params,
    const DisabledEffects& disabled,
    bool trust_bar
) {
     
     
     
     
     
     
     
    official_data::MonsterRecord effective = monster;
    const bool has_oracle = !monster.oracle_moves.empty();

    if (!oracle_on && has_oracle) {
        auto& hidden = effective.hidden_moves;
        hidden.erase(
            std::remove_if(
                hidden.begin(), hidden.end(),
                [&monster](int move_id) { return monster.oracle_moves.contains(move_id); }
            ),
            hidden.end()
        );
         
        auto& learnable = effective.learnable_moves;
        learnable.erase(
            std::remove_if(
                learnable.begin(), learnable.end(),
                [&monster](const official_data::LearnableMoveRecord& move) {
                    return monster.oracle_moves.contains(move.move_id);
                }
            ),
            learnable.end()
        );
    }
    if (oracle_on && has_oracle) {
        for (int move_id : monster.oracle_moves.normal_moves) {
            effective.learnable_moves.push_back({move_id, 0});
        }
        for (int move_id : monster.oracle_moves.fifth_moves) {
            if (std::find(effective.hidden_moves.begin(), effective.hidden_moves.end(), move_id)
                == effective.hidden_moves.end()) {
                effective.hidden_moves.push_back(move_id);
            }
        }
    }

     
     
     
    std::unordered_set<int> learnable_move_ids;
    for (const auto& move : effective.learnable_moves) {
        learnable_move_ids.insert(move.move_id);
    }
    std::unordered_set<int> hidden_move_ids(effective.hidden_moves.begin(),
                                            effective.hidden_moves.end());
     
     
    if (trust_bar) {
        for (const int skill_id : chosen_skill_ids) {
            if (skill_id > 0 && !learnable_move_ids.contains(skill_id)) {
                effective.learnable_moves.push_back({skill_id, 0});
                learnable_move_ids.insert(skill_id);
            }
        }
    }

    std::unordered_set<int> seen_skill_ids;
    for (int slot = 0; slot < 5; ++slot) {
        const int skill_id = chosen_skill_ids[slot];
        if (skill_id <= 0) {
            throw std::runtime_error("invalid chosen skill id: " + std::to_string(skill_id));
        }
        if (!seen_skill_ids.insert(skill_id).second) {
            throw std::runtime_error("duplicate chosen skill id: " + std::to_string(skill_id));
        }
        if (learnable_move_ids.contains(skill_id)) {
            continue;
        }
        if (slot == 4 && hidden_move_ids.contains(skill_id)) {
            continue;
        }
        if (hidden_move_ids.contains(skill_id)) {
            throw std::runtime_error(
                "pet " + std::to_string(monster.id) + " (" + monster.name
                + ") 的第五技能 " + std::to_string(skill_id) + " 只能放在第 5 槽");
        }
        throw std::runtime_error(build_invalid_skill_message(monster.id, monster.name, skill_id));
    }

     
     
    std::array<std::vector<EffectParamOverride>, 5> slot_overrides;
    if (!effect_params.empty()) {
        for (int slot = 0; slot < 5; ++slot) {
            for (const EffectParamOverride& ov : effect_params) {
                if (ov.skill_id == chosen_skill_ids[static_cast<std::size_t>(slot)]) {
                    slot_overrides[static_cast<std::size_t>(slot)].push_back(ov);
                }
            }
        }
    }
     
     
    int fifth = chosen_skill_ids[4];
    if (monster.id == 3488 && fifth == 31391 && seen_skill_ids.contains(29402)
        && std::find(disabled.skill_effects.begin(), disabled.skill_effects.end(), 2545)
            == disabled.skill_effects.end()) {
        const bool flower = seen_skill_ids.contains(25803);
        const bool armor = seen_skill_ids.contains(25415);
        if (flower != armor) fifth = flower ? 38462 : 38463;
    }
    return {
        Skills(chosen_skill_ids[0], effective, std::move(slot_overrides[0]), disabled),
        Skills(chosen_skill_ids[1], effective, std::move(slot_overrides[1]), disabled),
        Skills(chosen_skill_ids[2], effective, std::move(slot_overrides[2]), disabled),
        Skills(chosen_skill_ids[3], effective, std::move(slot_overrides[3]), disabled),
        Skills(fifth, effective, std::move(slot_overrides[4]), disabled),
    };
}

SoulMark PetFactory::create_soul_mark_for_pet(const official_data::MonsterRecord& monster,
                                              bool oracle_on,
                                              const DisabledEffects& disabled) {
    auto& repository = official_data::OfficialDataStore::instance().repository();

     
     
    if (monster.soul_mark_id > 0) {
        const std::optional<official_data::SoulMarkRecord> record =
            repository.load_soul_mark(monster.soul_mark_id);
        if (!record) {
            return SoulMark(monster.soul_mark_id, "SoulMark#" + std::to_string(monster.soul_mark_id), "");
        }

         
        if (std::find(disabled.soul_marks.begin(), disabled.soul_marks.end(),
                      record->id) != disabled.soul_marks.end()) {
            return SoulMark(0, record->id == 0 ? "" : "魂印已禁用", "");
        }
        return SoulMark(
            record->id,
            "SoulMark#" + std::to_string(record->id),
            !record->description.empty() ? record->description : record->intro,
            EffectArgs(record->args)
        );
    }

     
     
     
     
     
     
     
    const std::vector<official_data::SoulMarkDisplayRecord> displays =
        repository.load_soul_mark_displays_by_monster(monster.id);
    if (displays.empty()) {
        return SoulMark{};
    }
     
     
    const official_data::SoulMarkDisplayRecord& display =
        pick_soul_display(monster, displays, oracle_on);

     
    if (std::find(disabled.soul_marks.begin(), disabled.soul_marks.end(),
                  display.effect_id) != disabled.soul_marks.end()) {
        return SoulMark(0, "魂印已禁用", "");
    }
    SoulMark soul_mark(
        display.effect_id,
        monster.name + "魂印" + std::string(oracle_on ? "【神谕】" : ""),
        display.tips_plain,
        EffectArgs(display.args)
    );
    soul_mark.kind_tags = display.kind_tags;
    soul_mark.monster_id = monster.id;
    return soul_mark;
}

CommonTrait PetFactory::create_common_trait_for_pet(int common_trait_id) {
    if (common_trait_id <= 0) {
        return CommonTrait{};
    }

    auto& repository = official_data::OfficialDataStore::instance().repository();
    const std::optional<official_data::CommonTraitRecord> record = repository.load_common_trait(common_trait_id);
    if (!record) {
        return CommonTrait{};
    }

    CommonTrait trait;
    trait.id = record->id;
    trait.effect_id = record->effect_id;   
    trait.name = record->description;   
    trait.star_level = record->star_level;
    trait.description = record->intro;
    trait.args = record->args;
    return trait;
}

numerical_properties PetFactory::create_numerical_base(
    const official_data::MonsterRecord& monster,
    const std::array<int, 6>& requested_base,
    const CultivateConfig& cultivate
) {
    official_data::OfficialDataRepository& repo = official_data::OfficialDataStore::instance().repository();

     
    if (!cultivate.cultivate) {
        numerical_properties base;
        base[NumericalPropertyIndex::PHYSICAL_ATTACK] = requested_base[0] > 0 ? requested_base[0] : monster.atk;
        base[NumericalPropertyIndex::SPECIAL_ATTACK] = requested_base[1] > 0 ? requested_base[1] : monster.sp_atk;
        base[NumericalPropertyIndex::DEFENSE] = requested_base[2] > 0 ? requested_base[2] : monster.def;
        base[NumericalPropertyIndex::SPECIAL_DEFENSE] = requested_base[3] > 0 ? requested_base[3] : monster.sp_def;
        base[NumericalPropertyIndex::SPEED] = requested_base[4] > 0 ? requested_base[4] : monster.spd;
        base[NumericalPropertyIndex::HP] = requested_base[5] > 0 ? requested_base[5] : monster.hp;
        return base;
    }

     
     
     
    if (requested_base[0] != 0 || requested_base[1] != 0 || requested_base[2] != 0 ||
        requested_base[3] != 0 || requested_base[4] != 0 || requested_base[5] != 0) {
        throw std::runtime_error(
            "cultivate mode: numerical_base must be all zero (base and cultivation are "
            "mutually exclusive; pet_id " + std::to_string(monster.id) + ")"
        );
    }

     
    int ev_total = 0;
    for (const int ev : cultivate.ev) {
        if (ev < 0 || ev > 255) {
            throw std::runtime_error("cultivate mode: single EV out of range [0,255]");
        }
        ev_total += ev;
    }
    if (ev_total > 510) {
        throw std::runtime_error("cultivate mode: total EV " + std::to_string(ev_total) + " > 510");
    }

     
    double nature_mult[5] = {1.0, 1.0, 1.0, 1.0, 1.0};
    if (cultivate.nature_id >= 0) {
        const std::optional<official_data::NatureRecord> nature = repo.load_nature(cultivate.nature_id);
        if (!nature) {
            throw std::runtime_error("cultivate mode: unknown nature id " +
                                     std::to_string(cultivate.nature_id));
        }
        for (int i = 0; i < 5; ++i) {
            nature_mult[i] = nature->mult[i];
        }
    }

     
    std::array<int, 6> keryin_flat{};
    for (const int keryin_id : cultivate.inscriptions) {
        if (keryin_id <= 0) {
            continue;
        }
        const std::optional<official_data::MintmarkRecord> keryin = repo.load_mintmark(keryin_id);
        if (!keryin) {
            throw std::runtime_error("cultivate mode: unknown inscription id " +
                                     std::to_string(keryin_id));
        }
        if (keryin->hide) {
            throw std::runtime_error("cultivate mode: inscription " + std::to_string(keryin_id) +
                                     " (" + keryin->name + ") is not released (hide)");
        }
        if (!keryin->monster_ids.empty() &&
            std::find(keryin->monster_ids.begin(), keryin->monster_ids.end(), monster.id) ==
                keryin->monster_ids.end()) {
            throw std::runtime_error("cultivate mode: exclusive inscription " +
                                     std::to_string(keryin_id) + " (" + keryin->name +
                                     ") cannot be worn by pet " + std::to_string(monster.id));
        }
        if (keryin->type != 0 && keryin->type != 3) {
            throw std::runtime_error("cultivate mode: inscription " + std::to_string(keryin_id) +
                                     " (" + keryin->name + ") carries no panel stats (type " +
                                     std::to_string(keryin->type) + ")");
        }
         
         
        const std::array<int, 6>& stats = (keryin->type == 3) ? keryin->stat_max : keryin->stat_arg;
        for (int i = 0; i < 6; ++i) {
            keryin_flat[i] += stats[i];
        }
    }

     
     
     
     
     
     
     
    int title_flat[6] = {0, 0, 0, 0, 0, 0};
    if (cultivate.title_id > 0) {
        const std::optional<official_data::TitleRecord> title =
            repo.load_title(cultivate.title_id);
        if (!title) {
            throw std::runtime_error("cultivate mode: unknown title id " +
                                     std::to_string(cultivate.title_id));
        }
        if (title->target_monster > 0 && title->target_monster != monster.id) {
            throw std::runtime_error("cultivate mode: title " + title->name +
                                     " is exclusive to pet " +
                                     std::to_string(title->target_monster));
        }
        for (int i = 0; i < 6; ++i) {
            title_flat[i] = title->stats[i];
        }
    }

    static constexpr int kHpCapBonus = 20;
     
     
    static constexpr int kGuildBoost[6] = {0, 0, 0, 0, 0, 30};   
    static constexpr int kAnnualBonus = 10;
    const int guild = cultivate.guild_boost ? 1 : 0;
    const int hp_cap = cultivate.hp_cap20 ? kHpCapBonus : 0;
    const int annual = cultivate.annual_bonus ? kAnnualBonus : 0;

     
    const int race[6] = {monster.atk, monster.sp_atk, monster.def, monster.sp_def, monster.spd, monster.hp};
     
    numerical_properties base;
    for (int i = 0; i < 5; ++i) {
        const long long quarters = 8LL * race[i] + 4 * (31 + 5) + cultivate.ev[i];
        const int percent = static_cast<int>(nature_mult[i] * 100 + 0.5);
        const int natured = static_cast<int>(quarters * percent / 400);
        const auto idx = static_cast<NumericalPropertyIndex>(i);
        base[idx] = natured + keryin_flat[i] + title_flat[i] + kGuildBoost[i] * guild + annual;
    }
     
    const int hp_raw = race[5] * 2 + cultivate.ev[5] / 4 + 31 + 110;
    base[NumericalPropertyIndex::HP] = hp_raw + keryin_flat[5] +
        title_flat[5] + hp_cap + kGuildBoost[5] * guild + annual;
    return base;
}

void PetFactory::apply_resist_config(ElfPet& pet, const ResistConfig& resist) {
     
    if (!resist.enabled) {
        return;
    }
     
     
    const auto clamp_pct = [](int v, int cap, const char* what) {
        if (v < 0) {
            throw std::runtime_error(std::string("resist config: negative percent in ") + what);
        }
        return v > cap ? cap : v;
    };
    pet.damage_resist.crit_pct = clamp_pct(resist.damage[0], 35, "damage resist");
    pet.damage_resist.fixed_pct = clamp_pct(resist.damage[1], 35, "damage resist");
    pet.damage_resist.percent_pct = clamp_pct(resist.damage[2], 35, "damage resist");
    for (int slot = 0; slot < 3; ++slot) {
        const auto& [anomaly_id, pct] = resist.control[slot];
        if (anomaly_id != 0 || pct > 0) {
            if (!pet.resistance.setControlSlot(slot, anomaly_id,
                                               clamp_pct(pct, 50, "control resist"))) {
                throw std::runtime_error("resist config: invalid control slot (anomaly_id " +
                                         std::to_string(anomaly_id) + ")");
            }
        }
        const auto& [u_id, u_pct] = resist.uncontrol[slot];
        if (u_id != 0 || u_pct > 0) {
            if (!pet.resistance.setUncontrolSlot(slot, u_id,
                                                 clamp_pct(u_pct, 50, "uncontrol resist"))) {
                throw std::runtime_error("resist config: invalid uncontrol slot (anomaly_id " +
                                         std::to_string(u_id) + ")");
            }
        }
    }
    if (resist.complete_immunity > 0) {
        pet.resistance.setCompleteImmunity(clamp_pct(resist.complete_immunity, 100, "complete immunity"));
    }
}

SeerRobot SeerRobotFactory::create_robot(
    const std::array<BattlePetMessage, 6>& party,
    const MedicineStock& medicines,
    const std::vector<int>& equip_item_ids
) {
    SeerRobot robot(
        {
            PetFactory::create_pet(party[0]),
            PetFactory::create_pet(party[1]),
            PetFactory::create_pet(party[2]),
            PetFactory::create_pet(party[3]),
            PetFactory::create_pet(party[4]),
            PetFactory::create_pet(party[5]),
        },
        medicines
    );
    robot.equip_item_ids = equip_item_ids;
    return robot;
}
