#include <entities/suit.h>

#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <cstdio>
#include <tuple>

#include <db/official_data_repository.h>

 
 
 
 

void BattleContext::activate_suits() {
    for (int side = 0; side < 2; ++side) {
        for (const int suit_id : active_suits[side]) {
            const Suit suit(suit_id, "", "");
            suit.register_suit_effect(this, side);
        }
    }
}

void BattleContext::resolve_equipment(int side) {
    if (side < 0 || side > 1) {
        return;
    }
    official_data::OfficialDataRepository& repo = official_data::OfficialDataStore::instance().repository();

     
    std::map<int, int> suit_piece_count;    
    for (const int item_id : worn_equipment[side]) {
        const std::optional<official_data::EquipRecord> equip = repo.load_equip(item_id);
        if (equip && equip->suit_id > 0) {
            ++suit_piece_count[equip->suit_id];
        }
    }

     
    for (const auto& [suit_id, count] : suit_piece_count) {
        const std::optional<official_data::SuitRecord> suit = repo.load_suit(suit_id);
        if (suit && count >= static_cast<int>(suit->cloths.size())) {
            active_suits[side].push_back(suit_id);
        }
    }

     
     
     
     
     
     
     
     
     
     
     
     
    static constexpr int kEquipStatSlots = 6;    
    struct StatDelta {
        int flat[kEquipStatSlots]{};
        int pct[kEquipStatSlots]{};
    };
    const auto merge_rows = [&](StatDelta& out, const std::vector<official_data::EquipStatRecord>& rows,
                                int pet_monster_id) {
        for (const official_data::EquipStatRecord& row : rows) {
            if (row.stat_index < 0 || row.stat_index >= kEquipStatSlots) {
                continue;
            }
            if (row.target_monster != 0 && row.target_monster != pet_monster_id) {
                continue;
            }
             
             
            if ((is_pvp_battle ? row.pvp : row.pve) == 0) {
                continue;
            }
            if (row.add_way == 0) {
                out.flat[row.stat_index] += row.amount;
            } else {
                out.pct[row.stat_index] += row.amount;
            }
        }
    };

     
     
     
     
     
     
    std::vector<official_data::EquipStatRecord> all_rows;
    std::vector<official_data::EquipStatRecord> suit_rows;
    std::map<int, int> worn_suit_of;    
    for (const int item_id : worn_equipment[side]) {
        const std::optional<official_data::EquipRecord> equip = repo.load_equip(item_id);
        worn_suit_of[item_id] = equip ? equip->suit_id : 0;
    }
    const auto is_suit_active = [&](int suit_id) {
        return suit_id > 0
            && std::find(active_suits[side].begin(), active_suits[side].end(), suit_id)
                   != active_suits[side].end();
    };
    const auto row_key = [](const official_data::EquipStatRecord& r) {
        return std::make_tuple(r.item_id, r.stat_index, r.add_way, r.target_monster);
    };
    std::set<std::tuple<int, int, int, int>> suit_row_seen;
    for (const int item_id : worn_equipment[side]) {
        for (auto& r : repo.load_equip_stats(item_id)) {
            if (r.scope != "per_suit") {
                all_rows.push_back(std::move(r));
                continue;
            }
            const int suit_id = worn_suit_of[item_id];
            if (!is_suit_active(suit_id)) {
                continue;    
            }
            if (suit_row_seen.insert(row_key(r)).second) {
                suit_rows.push_back(std::move(r));
            }
        }
    }

    for (int slot = 0; slot < 6; ++slot) {
        ElfPet& pet = seerRobot[side].elfPets[slot];
        if (pet.id < 0) {
            continue;    
        }
        StatDelta delta;
        merge_rows(delta, all_rows, pet.id);
        merge_rows(delta, suit_rows, pet.id);
        bool touched = false;
        for (int i = 0; i < kEquipStatSlots; ++i) {
            if (delta.flat[i] != 0 || delta.pct[i] != 0) {
                touched = true;
                break;
            }
        }
        if (!touched) {
            continue;
        }
        for (int i = 0; i < kEquipStatSlots; ++i) {
            const auto idx = static_cast<NumericalPropertyIndex>(i);
            int base = pet.numericalBase[idx] + delta.flat[i];
            base = base * (100 + delta.pct[i]) / 100;    
            if (base < 0) {
                base = 0;
            }
            const int gained = base - pet.numericalBase[idx];
            pet.numericalBase[idx] += gained;
             
             
            pet.numericalProperties[idx] += gained;
        }
    }

     
    const auto accumulate_summary = [&](const std::vector<official_data::EquipStatRecord>& rows) {
        for (const official_data::EquipStatRecord& row : rows) {
            if (row.target_monster != 0 || row.stat_index < 0 || row.stat_index >= kEquipStatSlots) {
                continue;
            }
             
             
            if ((is_pvp_battle ? row.pvp : row.pve) == 0) {
                continue;
            }
            if (row.add_way == 0) {
                equip_stat_flat[side][row.stat_index] += row.amount;
            } else {
                equip_stat_pct[side][row.stat_index] += row.amount;
            }
        }
    };
    accumulate_summary(all_rows);
    accumulate_summary(suit_rows);
}
