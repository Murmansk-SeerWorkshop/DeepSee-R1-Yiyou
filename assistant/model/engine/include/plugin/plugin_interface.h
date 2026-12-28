#ifndef PLUGIN_INTERFACE_H
#define PLUGIN_INTERFACE_H

#include <any>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include <effects/battle_callback_copy.h>
#include <fsm/state.h>

#include <plugin/id_collision.h>    

class BattleContext;
struct EffectArgs;
enum class EffectResult : int;

 
using EffectFn = EffectResult (*)(BattleContext*, const EffectArgs&);

 
 
 
struct DecodedValue {
    char text[96];     
    int robot = -1;    
    int slot = -1;     
};
using StorageDecodeFn = bool (*)(const std::any& stored, DecodedValue& out);

struct StorageDisplaySpec {
    int key = 0;                     
    const char* name_zh = nullptr;   
    const char* kind = "int";        
    StorageDecodeFn decode = nullptr;    
    std::string source;              
};

 
 
struct MarkTypeSpec {
    int id = 0;
    const char* name_zh = nullptr;
    const char* des = nullptr;
    std::string source;
};

 
 
 
 
 
 
 
 
enum class SoulScope {
    STAGE,
    ROSTER,
};

 
 
 
 
 
 
 
struct SoulMarkNodeRef {
    State trigger_state = State::BATTLE_ROUND_START;
    EffectFn effect_fn = nullptr;
    bool once = false;
    bool early = false;
    SoulScope scope = SoulScope::STAGE;
     
     
     
     
    bool boss_invalid = false;
     
     
     
     
    int duration_rounds = 0;

    SoulMarkNodeRef() = default;
    SoulMarkNodeRef(State trigger, EffectFn fn, bool once_ = false, bool early_ = false,
                    SoulScope scope_ = SoulScope::STAGE, bool boss_invalid_ = false,
                    int duration_rounds_ = 0)
        : trigger_state(trigger), effect_fn(fn), once(once_), early(early_), scope(scope_),
          boss_invalid(boss_invalid_), duration_rounds(duration_rounds_) {}
};

 
 
 
 
 
 
 
 
 
 
 
 
using SoulMarkHookFn = void (*)(BattleContext*, int owner);

struct SoulMarkHooks {
    SoulMarkHookFn on_enter = nullptr;
    SoulMarkHookFn on_exit = nullptr;
};

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
typedef bool (*UnitAdmissionFn)(BattleContext*, int owner, int skill_id, int unit_index,
                                int condition);

 
 
 
 
 
 
 
 
 
 
typedef void (*CarryEffectFn)(BattleContext* ctx, int owner, int skill_slot, int effect_id);

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
enum class PreBattlePhase {
    PANEL_SNAPSHOT = 1,
    STAT_MODIFY = 2,
};
typedef void (*PreBattlePatchFn)(BattleContext* ctx, int side, int slot);
struct PreBattlePatchEntry {
    int soulmark_id;
    PreBattlePhase phase;
    PreBattlePatchFn fn;
    std::string source;    
};

 
constexpr const char* kPluginInterfaceVersion = "1.0";

 
 
 
using PluginRegisterFn = void (*)(void*);

 
 
 
class IEffectRegistry {
public:
    virtual ~IEffectRegistry() = default;

     
     
     
    virtual void registerSoulMark(int soulmark_id, EffectFn effect_fn,
                                  const std::string& source = {}) = 0;

     
    virtual void registerSoulMarkProgram(int soulmark_id,
                                         const std::vector<SoulMarkNodeRef>& nodes,
                                         const std::string& source = {}) = 0;

     
     
