#ifndef EFFECT_H
#define EFFECT_H

#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include <cstddef>
#include <memory>
#include <utility>
#include <unordered_map>
#include <shared_mutex>

#include <utils/dynamic_library.h>
#include <plugin/plugin_interface.h>

 
enum class EffectResult : int {
    kOk = 0,
    kSkillInvalid = 1,
    kHitEffectInvalid = 2
};

 
 
 
 
 
 
 
 
 
 
enum class SkillExecResult {
    HIT,
    SKILL_INVALID,
    EFFECT_INVALID,
    INHERENT,
};

 
 
 
 
 
 
struct SkillResolutionFlags {
    bool registerSkillEffects = true;
    bool allowAttackDamagePipeline = true;
};

enum class HitInvalidMode : int {
    kEffectsOnly = 0,
    kFullNull = 1
};

class ParsedEffectProgram;

 
struct ParsedEffectUnitRef {
    std::shared_ptr<const ParsedEffectProgram> program;
    int root_index = -1;
};

struct EffectArgs {
    std::vector<int> owned_int_args;
    std::vector<int> owned_vec_offsets;
    std::vector<int> owned_vec_sizes;
    const int* int_args = nullptr;
    int int_count = 0;
    const int* vec_offsets = nullptr;
    const int* vec_sizes = nullptr;
    int vec_count = 0;
    const void* extra = nullptr;
    ParsedEffectUnitRef parsed_unit;

    EffectArgs() = default;
    explicit EffectArgs(std::vector<int> ints, const void* extra_ = nullptr)
        : owned_int_args(std::move(ints)), extra(extra_) {
        refresh_views();
    }

    EffectArgs(std::vector<int> ints,
               std::vector<int> offsets,
               std::vector<int> sizes,
               const void* extra_ = nullptr)
        : owned_int_args(std::move(ints))
        , owned_vec_offsets(std::move(offsets))
        , owned_vec_sizes(std::move(sizes))
        , extra(extra_) {
        refresh_views();
    }

    EffectArgs(const EffectArgs& other)
        : owned_int_args(other.owned_int_args)
        , owned_vec_offsets(other.owned_vec_offsets)
        , owned_vec_sizes(other.owned_vec_sizes)
        , extra(other.extra)
        , parsed_unit(other.parsed_unit) {
        refresh_views();
    }

    EffectArgs(EffectArgs&& other) noexcept
        : owned_int_args(std::move(other.owned_int_args))
        , owned_vec_offsets(std::move(other.owned_vec_offsets))
        , owned_vec_sizes(std::move(other.owned_vec_sizes))
        , extra(other.extra)
        , parsed_unit(std::exchange(other.parsed_unit, {})) {
        refresh_views();
        other.refresh_views();
    }

    EffectArgs& operator=(const EffectArgs& other) {
        if (this == &other) {
            return *this;
        }
        owned_int_args = other.owned_int_args;
        owned_vec_offsets = other.owned_vec_offsets;
        owned_vec_sizes = other.owned_vec_sizes;
        extra = other.extra;
        parsed_unit = other.parsed_unit;
        refresh_views();
        return *this;
    }

    EffectArgs& operator=(EffectArgs&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        owned_int_args = std::move(other.owned_int_args);
        owned_vec_offsets = std::move(other.owned_vec_offsets);
        owned_vec_sizes = std::move(other.owned_vec_sizes);
        extra = other.extra;
        parsed_unit = std::exchange(other.parsed_unit, {});
        refresh_views();
        other.refresh_views();
        return *this;
    }

    void refresh_views() {
        int_args = owned_int_args.empty() ? nullptr : owned_int_args.data();
        int_count = static_cast<int>(owned_int_args.size());
        vec_offsets = owned_vec_offsets.empty() ? nullptr : owned_vec_offsets.data();
        vec_sizes = owned_vec_sizes.empty() ? nullptr : owned_vec_sizes.data();
        vec_count = static_cast<int>(std::min(owned_vec_offsets.size(), owned_vec_sizes.size()));
    }
};

class BattleContext;
class SbsRng;
class EffectFactory;

using EffectFn = EffectResult (*)(BattleContext*, const EffectArgs&);

