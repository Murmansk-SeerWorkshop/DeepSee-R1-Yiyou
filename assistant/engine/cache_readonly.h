#define SEER_WINDOW_DB_lookup
#pragma once
#include <db/official_data_repository.h>
#include <map>

// Only public static rows. No skill choices, hidden equipment, team or match
// state are stored. Each lookup returns a copy, as in the unmodified repository.
namespace window_lookup {
using namespace official_data;
struct Cache {
    std::map<int,std::optional<SkillRecord>> skill;
    std::map<int,std::optional<MonsterRecord>> monster;
    std::map<int,std::optional<SoulMarkRecord>> soul_mark;
    std::map<int,std::optional<CommonTraitRecord>> common_trait;
    std::map<std::pair<int,int>,std::optional<std::array<int,6>>> awakened_race;
    std::map<int,std::optional<NatureRecord>> nature;
    std::map<int,std::optional<TitleRecord>> title;
    std::map<int,std::optional<MintmarkRecord>> mintmark;
    std::map<int,std::vector<SoulMarkDisplayRecord>> soul_mark_displays_by_monster;
};
struct Scope;
inline thread_local Scope* current=nullptr;
struct Scope : Cache {
    const OfficialDataRepository* repository;
    Scope* parent;
    explicit Scope(const OfficialDataRepository& repo):repository(&repo),parent(current){current=this;}
    ~Scope(){current=parent;}
    Scope(const Scope&)=delete;
};
}