    virtual void registerSoulMarkHooks(int soulmark_id, const SoulMarkHooks& hooks,
                                       const std::string& source = {}) {
        (void)soulmark_id;
        (void)hooks;
        (void)source;
    }

     
    virtual void registerUnitAdmission(UnitAdmissionFn fn) { (void)fn; }

     
     
     
    virtual void registerCarryEffect(int effect_id, CarryEffectFn fn,
                                     const std::string& source = {}) {
        (void)effect_id;
        (void)fn;
        (void)source;
    }

     
     
     
    virtual void registerSoulMarkPreBattle(int soulmark_id, PreBattlePhase phase,
                                           PreBattlePatchFn fn,
                                           const std::string& source = {}) {
        (void)soulmark_id;
        (void)phase;
        (void)fn;
        (void)source;
    }

     
    virtual void registerSkillEffect(int effect_id, EffectFn effect_fn,
                                     const std::string& source = {}) = 0;

     
    virtual void registerSoulMarks(
        const std::vector<std::pair<int, EffectFn>>& soulmarks) = 0;

     
    virtual void registerSkillEffects(
        const std::vector<std::pair<int, EffectFn>>& effects) = 0;

     
     
     
     
     
     
    virtual void registerStorageDisplay(const StorageDisplaySpec& spec) {
        (void)spec;
    }
    virtual void registerMarkType(const MarkTypeSpec& spec) {
        (void)spec;
    }

     
    virtual void registerAuditedSkillEffect(int effect_id, EffectFn effect_fn,
                                            const std::string& source = {}) {
        registerSkillEffect(effect_id, effect_fn, source);
    }
};

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
#if defined(__GNUC__) || defined(__clang__)
#define SBS_HIDDEN_VIS_BEGIN _Pragma("GCC visibility push(hidden)")
#define SBS_HIDDEN_VIS_END _Pragma("GCC visibility pop")
#else
#define SBS_HIDDEN_VIS_BEGIN
#define SBS_HIDDEN_VIS_END
#endif

