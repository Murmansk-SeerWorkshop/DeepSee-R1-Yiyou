#include <entities/elemental-attributes.h>

#include <db/official_data_repository.h>
#include <db/type_audit.h>

std::vector<std::pair<std::string, int>> ElementalAttributes::elementalAttributes;
std::vector<std::vector<double>> ElementalAttributes::elementalAttributesRestraints(256, std::vector<double>(256, 1.0));
 
std::unordered_map<int, std::pair<int, int>> ElementalAttributes::typeComponents;

ElementalAttributes::ElementalAttributes() = default;

ElementalAttributes::~ElementalAttributes() = default;

void ElementalAttributes::loadElementalAttributes() {
     
     
    elementalAttributesRestraints.assign(256, std::vector<double>(256, 1.0));

    auto& store = official_data::OfficialDataStore::instance();
    if (!store.ready()) {
        return;
    }
    store.repository().load_elemental_restraints(elementalAttributesRestraints);
     
     
     
    typeComponents = store.repository().type_components();
}

std::pair<int, int> ElementalAttributes::componentsOf(int type_id) {
    if (type_id == 0) {
        return {0, 0};    
    }
    const auto it = typeComponents.find(type_id);
    if (it != typeComponents.end()) {
        return it->second;
    }
     
     
    type_audit::instance().record(
        "runtime.componentsOf", type_id, "",
        "运行时查映射表 miss：type_id=" + std::to_string(type_id) +
            " 不在 skill_types 映射里（数据未被启动审计覆盖，或映射尚未加载）",
        type_audit::source_of(__FILE__, __LINE__));
    return {type_id, 0};
}

double ElementalAttributes::restraintCell(int attacker_id, int defender_id) {
    const int rows = static_cast<int>(elementalAttributesRestraints.size());
    const bool in_bounds =
        attacker_id >= 0 && defender_id >= 0 && attacker_id < rows && defender_id < rows;
    if (in_bounds) {
        return elementalAttributesRestraints[static_cast<std::size_t>(attacker_id)]
                                            [static_cast<std::size_t>(defender_id)];
    }
     
    type_audit::instance().record(
        "runtime.restraintCell", attacker_id, "",
        "克制矩阵查表越界：attacker_id=" + std::to_string(attacker_id) +
            " defender_id=" + std::to_string(defender_id) + "（矩阵维度 " +
            std::to_string(rows) + "×" + std::to_string(rows) + "）按缺省 1.0 处理",
        type_audit::source_of(__FILE__, __LINE__));
    return 1.0;
}