class Effect {
public:
     
     
     
     
     
     
     
     
     
     
    Effect(int id, int priority, int owner, int lr, EffectArgs args = {}, EffectFn logic = nullptr)
        : id(id), priority(priority), left_round(lr), owner(owner), description(),
          logic(logic), args(std::move(args)) {}

    int id = 0;
    int priority = 0;
    int left_round = 0;
    int owner = 0;
    std::string description;
     
     
     
    EffectFn logic = nullptr;
    EffectArgs args;

    bool operator<(const Effect& other) const { return priority < other.priority; }
    bool operator==(const Effect& other) const { return id == other.id; }
    bool operator!=(const Effect& other) const { return id != other.id; }
    bool operator>(const Effect& other) const { return priority > other.priority; }
    bool operator==(std::nullptr_t) const { return logic == nullptr; }
    bool operator!=(std::nullptr_t) const { return logic != nullptr; }
};

using EffectPtr = std::shared_ptr<Effect>;

class EffectFactory : public IEffectRegistry {
public:
     
     
     
    static EffectFactory& getInstance(const std::string& lib_dir = "");

    void init();
    Effect getEffect(int id, EffectArgs args = {});
    EffectPtr createEffect(int id, EffectArgs args = {});
    bool no_confilict(int id1, int id2);

     
    void registerSoulMark(int soulmark_id, EffectFn effect_fn,
                          const std::string& source = {}) override;
    void registerSoulMarkProgram(int soulmark_id,
                                 const std::vector<SoulMarkNodeRef>& nodes,
                                 const std::string& source = {}) override;
    void registerSkillEffect(int effect_id, EffectFn effect_fn,
                             const std::string& source = {}) override;
    void registerAuditedSkillEffect(int effect_id, EffectFn effect_fn,
                                    const std::string& source = {}) override;
     
    static bool is_clone_audited(const Effect& effect);
    void registerSoulMarks(
        const std::vector<std::pair<int, EffectFn>>& soulmarks) override;
    void registerSkillEffects(
        const std::vector<std::pair<int, EffectFn>>& effects) override;

     
    void registerUnitAdmission(UnitAdmissionFn fn) override;

     
     
    void registerCarryEffect(int effect_id, CarryEffectFn fn,
                             const std::string& source = {}) override;
     
    void registerStorageDisplay(const StorageDisplaySpec& spec) override;
    void registerMarkType(const MarkTypeSpec& spec) override;
     
    CarryEffectFn find_carry_effect(int effect_id) const;

     
     
    std::vector<int> registered_effect_ids() const;

     
    void registerSoulMarkPreBattle(int soulmark_id, PreBattlePhase phase,
                                   PreBattlePatchFn fn,
                                   const std::string& source = {}) override;
     
     
    void run_pre_battle_patches(BattleContext* ctx, PreBattlePhase phase);

     
    void registerEffect(int effectId, EffectFn effect, const std::string& source = {});

     
    bool isInitialized() const { return initialized_; }

     
    size_t getLoadedLibraryCount() const;

private:
    EffectFactory();
    ~EffectFactory() = default;
    static EffectFactory& instance();

     
    void loadFromDynamicLibraries(const std::string& lib_dir);

     
    void ensureInitialized(const std::string& lib_dir);

    void register_effect(int effect_id, EffectFn fn, const std::string& source,
                         BattleCallbackCopy copy);

     
     
    struct EffectFnRegistration {
        EffectFn fn = nullptr;
        std::string source;
        BattleCallbackCopy copy = BattleCallbackCopy::Unverified;
    };
    std::unordered_map<int, EffectFnRegistration> effect_cache_;
    mutable std::shared_mutex cache_mutex_;

     
    std::map<int, CarryEffectFn> carry_effects_;

     
    std::vector<PreBattlePatchEntry> pre_battle_patches_;

     
    std::vector<DynamicLibrary> loaded_libraries_;

     
    bool initialized_ = false;

     
    EffectFactory(const EffectFactory&) = delete;
    EffectFactory& operator=(const EffectFactory&) = delete;
    EffectFactory(EffectFactory&&) = delete;
    EffectFactory& operator=(EffectFactory&&) = delete;
};

#endif  