SBS_HIDDEN_VIS_BEGIN
namespace plugin_reg {

struct SkillEffectEntry {
    int id;
    EffectFn fn;
    std::string source;    
    BattleCallbackCopy copy = BattleCallbackCopy::Unverified;
};
struct SoulMarkEntry {
    int id;
    EffectFn fn;
    std::string source;
};
struct SoulProgramEntry {
    int id;
    std::vector<SoulMarkNodeRef> nodes;
    std::string source;
};

 
inline std::vector<SkillEffectEntry>& skill_effects() {
    static std::vector<SkillEffectEntry> table;
    return table;
}
inline std::vector<SoulMarkEntry>& soul_marks() {
    static std::vector<SoulMarkEntry> table;
    return table;
}
inline std::vector<SoulProgramEntry>& soul_programs() {
    static std::vector<SoulProgramEntry> table;
    return table;
}

inline bool add_skill_effect(int id, EffectFn fn, const std::string& source = {},
                             BattleCallbackCopy copy = BattleCallbackCopy::Unverified) {
    skill_effects().push_back(SkillEffectEntry{id, fn, source, copy});
    return true;
}
inline bool add_soul_mark(int id, EffectFn fn, const std::string& source = {}) {
    soul_marks().push_back(SoulMarkEntry{id, fn, source});
    return true;
}
inline bool add_soul_program(int id, std::vector<SoulMarkNodeRef> nodes,
                             const std::string& source = {}) {
    soul_programs().push_back(SoulProgramEntry{id, std::move(nodes), source});
    return true;
}

 
inline std::vector<UnitAdmissionFn>& unit_admissions() {
    static std::vector<UnitAdmissionFn> table;
    return table;
}
inline bool add_unit_admission(UnitAdmissionFn fn) {
    unit_admissions().push_back(fn);
    return true;
}

 
 
 
 
 
struct CarryEffectEntry {
    int effect_id;
    CarryEffectFn fn;
    std::string source;
};
inline std::vector<CarryEffectEntry>& carry_effects() {
    static std::vector<CarryEffectEntry> table;
    return table;
}
inline bool add_carry_effect(int effect_id, CarryEffectFn fn, const std::string& source = {}) {
    carry_effects().push_back(CarryEffectEntry{effect_id, fn, source});
    return true;
}

 
 
 
inline std::vector<PreBattlePatchEntry>& pre_battle_patches() {
    static std::vector<PreBattlePatchEntry> table;
    return table;
}
inline bool add_pre_battle_patch(int soulmark_id, PreBattlePhase phase, PreBattlePatchFn fn,
                                 const std::string& source = {}) {
    pre_battle_patches().push_back(PreBattlePatchEntry{soulmark_id, phase, fn, source});
    return true;
}

 
 
 
 
struct SoulHookEntry {
    int soulmark_id;
    SoulMarkHooks hooks;
    std::string source;
};
inline std::vector<SoulHookEntry>& soul_hooks() {
    static std::vector<SoulHookEntry> table;
    return table;
}
inline bool add_soul_hook(int soulmark_id, const SoulMarkHooks& hooks,
                          const std::string& source = {}) {
    soul_hooks().push_back(SoulHookEntry{soulmark_id, hooks, source});
    return true;
}

 
inline std::vector<StorageDisplaySpec>& storage_displays() {
    static std::vector<StorageDisplaySpec> table;
    return table;
}
inline std::vector<MarkTypeSpec>& mark_types() {
    static std::vector<MarkTypeSpec> table;
    return table;
}
inline bool add_storage_display(StorageDisplaySpec spec, const std::string& source = {}) {
    spec.source = source;
    storage_displays().push_back(std::move(spec));
    return true;
}
inline bool add_mark_type(MarkTypeSpec spec, const std::string& source = {}) {
    spec.source = source;
    mark_types().push_back(std::move(spec));
    return true;
}

 
 
inline void flush(IEffectRegistry* registry) {
    if (!registry) {
        return;
    }
    for (const SkillEffectEntry& e : skill_effects()) {
        if (e.copy == BattleCallbackCopy::Audited) {
            registry->registerAuditedSkillEffect(e.id, e.fn, e.source);
        } else {
            registry->registerSkillEffect(e.id, e.fn, e.source);
        }
    }
    for (const SoulMarkEntry& e : soul_marks()) {
        registry->registerSoulMark(e.id, e.fn, e.source.c_str());
    }
    for (const SoulProgramEntry& e : soul_programs()) {
        registry->registerSoulMarkProgram(e.id, e.nodes, e.source.c_str());
    }
    for (UnitAdmissionFn fn : unit_admissions()) {
        registry->registerUnitAdmission(fn);
    }
    for (const CarryEffectEntry& e : carry_effects()) {
        registry->registerCarryEffect(e.effect_id, e.fn, e.source);
    }
    for (const PreBattlePatchEntry& e : pre_battle_patches()) {
        registry->registerSoulMarkPreBattle(e.soulmark_id, e.phase, e.fn, e.source);
    }
    for (const SoulHookEntry& e : soul_hooks()) {
        registry->registerSoulMarkHooks(e.soulmark_id, e.hooks, e.source);
    }
     
     
     
    for (const StorageDisplaySpec& spec : storage_displays()) {
        registry->registerStorageDisplay(spec);
    }
    for (const MarkTypeSpec& spec : mark_types()) {
        registry->registerMarkType(spec);
    }
}

}   
SBS_HIDDEN_VIS_END

 
 
 
 
 
 
#define SKILL_EFFECT(id, fn)                                                        \
    namespace {                                                                     \
    [[maybe_unused]] const bool kSkillEffectReg_##fn =                             \
        ::plugin_reg::add_skill_effect((id), &(fn),                               \
            ::id_collision::source_of(__FILE__, __LINE__, "SKILL_EFFECT"));       \
    }

 
#define SKILL_EFFECT_AUDITED(id, fn)                                                  \
    namespace {                                                                      \
    [[maybe_unused]] const bool kSkillEffectReg_##fn =                                \
        ::plugin_reg::add_skill_effect((id), &(fn),                                   \
            ::id_collision::source_of(__FILE__, __LINE__, "SKILL_EFFECT_AUDITED"),     \
            BattleCallbackCopy::Audited);                                            \
    }

