#include <effects/effect_meta.h>

#include <cctype>
#include <db/official_data_repository.h>

 
 
 
 
 
 
 

namespace {

 
 
struct MetaOverride {
    int effect_id;
    EffectCategory category;
    int chance_value;     
    int chance_arg;       
    const char* note;
};

constexpr MetaOverride kMetaOverrides[] = {
     
    {843, EffectCategory::Priority, -1, -1, "override: 基值先制"},
     
    {2533, EffectCategory::StatusInflict, -1, 0, "override: 概率异常附加"},
     
    {697, EffectCategory::Penetration, -1, -1, "override: 无视伤害限制（穿透）"},
    {699, EffectCategory::Penetration, -1, -1, "override: 无视攻击免疫（穿透）"},

     
     
     
     
     
     
     
    {1141, EffectCategory::Combo, -1, -1, "override: 连击 1回合做{0}~{1}次攻击（已实现）"},
    {1172, EffectCategory::Combo, -1, -1, "override: 连击 {0}回合做{1}~{2}次攻击（已实现）"},
    {1454, EffectCategory::Combo, -1, -1, "override: 连击 1回合做{0}-{1}次攻击（已实现）"},
    {1455, EffectCategory::Combo, -1, -1, "override: 连击 1回合做{0}-{1}次攻击（已实现）"},
    {1500, EffectCategory::Combo, -1, -1, "override: 连击+护盾上限修正（次数已实现，上限修正未做）"},
    {1546, EffectCategory::Combo, -1, -1, "override: 连击+蓄力上限修正（次数已实现，上限修正未做）"},
    {1577, EffectCategory::Combo, -1, -1, "override: 连击+PP上限修正（次数已实现，上限修正未做）"},
    {1593, EffectCategory::Combo, -1, -1, "override: 连击+体力上限修正（次数已实现，上限修正未做）"},
    {1627, EffectCategory::Combo, -1, -1, "override: 连击+达上限秒杀（次数已实现，秒杀子句未做）"},
    {1666, EffectCategory::Combo, -1, -1, "override: 连击+领域上限修正（次数已实现，上限修正未做）"},
    {1685, EffectCategory::Combo, -1, -1, "override: 连击+异常上限修正（次数已实现，上限修正未做）"},
    {1732, EffectCategory::Combo, -1, -1, "override: 连击 1回合做{0}-{1}次攻击（已实现）"},
     
    {484, EffectCategory::Combo, -1, -1, "override: 动态连击 连击{0}次/每次命中+{1}/上限{2}（未实现）"},
    {1108, EffectCategory::Combo, -1, -1, "override: 动态连击 每提升状态+{0}/每弱化+{1}（未实现）"},
    {1795, EffectCategory::Combo, -1, -1, "override: 动态连击 每层堕恶神祇+{1}（未实现）"},
    {1863, EffectCategory::Combo, -1, -1, "override: 动态连击 每项PP不满+{1}（未实现）"},
    {1930, EffectCategory::Combo, -1, -1, "override: 动态连击 每{0}级先制+{1}/上限{2}（未实现）"},
     
     
     
    {1608, EffectCategory::Combo, -1, -1, "override: 连击 5-10次（J326 数据化：DB 行参+规则表）"},
    {1609, EffectCategory::Combo, -1, -1, "override: 连击 5-10次（J326 数据化：DB 行参+规则表）"},
    {1610, EffectCategory::Combo, -1, -1, "override: 连击 5-10次（J326 数据化：DB 行参+规则表）"},
};

 
 
struct NullifyOverride {
    int effect_id;
    bool hit_effect_invalidatable;   
    const char* note;
};

constexpr NullifyOverride kNullifyOverrides[] = {
     
    {1002, false, "override: 条件先制不可否决"},
};

bool contains_substring(const std::string& text, const char* needle) {
    return text.find(needle) != std::string::npos;
}

 
 
int find_percent_arg_index(const std::string& info) {
    for (std::size_t i = 0; i + 3 < info.size() + 1 && i < info.size(); ++i) {
        if (info[i] != '{') {
            continue;
        }
        const std::size_t close = info.find('}', i);
        if (close == std::string::npos || close == i + 1) {
            continue;
        }
        bool digits = true;
        for (std::size_t j = i + 1; j < close; ++j) {
            if (!std::isdigit(static_cast<unsigned char>(info[j]))) {
                digits = false;
                break;
            }
        }
        if (digits && close + 1 < info.size() && info[close + 1] == '%') {
            return std::stoi(info.substr(i + 1, close - i - 1));
        }
    }
    return -1;
}

 
 
int match_status_inflict_pattern(const std::string& info) {
    static const char* kLeads[] = {"%令对手{", "%令自身{"};
    for (const char* lead : kLeads) {
        std::size_t pos = info.find(lead);
        while (pos != std::string::npos) {
             
            if (pos >= 2 && info[pos - 1] == '}') {
                std::size_t open = info.rfind('{', pos - 2);
                if (open != std::string::npos && open + 1 < pos - 1) {
                    bool digits = true;
                    for (std::size_t j = open + 1; j < pos - 1; ++j) {
                        if (!std::isdigit(static_cast<unsigned char>(info[j]))) {
                            digits = false;
                            break;
                        }
                    }
                    if (digits) {
                        return std::stoi(info.substr(open + 1, pos - 2 - open));
                    }
                }
            }
            pos = info.find(lead, pos + 1);
        }
    }
    return -1;
}

 
EffectCategory classify_by_keywords(const std::string& info) {
     
     
    if (contains_substring(info, "无视伤害限制") || contains_substring(info, "无视攻击免疫")
        || (contains_substring(info, "无视") && contains_substring(info, "免疫"))) {
        return EffectCategory::Penetration;
    }
    if (contains_substring(info, "先制")) {
        return EffectCategory::Priority;
    }
    if ((contains_substring(info, "改变") || contains_substring(info, "提升") || contains_substring(info, "降低"))
        && contains_substring(info, "等级")) {
        return EffectCategory::StatChange;
    }
    if (contains_substring(info, "护盾") || contains_substring(info, "护罩")) {
        return EffectCategory::Shield;
    }
    if (contains_substring(info, "吸取")) {
        return EffectCategory::Drain;
    }
    if (contains_substring(info, "恢复")) {
        return EffectCategory::Heal;
    }
    if (contains_substring(info, "伤害")
        && (contains_substring(info, "提升") || contains_substring(info, "减少")
            || contains_substring(info, "增加"))) {
        return EffectCategory::DamageModify;
    }
    return EffectCategory::Other;
}

}   

