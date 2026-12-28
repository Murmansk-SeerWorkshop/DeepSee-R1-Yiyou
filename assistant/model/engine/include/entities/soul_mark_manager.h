#ifndef SOUL_MARK_MANAGER_H
#define SOUL_MARK_MANAGER_H

#include <unordered_map>
#include <shared_mutex>
#include <string>
#include <vector>
#include <memory>

#include <effects/effect.h>
#include <plugin/plugin_interface.h>
#include <utils/dynamic_library.h>

 
class SoulMarkManager : public IEffectRegistry {
public:
     
     
     
    static SoulMarkManager& getInstance(const std::string& lib_dir = "");

     
    EffectFn getEffectFunc(int soulmarkId);

     
    void registerSoulMark(int soulmark_id, EffectFn effect_fn,
                          const std::string& source = {}) override;
    void registerSoulMarkProgram(int soulmark_id,
                                 const std::vector<SoulMarkNodeRef>& nodes,
                                 const std::string& source = {}) override;
     
    void registerSoulMarkHooks(int soulmark_id, const SoulMarkHooks& hooks,
                               const std::string& source = {}) override;
    void registerSkillEffect(int effect_id, EffectFn effect_fn,
                            const std::string& source = {}) override;
    void registerSoulMarks(
        const std::vector<std::pair<int, EffectFn>>& soulmarks) override;
    void registerSkillEffects(
        const std::vector<std::pair<int, EffectFn>>& effects) override;

     
    void registerUnitAdmission(UnitAdmissionFn fn) override;

     
     
    void registerSoulMarkPreBattle(int soulmark_id, PreBattlePhase phase,
                                   PreBattlePatchFn fn,
                                   const std::string& source = {}) override;

     
     
     
    void registerCarryEffect(int effect_id, CarryEffectFn fn,
                             const std::string& source = {}) override;
     
     
    void registerStorageDisplay(const StorageDisplaySpec& spec) override;
    void registerMarkType(const MarkTypeSpec& spec) override;

     
     
    void run_pre_battle_patches(BattleContext* ctx, PreBattlePhase phase);

     
    void registerEffect(int soulmarkId, EffectFn effect, const std::string& source = {});

     
    const std::vector<SoulMarkNodeRef>* getSoulMarkProgram(int soulmarkId) const;

     
    const SoulMarkHooks* getSoulMarkHooks(int soulmarkId) const;

     
    bool isInitialized() const { return initialized_; }

     
    size_t getLoadedLibraryCount() const;

     
    std::vector<int> registered_soulmark_ids() const;

private:
    SoulMarkManager() = default;
    ~SoulMarkManager() = default;

     
    void loadFromDynamicLibraries(const std::string& lib_dir);

     
    void ensureInitialized(const std::string& lib_dir);

    static EffectResult noop_effect(BattleContext* context, const EffectArgs& args) {
        (void)context;
        (void)args;
        return EffectResult::kOk;
    }

     
    struct SoulFnRegistration {
        EffectFn fn = nullptr;
        std::string source;
    };
    std::unordered_map<int, SoulFnRegistration> effect_cache_;
     
    std::unordered_map<int, std::vector<SoulMarkNodeRef>> program_cache_;
     
    std::unordered_map<int, SoulMarkHooks> hooks_cache_;
     
    std::vector<PreBattlePatchEntry> pre_battle_patches_;
    mutable std::shared_mutex cache_mutex_;

     
    std::vector<DynamicLibrary> loaded_libraries_;

     
    bool initialized_ = false;

     
    SoulMarkManager(const SoulMarkManager&) = delete;
    SoulMarkManager& operator=(const SoulMarkManager&) = delete;
};

#endif  