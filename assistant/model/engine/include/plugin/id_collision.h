#ifndef PLUGIN_ID_COLLISION_H
#define PLUGIN_ID_COLLISION_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace id_collision {

 
#if (defined(SBS_ID_COLLISION_CHECK) && SBS_ID_COLLISION_CHECK) || \
    (defined(SBS_ID_COLLISION_STRICT) && SBS_ID_COLLISION_STRICT)
inline constexpr bool kCheckEnabled = true;
#else
inline constexpr bool kCheckEnabled = false;
#endif
#if defined(SBS_ID_COLLISION_STRICT) && SBS_ID_COLLISION_STRICT
inline constexpr bool kStrict = true;
#else
inline constexpr bool kStrict = false;
#endif

 
enum class Category : int {
    SoulMarkEffect = 0,    
    SoulMarkProgram = 1,   
    SoulMarkHook = 2,      
    SkillEffect = 3,       
    CarryEffect = 4,       
    SuitEffect = 5,        
    SuitProgram = 6,       
    PreBattlePatch = 7,    
};

inline const char* category_name(Category c) {
    switch (c) {
        case Category::SoulMarkEffect: return "魂印单效果";
        case Category::SoulMarkProgram: return "魂印程序";
        case Category::SoulMarkHook: return "魂印钩子";
        case Category::SkillEffect: return "技能效果";
        case Category::CarryEffect: return "携带类效果";
        case Category::SuitEffect: return "套装单效果";
        case Category::SuitProgram: return "套装程序";
        case Category::PreBattlePatch: return "战前补丁";
    }
    return "未知";
}

 
 
struct Entry {
    Category category = Category::SoulMarkEffect;
    int id = -1;
    int secondary = 0;
    std::string source;    
};

 
struct Collision {
    Category category = Category::SoulMarkEffect;
    int id = -1;
    int secondary = 0;
    std::string first_source;
    std::string second_source;
    int count = 2;    
    bool acknowledged = false;    
    std::string note;             
    std::vector<std::string> sources;   
};

 
 
 
 
 
 
 
struct KnownCollision {
    Category category;
    int id;
    const char* note;
    int secondary = 0;
    int max_count = 2;
};

 
 
inline const std::vector<KnownCollision>& known_collisions() {
    static const std::vector<KnownCollision> table = {
         
         
        {Category::SkillEffect, 1469, "实验遗留（batch_b/batch_c）"},
        {Category::SkillEffect, 881, "死代码（priority_when_dropped vs weak_priority）"},
        {Category::SkillEffect, 2198, "实验遗留（artemis/burn_trio）"},
        {Category::SkillEffect, 840, "实验遗留（d5_D16/d5_D17）"},
        {Category::SkillEffect, 1709, "实验遗留（d5_D16/d5_D26）"},
        {Category::SkillEffect, 631, "实验遗留（j_amp_gates/j_cure_next_amp）"},
        {Category::SkillEffect, 949, "实验遗留（j_low_damage_gates2/j_lowdmg_gate3）"},
        {Category::SkillEffect, 1041, "实验遗留（j_low_damage_gates2/j_lowdmg_gate3）"},
        {Category::SkillEffect, 1027, "实验遗留（j_cond_fixed/j_noboost_window_fixed）"},
        {Category::SkillEffect, 844, "实验遗留（j_crit_miss_drain/j_noncrit_drain）"},
        {Category::SkillEffect, 853, "实验遗留（j_order_pink/j_pink_window2）"},
        {Category::SkillEffect, 1000, "实验遗留（j_hit_roll_fallback/j_prob_fallback4）"},
        {Category::SkillEffect, 903, "实验遗留（j_amp_gates/j_ramp_pink）"},
        {Category::SkillEffect, 1132, "实验遗留（j_ramp_pink/j_rand_heal_power）"},
        {Category::SkillEffect, 70, "实验遗留（j_rand_heal_power/j_random_power）"},
        {Category::SkillEffect, 61, "实验遗留（j_random_power/j_randpower_untouched）"},
        {Category::SkillEffect, 1675, "实验遗留（j_detect_drain3/j_reversal_healblock）"},
        {Category::SkillEffect, 1201, "实验遗留（j_prob_fallback4/j_second_misc_gates）"},
        {Category::SkillEffect, 1318, "实验遗留（j_prob_fallback5/j_second_misc_gates）"},
        {Category::SkillEffect, 552, "实验遗留（j_status_gate_damage/j_status_gate_output）"},
        {Category::SkillEffect, 194, "实验遗留（j_status_gate_damage/j_status_gate_output）"},
        {Category::SkillEffect, 819, "实验遗留（j_randpower_untouched/j_untouched_gate）"},
        {Category::SkillEffect, 725, "实验遗留（j_pink_window2/j_window_drain）"},
        {Category::SkillEffect, 1462, "实验遗留（j_skill_window3/j_window_fixed）"},
        {Category::SkillEffect, 1007, "实验遗留（j_prob_fallback5/j_window_roll_anomaly）"},
        {Category::SkillEffect, 760, "死代码（damage_modifier vs 格劳瑞技能组）"},
    };
    return table;
}