EffectMetaCatalog& EffectMetaCatalog::instance() {
    static EffectMetaCatalog catalog;
    return catalog;
}

bool EffectMetaCatalog::build() {
    metas_.clear();
    built_ = false;

    const official_data::OfficialDataStore& store = official_data::OfficialDataStore::instance();
    if (!store.ready()) {
        return false;   
    }

    const std::vector<official_data::EffectTemplateRecord> templates =
        store.repository().load_all_effect_templates();
    for (const auto& template_record : templates) {
        EffectMeta meta;
        const std::string& info = template_record.info;

        const int status_chance_arg = match_status_inflict_pattern(info);
        if (status_chance_arg >= 0) {
            meta.category = EffectCategory::StatusInflict;
            meta.chance.arg_index = status_chance_arg;
            meta.source_note = "rule: {n}%令对手/自身{";
        } else {
            meta.category = classify_by_keywords(info);
            const int percent_arg = find_percent_arg_index(info);
            if (percent_arg >= 0) {
                meta.chance.arg_index = percent_arg;
            }
            meta.source_note = "rule: keywords";
        }

        metas_.emplace(template_record.id, std::move(meta));
    }

     
    for (const MetaOverride& override_entry : kMetaOverrides) {
        EffectMeta& meta = metas_[override_entry.effect_id];
        meta.category = override_entry.category;
        if (override_entry.chance_value >= 0) {
            meta.chance.value = override_entry.chance_value;
        }
        if (override_entry.chance_arg >= 0) {
            meta.chance.arg_index = override_entry.chance_arg;
        }
        meta.source_note = override_entry.note;
    }

     
     
    for (const auto& [effect_id, kind] : store.repository().load_effect_window_overrides()) {
        metas_[effect_id].window = (kind == "next_rounds")
            ? EffectWindowKind::NextRounds
            : EffectWindowKind::InRounds;
    }

     
    for (const NullifyOverride& override_entry : kNullifyOverrides) {
        metas_[override_entry.effect_id].nullify.hit_effect_invalidatable =
            override_entry.hit_effect_invalidatable;
    }

    built_ = !metas_.empty();
    return built_;
}

const EffectMeta* EffectMetaCatalog::find(int effect_id) const {
    const auto it = metas_.find(effect_id);
    return it == metas_.end() ? nullptr : &it->second;
}

bool EffectMetaCatalog::is_status_inflict_at_most(
    int effect_id, const EffectArgs& args, int threshold_pct
) const {
    const EffectMeta* meta = find(effect_id);
    if (!meta || meta->category != EffectCategory::StatusInflict) {
        return false;
    }
    const int chance = meta->chance.resolve(args);
     
     
    return chance >= 0 && chance <= threshold_pct;
}
