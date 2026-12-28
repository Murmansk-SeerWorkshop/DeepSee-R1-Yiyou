#ifndef OFFICIAL_DATA_REPOSITORY_H
#define OFFICIAL_DATA_REPOSITORY_H

#include <algorithm>
#include <array>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct sqlite3;

namespace official_data {

inline constexpr const char* kDefaultOfficialDatabasePath = "scripts/data/processed/seer_unity.sqlite";

struct SkillEffectRecord {
    int effect_id = -1;
    int arg_count = 0;
    std::vector<int> args;
    int effect_args_num = 0;
    std::string info;
    std::string param;
    std::string sp;
};

struct SkillRecord {
    int id = -1;
    std::string name;
    int type_id = 0;
    int category = 0;
    int power = 0;
    int accuracy = 0;
    int priority = 0;
    int max_pp = 0;
    int cd = 0;
    int must_hit = 0;    
     
     
    int crit_rate = 0;
    std::vector<SkillEffectRecord> effects;
};

 
 
struct CustomProgramRecord {
    int effect_id = -1;
    int skill_id = -1;
    std::string kind;
    std::string name_zh;
    std::string unit_json;    
    std::string memo;
};

struct CustomOverrideRecord {
    int effect_id = -1;
    std::string override_type;   
    std::string map_value;       
    std::string source_scope;    
    std::string rationale;       
};

 
 
 
 
struct ComboRuleRecord {
    int effect_id = -1;         
    int min_arg_index = 0;      
    int max_arg_index = 0;
    int schema_version = 0;     
    std::string evidence;       
};

 
 
inline constexpr int kComboRulesSchemaVersion = 1;

 
 
 
 
 
struct SelectionRouteRecord {
    int effect_id = -1;         
    std::string phase;          
    std::string state;          
    std::string arg_adapter;    
    int schema_version = 0;     
    std::string evidence;       
};

 
 
 
inline constexpr int kSelectionRoutesSchemaVersion = 1;
inline constexpr const char* kSelectionRoutePhaseSelection = "selection";
inline constexpr const char* kSelectionRouteStateFirstMoveRight = "FIRST_MOVE_RIGHT";
inline constexpr const char* kSelectionRouteAdapterPlain = "plain";
inline constexpr const char* kSelectionRouteAdapterStaticElements = "skill_static_elements";

struct LearnableMoveRecord {
    int move_id = -1;
    int learning_level = 0;
};

 
 
 
 
 
struct OracleMoves {
    std::vector<int> normal_moves;
    std::vector<int> fifth_moves;

    bool empty() const { return normal_moves.empty() && fifth_moves.empty(); }
    bool contains(int move_id) const {
        return std::find(normal_moves.begin(), normal_moves.end(), move_id) != normal_moves.end()
            || std::find(fifth_moves.begin(), fifth_moves.end(), move_id) != fifth_moves.end();
    }
};

struct MonsterRecord {
    int id = -1;
    std::string name;
    int type = 0;
    int secondary_type = 0;
    int soul_mark_id = 0;
    int gender = 2;
    int hp = 0;
    int atk = 0;
    int def = 0;
    int sp_atk = 0;
    int sp_def = 0;
    int spd = 0;
    std::vector<LearnableMoveRecord> learnable_moves;
     
     
     
     
    std::vector<int> hidden_moves;
     
    OracleMoves oracle_moves;
};

struct SoulMarkRecord {
    int id = 0;
    int stat = 0;
    int effect_id = -1;
    std::vector<int> args;
    int can_reset = 0;
    std::string description;
    std::string intro;
    int star_level = 0;
};

 
 
struct CommonTraitRecord {
    int id = 0;            
    int stat = 1;
    int effect_id = -1;
    std::vector<int> args;
    std::string description;   
    std::string intro;         
    int star_level = 0;        
};

 
 
 
 
 
 
struct SoulMarkDisplayRecord {
    int icon_id = 0;              
    int effect_id = 0;            
    std::vector<int> kind_tags;   
    std::vector<int> args;        
    std::string tips;             
    std::string tips_plain;       
    std::string come;             
    int monster_id = 0;
};

 
 
struct TermRecord {
    int id = 0;
    int kind = 0;
    std::string name;          
    std::string description;   
};

 
struct EffectTemplateRecord {
    int id = 0;
    int args_num = 0;
    std::string info;    
    std::string param;   
};

 
 
struct EquipRecord {
    int item_id = 0;
    std::string name;
    int quality = 0;
    int suit_id = 0;
    std::string desc;
};

 
 
struct SuitRecord {
    int id = 0;
    std::string name;
    std::vector<int> cloths;
    std::string suitdes;
};

 
 
 
 
struct EquipStatRecord {
    int item_id = 0;
    int stat_index = 0;
    int amount = 0;
    int add_way = 0;
    std::string scope;
    int target_monster = 0;
     
     
     
