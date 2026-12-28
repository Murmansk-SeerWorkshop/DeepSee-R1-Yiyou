#ifndef CALCULATION_H
#define CALCULATION_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <stdexcept>
#include <string>
#include <entities/elf-pet.h>
#include <fsm/battleWorkspace.h>

 
 
 
 
 
inline int checked_pct_mul(int value, int pct_delta, const char* site) {
    const int64_t product = static_cast<int64_t>(value) * (100 + pct_delta);
    if (product > std::numeric_limits<int>::max() ||
        product < std::numeric_limits<int>::min()) {
        throw std::runtime_error(
            std::string(site) + "：百分比乘区溢出 —— " + std::to_string(value) +
            " ×(100" + (pct_delta >= 0 ? "+" : "") + std::to_string(pct_delta) +
            ")/100 中间积 " + std::to_string(product) + " 超 int 范围。"
            "实际对局不可能出现；多为场景堆了超大 HP，请改用 ≤2000 万量级的合理数值");
    }
    return static_cast<int>(product / 100);
}

class Calculation {
    public:
    struct DamageRolls {
        int sampled = 0;
        int low = -1;
        int high = -1;
    };

    template <typename SampleVariance>
    static DamageRolls calculateDamage(int attacker, const BattleWorkspace& ws,
                                       const Skills& skill, SampleVariance sample_variance) {
        int defender = 1 - attacker;
         
         
         
         
        const int eff_type = ws.skill_type_view[attacker];
         
        if (eff_type == static_cast<int>(SkillType::Attribute)) return {};
        const bool borrow_attack = std::ranges::any_of(skill.rawEffectRecords,
            [](const auto& record) { return record.effect_id == 1538; });
        const double Attack = borrow_attack
            ? std::max(ws.getTempAbilityExact(defender, NumericalPropertyIndex::PHYSICAL_ATTACK),
                       ws.getTempAbilityExact(defender, NumericalPropertyIndex::SPECIAL_ATTACK))
            : ws.sum_attack_values[attacker]
            ? ws.getTempAbilityExact(attacker, NumericalPropertyIndex::PHYSICAL_ATTACK)
                + ws.getTempAbilityExact(attacker, NumericalPropertyIndex::SPECIAL_ATTACK)
            : ws.getTempAbilityExact(attacker, static_cast<NumericalPropertyIndex>(eff_type));
         
         
         
         
         
         
         
        double Defense = ws.getTempAbilityExact(defender, static_cast<NumericalPropertyIndex>(eff_type + 2),
                                                ws.boost_pierced[defender]);
        if (ws.defense_ignore_pct[defender] > 0) {
            Defense = Defense * (100 - ws.defense_ignore_pct[defender]) / 100.0;
        }
         
         
         
         
         
        if (Defense <= 0.0) {
            Defense = 1.0;
        }
         
         
         
         
         
        const auto& view = ws.skill_power_view[attacker];
        const double power = view.value >= 0 ? view.value + view.fraction : skill.power;
         
         
         
         
         
        const auto& elem_view = ws.skill_element_view[attacker];
        double restraint = ws.restraint_view[attacker] >= 0.0
            ? ws.restraint_view[attacker]
            : calculateRestraintMultiples(elem_view, ws.view_elementalAttributes[defender]);
         
        if (ws.no_weakness[attacker] && restraint < 1.0) {
            restraint = 1.0;
        }
        const double unvaried = (0.84 * Attack / Defense * power + 2) * restraint;
        const int variance = sample_variance();  
         
         
         
        const bool stab = ws.force_involve[attacker] || involve(ws.view_elementalAttributes[attacker], skill.element);
         
         
         
         
        const bool exchange = power == 0 && skill.power == 0 && !view.rewritten &&
            std::ranges::any_of(skill.rawEffectRecords,
                [](const auto& record) { return record.effect_id == 2581; });
        const double typed = (power > 0 || exchange) ? std::floor(stab ? unvaried * 1.5 : unvaried) : 0;
        const auto with_variance = [=](int roll, bool endpoint) {
            const double damage = typed * roll / 255;
             
             
            if (endpoint && !(damage > static_cast<double>(std::numeric_limits<int>::min()) - 1.0 &&
                              damage < static_cast<double>(std::numeric_limits<int>::max()) + 1.0)) {
                return -1;
            }
            return std::max(0, static_cast<int>(damage));
        };
        return {with_variance(variance, false), with_variance(217, true), with_variance(255, true)};
    }

     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    static double calculateRestraintMultiples(const int attacker[2], const int defender[2]) {
         
        int atk_set[4];
        int atk_n = 0;
        int def_set[4];
        int def_n = 0;
        const auto add_component = [](int* set, int& n, int id) {
            if (id == 0) {
                return;    
            }
            for (int i = 0; i < n; ++i) {
                if (set[i] == id) {
                    return;    
                }
            }
            set[n++] = id;
        };
        const auto add_side = [&add_component](int* set, int& n, const int slots[2]) {
            const std::pair<int, int> c0 = ElementalAttributes::componentsOf(slots[0]);
            add_component(set, n, c0.first);
            add_component(set, n, c0.second);
            const std::pair<int, int> c1 = ElementalAttributes::componentsOf(slots[1]);
            add_component(set, n, c1.first);
            add_component(set, n, c1.second);
        };
        add_side(atk_set, atk_n, attacker);
        add_side(def_set, def_n, defender);

        if (atk_n == 0 || def_n == 0) {
             
            return 1.0;
        }
         
        const auto combine = [](const double* cells, int n) {
            double sum = 0.0;
            bool all_strong = n > 1, any_immune = false;
            for (int i = 0; i < n; ++i) {
                sum += cells[i];
                all_strong = all_strong && cells[i] >= 2.0;
                any_immune = any_immune || cells[i] == 0.0;
            }
            const double mean = sum / n;
            return all_strong ? mean * 2.0 : (n > 1 && any_immune) ? mean / 2.0 : mean;
        };
         
        double per_def[4];
        for (int j = 0; j < def_n; ++j) {
            double cells[4];
            for (int i = 0; i < atk_n; ++i) {
                cells[i] = ElementalAttributes::restraintCell(atk_set[i], def_set[j]);
            }
            per_def[j] = combine(cells, atk_n);
        }
        if (atk_n == 1) {
            return combine(per_def, def_n);
        }
         
        double sum = 0.0;
        for (int j = 0; j < def_n; ++j) {
            sum += per_def[j];
        }
        return sum / def_n;
    }
     
     
     
     
     
     
     
     
     
     
    static inline bool involve(const int elf[2], const int skill[2]) {
        const std::pair<int, int> s0 = ElementalAttributes::componentsOf(skill[0]);
        const std::pair<int, int> s1 = ElementalAttributes::componentsOf(skill[1]);
        for (int e : {elf[0], elf[1]}) {
            if (e == 0) {
                continue;    
            }
            if (s0.first == e || s0.second == e || s1.first == e || s1.second == e) {
                return true;
            }
        }
        return false;
    }
};

#endif  