class Registry {
public:
     
     
    bool record(Category category, int id, const std::string& source, int secondary = 0) {
        if (!kCheckEnabled) {
            return false;
        }
        for (const Entry& e : entries_) {
            if (e.category == category && e.id == id && e.secondary == secondary) {
                for (Collision& c : collisions_) {
                    if (c.category == category && c.id == id && c.secondary == secondary) {
                        ++c.count;
                        c.sources.push_back(source);
                        mark_acknowledged(c);
                        return true;
                    }
                }
                collisions_.push_back(Collision{category, id, secondary, e.source, source,
                                                2, false, {}, {e.source, source}});
                mark_acknowledged(collisions_.back());
                return true;
            }
        }
        entries_.push_back(Entry{category, id, secondary, source});
        return false;
    }

     
    static void mark_acknowledged(Collision& c) {
        c.acknowledged = false;
        c.note.clear();
        for (const KnownCollision& k : known_collisions()) {
            if (k.category == c.category && k.id == c.id && k.secondary == c.secondary) {
                c.note = k.note ? k.note : "";
                c.acknowledged = c.count <= k.max_count;
                if (!c.acknowledged) {
                    c.note += "（备案仅允许 " + std::to_string(k.max_count) + " 次注册）";
                }
                return;
            }
        }
    }

     
    std::vector<const Collision*> new_collisions() const {
        std::vector<const Collision*> out;
        for (const Collision& c : collisions_) {
            if (!c.acknowledged) {
                out.push_back(&c);
            }
        }
        return out;
    }

    const std::vector<Collision>& collisions() const { return collisions_; }
    const std::vector<Entry>& entries() const { return entries_; }

    void clear() {
        entries_.clear();
        collisions_.clear();
    }

     
     
    std::string report() const {
        if (collisions_.empty()) {
            return {};
        }
        std::string out;
        std::size_t new_count = 0;
        for (const Collision& c : collisions_) {
            if (!c.acknowledged) {
                ++new_count;
                out += "  ⚠️ 【新增】[" + std::string(category_name(c.category)) +
                       " id=" + std::to_string(c.id) + " secondary=" +
                       std::to_string(c.secondary) + "] 出现 " +
                       std::to_string(c.count) + " 次：\n";
                for (std::size_t i = 0; i < c.sources.size(); ++i) {
                    out += "      来源 " + std::to_string(i + 1) + "：" +
                           (c.sources[i].empty() ? "<未提供来源>" : c.sources[i]) + "\n";
                }
                if (!c.note.empty()) {
                    out += "      备案：" + c.note + "\n";
                }
            }
        }
        if (new_count == 0) {
            out += "  （无新增撞号；以下为已备案存量）\n";
        }
        for (const Collision& c : collisions_) {
            if (c.acknowledged) {
                out += "  · [已备案 " + std::string(category_name(c.category)) +
                       " id=" + std::to_string(c.id) + " secondary=" +
                       std::to_string(c.secondary) + "] " + c.note +
                       "（出现 " + std::to_string(c.count) + " 次）\n";
                for (const std::string& source : c.sources) {
                    out += "      " + (source.empty() ? "<未提供来源>" : source) + "\n";
                }
            }
        }
        return out;
    }

     
     
     
     
     
     
     
    std::string finalize(bool strict) const {
        const std::string rep = report();
        if (rep.empty()) {
            return {};
        }
        const std::size_t fresh = new_collisions().size();
        const bool fail = (fresh > 0) || (strict && !collisions_.empty());
        if (fail) {
            throw std::runtime_error(
                "效果 id 撞号（同 id 被多处注册，后者静默覆盖前者）：\n" + rep +
                (fresh > 0 ? "新增撞号必须处置（改 id / 合并实现）——私有 id 段用 9xxxx。\n"
                           : "STRICT 模式：已备案存量也不放行。\n"));
        }
        return rep;
    }

private:
    std::vector<Entry> entries_;
    std::vector<Collision> collisions_;
};

 
 
inline Registry& instance() {
    static Registry reg;
    return reg;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
inline std::string audit_now() {
    return instance().finalize(kStrict);
}

 
inline std::string source_of(const char* file, int line, const char* macro_name) {
    std::string s = file ? file : "?";
    s += ":";
    s += std::to_string(line);
    if (macro_name && *macro_name) {
        s += " [";
        s += macro_name;
        s += "]";
    }
    return s;
}

}   

#endif   