#define SOUL_MARK(id, fn)                                                           \
    namespace {                                                                     \
    [[maybe_unused]] const bool kSoulMarkReg_##fn =                                \
        ::plugin_reg::add_soul_mark((id), &(fn),                                  \
            ::id_collision::source_of(__FILE__, __LINE__, "SOUL_MARK"));          \
    }

#define SOUL_PROGRAM(id, ...)                                                       \
    namespace {                                                                     \
    [[maybe_unused]] const bool kSoulProgramReg_##id =                              \
        ::plugin_reg::add_soul_program((id), {__VA_ARGS__},                         \
            ::id_collision::source_of(__FILE__, __LINE__, "SOUL_PROGRAM"));         \
    }

 
 
#define STATE_DISPLAY(key, name_zh, kind_)                                          \
    namespace {                                                                     \
    [[maybe_unused]] const bool kStateDisplayReg_##key =                            \
        ::plugin_reg::add_storage_display({(key), (name_zh), (kind_), nullptr},     \
            ::id_collision::source_of(__FILE__, __LINE__, "STATE_DISPLAY"));        \
    }

#define STATE_DISPLAY_FN(key, name_zh, decode_fn)                                   \
    namespace {                                                                     \
    [[maybe_unused]] const bool kStateDisplayFnReg_##key =                          \
        ::plugin_reg::add_storage_display({(key), (name_zh), "custom", (decode_fn)},\
            ::id_collision::source_of(__FILE__, __LINE__, "STATE_DISPLAY_FN"));     \
    }

 
 
#define STATE_MARK_TYPE(id, name_zh, des)                                           \
    namespace {                                                                     \
    [[maybe_unused]] const bool kStateMarkTypeReg_##id =                            \
        ::plugin_reg::add_mark_type({(id), (name_zh), (des)},                       \
            ::id_collision::source_of(__FILE__, __LINE__, "STATE_MARK_TYPE"));      \
    }

 
 
 

 
#define UNIT_ADMISSION(fn)                                                          \
    namespace {                                                                     \
    [[maybe_unused]] const bool kUnitAdmissionReg_##fn =                            \
        ::plugin_reg::add_unit_admission(&(fn));                                    \
    }

 
#define CARRY_EFFECT(id, fn)                                                        \
    namespace {                                                                     \
    [[maybe_unused]] const bool kCarryEffectReg_##id =                              \
        ::plugin_reg::add_carry_effect((id), &(fn),                                 \
            ::id_collision::source_of(__FILE__, __LINE__, "CARRY_EFFECT"));         \
    }

 
 
#define SOUL_PRE_BATTLE(id, phase, fn)                                              \
    namespace {                                                                     \
    [[maybe_unused]] const bool kPreBattlePatchReg_##id##_##fn =                    \
        ::plugin_reg::add_pre_battle_patch((id), (phase), &(fn),                    \
            ::id_collision::source_of(__FILE__, __LINE__, "SOUL_PRE_BATTLE"));      \
    }

 
 
#define SOUL_MARK_HOOKS(id, enter_fn, exit_fn)                                      \
    namespace {                                                                     \
    [[maybe_unused]] const bool kSoulHookReg_##id =                                 \
        ::plugin_reg::add_soul_hook((id), ::SoulMarkHooks{(enter_fn), (exit_fn)},   \
            ::id_collision::source_of(__FILE__, __LINE__, "SOUL_MARK_HOOKS"));      \
    }

 
 
 
inline std::string effectIdToFunctionName(const std::string& category, int id) {
    return "effect_" + category + "_" + std::to_string(id);
}

 
constexpr const char* kSoulMarkPluginInitFn = "soulmark_plugin_register";
constexpr const char* kSkillPluginInitFn = "skill_plugin_register";

#endif  