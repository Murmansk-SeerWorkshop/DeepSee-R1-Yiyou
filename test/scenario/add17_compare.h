#pragma once
#include "add17_match.h"
namespace add17 {
// 只通过引擎词条编辑入口摘指定项。同一招的其他原始字段、两队、装备、等级、种子不变。
inline ElfPet without(ElfPet p, int slot, int effect) {
    auto row = official_data::OfficialDataStore::instance().repository().load_monster(p.id);
    REQUIRE(row.has_value());
    DisabledEffects off;
    off.skill_effects = {effect};
    auto &m = p.skills[slot];
    Skills changed(m.id, *row, {}, off);
    changed.critical_strike_rate = m.critical_strike_rate;
    changed.pp = m.pp;
    m = changed;
    return p;
}
inline void pairDamage(int id, int withEffect, int withoutEffect) {
    std::cerr << "PAIR " << id << " normal=" << withEffect << " removed=" << withoutEffect << "\n";
}
} // namespace add17