    int pvp = 1;
    int pve = 1;
};

 
 
 
struct NatureRecord {
    int id = 0;
    std::string name;
    double mult[5] = {1.0, 1.0, 1.0, 1.0, 1.0};
};

 
 
 
struct TitleRecord {
    int id = 0;
    std::string name;
    int stats[6] = {0, 0, 0, 0, 0, 0};    
    int target_monster = 0;               
    std::string memo;
};

 
 
 
 
 
 
 
 
 
 
struct MintmarkRecord {
    int id = 0;
    std::string name;
    std::string effect_des;
    int type = 0;
    int grade = 0;
    int quality = 0;
    int class_id = 0;
    std::array<int, 6> stat_arg{};
    std::array<int, 6> stat_base{};
    std::array<int, 6> stat_max{};
    std::vector<int> monster_ids;    
    bool hide = false;               
};

 
 
 
 
 
 
 
 
struct BattleItemRecord {
    int item_id = 0;
    std::string name;
    int item_type = 0;
    std::optional<int> hp;
    std::optional<int> pp;
    std::optional<int> remove_mon_stat;
    int remove_all_mon_stat = 0;
    int remove_bt_lv_down = 0;
    double bonus = 0.0;
    int max_count = 0;
};

class OfficialDataRepository {
public:
    OfficialDataRepository() = default;
    OfficialDataRepository(const OfficialDataRepository&) = delete;
    OfficialDataRepository& operator=(const OfficialDataRepository&) = delete;
    ~OfficialDataRepository();

    bool open_read_only(const std::string& db_path = kDefaultOfficialDatabasePath);
    void close();

    bool is_open() const { return db_ != nullptr; }
    const std::string& db_path() const { return db_path_; }
    const std::string& last_error() const { return last_error_; }

    std::optional<SkillRecord> load_skill(int move_id) const;
    std::vector<SkillEffectRecord> load_skill_effects(int move_id) const;

     
     
    std::optional<CustomProgramRecord> load_custom_program(int effect_id, int skill_id) const;
    std::optional<CustomOverrideRecord> load_custom_override(int effect_id) const;

     
     
    std::vector<std::pair<int, std::string>> load_effect_window_overrides() const;

     
     
     
     
     
     
     
     
    bool load_combo_rules() const;
    const ComboRuleRecord* find_combo_rule(int effect_id) const;

     
     
     
     
     
     
     
     
     
     
    bool load_selection_routes() const;
    const SelectionRouteRecord* find_selection_route(int effect_id) const;

    std::optional<int> find_monster_id_by_exact_name(const std::string& monster_name) const;
    std::optional<MonsterRecord> load_monster(int monster_id) const;
    std::optional<MonsterRecord> load_monster_by_exact_name(const std::string& monster_name) const;
    std::vector<LearnableMoveRecord> load_monster_learnable_moves(int monster_id) const;
     
     
    std::vector<int> load_monster_hidden_moves(int monster_id) const;
     
     
    OracleMoves load_monster_oracle_moves(int monster_id) const;
     
     
     
    bool pet_has_move_effect(int monster_id, int effect_id) const;
    std::optional<SoulMarkRecord> load_soul_mark(int soul_mark_id) const;
    std::optional<CommonTraitRecord> load_common_trait(int idx) const;

     
    std::optional<EquipRecord> load_equip(int item_id) const;
    std::optional<SuitRecord> load_suit(int suit_id) const;
     
    std::vector<EquipStatRecord> load_equip_stats(int item_id) const;

     
     
     
    std::optional<NatureRecord> load_nature(int nature_id) const;
     
    std::optional<std::array<int, 6>> load_awakened_race(int monster_id, int icon_id) const;
    std::optional<MintmarkRecord> load_mintmark(int item_id) const;
    std::optional<TitleRecord> load_title(int title_id) const;
     
     
     
    std::optional<int> find_title_id_by_name(const std::string& name_prefix) const;

     
     
     
    std::optional<BattleItemRecord> load_battle_item(int item_id) const;

     
     
    std::optional<SoulMarkDisplayRecord> load_soul_mark_display_by_monster(int monster_id) const;
     
     
     
    std::vector<SoulMarkDisplayRecord> load_soul_mark_displays_by_monster(int monster_id) const;

     
    std::optional<TermRecord> load_term(const std::string& term_name) const;
    std::vector<TermRecord> load_terms_by_kind(int kind) const;

     
    std::vector<EffectTemplateRecord> load_all_effect_templates() const;

     
     
    bool load_elemental_restraints(std::vector<std::vector<double>>& matrix) const;

     
     
     
     
     
    const std::unordered_map<int, std::pair<int, int>>& type_components() const;

     
     
     
     
     
     
     
    std::string audit_type_references() const;

private:
     
    void ensure_type_components_cache() const;
    std::pair<int, int> decompose_type(int type_id) const;

     
     
    std::optional<std::unordered_map<int, EquipRecord>> equipment_;
    std::optional<std::unordered_map<int, SuitRecord>> suits_;
    std::optional<std::unordered_map<int, std::vector<EquipStatRecord>>> equipment_stats_;
    std::optional<std::unordered_map<int, BattleItemRecord>> medicines_;

    sqlite3* db_ = nullptr;
    std::string db_path_;
    mutable std::string last_error_;
    mutable bool type_components_cache_loaded_ = false;
    mutable std::unordered_map<int, std::pair<int, int>> type_components_cache_;
     
     
    mutable bool combo_rules_loaded_ = false;
    mutable bool combo_rules_ok_ = false;
    mutable std::unordered_map<int, ComboRuleRecord> combo_rules_cache_;
     
    mutable bool selection_routes_loaded_ = false;
    mutable bool selection_routes_ok_ = false;
    mutable std::unordered_map<int, SelectionRouteRecord> selection_routes_cache_;
};

class OfficialDataStore {
public:
    static OfficialDataStore& instance();

    bool initialize(const std::string& db_path = kDefaultOfficialDatabasePath);
    void shutdown();

    bool ready() const { return repository_.is_open(); }
    const OfficialDataRepository& repository() const { return repository_; }
    OfficialDataRepository& repository() { return repository_; }

private:
    OfficialDataStore() = default;

    OfficialDataRepository repository_;
};

}  

#endif  
