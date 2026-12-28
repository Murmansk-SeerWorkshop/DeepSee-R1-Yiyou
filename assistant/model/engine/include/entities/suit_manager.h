#ifndef SUIT_MANAGER_H
#define SUIT_MANAGER_H

#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <effects/effect.h>
#include <plugin/plugin_interface.h>
#include <plugin/suit_reg.h>
#include <utils/dynamic_library.h>

 
 
 
 
 
 
 
 
 
class SuitManager {
public:
     
     
     
    static SuitManager& getInstance(const std::string& lib_dir = "");

     
     
    void registerSuit(int suit_id, EffectFn fn, const std::string& source = {});
    void registerSuitProgram(int suit_id, const std::vector<SoulMarkNodeRef>& nodes,
                             const std::string& source = {});

     
    const std::vector<SoulMarkNodeRef>* getSuitProgram(int suit_id) const;
    EffectFn getSuitFunc(int suit_id) const;

    bool isInitialized() const { return initialized_; }
    size_t getLoadedLibraryCount() const { return loaded_libraries_.size(); }

     
    std::vector<int> registered_suit_ids() const;

private:
    SuitManager() = default;
    ~SuitManager() = default;

    void ensureInitialized(const std::string& lib_dir);
    void loadFromDynamicLibraries(const std::string& lib_dir);

    static EffectResult noop_effect(BattleContext* context, const EffectArgs& args) {
        (void)context;
        (void)args;
        return EffectResult::kOk;
    }

    struct SuitFnRegistration {
        EffectFn fn = nullptr;
        std::string source;
    };
    std::unordered_map<int, SuitFnRegistration> effect_cache_;
    std::unordered_map<int, std::vector<SoulMarkNodeRef>> program_cache_;
    mutable std::shared_mutex cache_mutex_;

     
    std::vector<DynamicLibrary> loaded_libraries_;
    bool initialized_ = false;

    SuitManager(const SuitManager&) = delete;
    SuitManager& operator=(const SuitManager&) = delete;
};

#endif   
