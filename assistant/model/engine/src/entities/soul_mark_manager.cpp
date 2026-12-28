#include <entities/soul_mark_manager.h>

#include <effects/display_registry.h>
#include <utils/registration_arbiter.h>
#include <entities/soul_mark.h>
#include <effects/continuousEffect.h>
#include <fsm/battleContext.h>
#include <utils/dynamic_library.h>
#include <plugin/plugin_interface.h>
#include <plugin/core_api.h>

#include <dirent.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <mutex>
#include <shared_mutex>
#include <vector>

#if defined(_WIN32) || defined(_WIN64)
#endif

namespace {

#if defined(_WIN32) || defined(_WIN64)
bool has_dynamic_library_extension(const std::string& filename) {
    constexpr const char* kExt = ".dll";
    return filename.size() >= std::strlen(kExt)
        && filename.compare(filename.size() - std::strlen(kExt), std::strlen(kExt), kExt) == 0;
}
#elif defined(__APPLE__)
bool has_dynamic_library_extension(const std::string& filename) {
    constexpr std::array<const char*, 2> kExts = {".dylib", ".so"};
    for (const char* ext : kExts) {
        if (filename.size() >= std::strlen(ext)
            && filename.compare(filename.size() - std::strlen(ext), std::strlen(ext), ext) == 0) {
            return true;
        }
    }
    return false;
}
#else
bool has_dynamic_library_extension(const std::string& filename) {
    constexpr const char* kExt = ".so";
    return filename.size() >= std::strlen(kExt)
        && filename.compare(filename.size() - std::strlen(kExt), std::strlen(kExt), kExt) == 0;
}
#endif

}  

SoulMarkManager& SoulMarkManager::getInstance(const std::string& lib_dir) {
    static SoulMarkManager instance;
    instance.ensureInitialized(lib_dir);
    return instance;
}

void SoulMarkManager::ensureInitialized(const std::string& lib_dir) {
    if (initialized_) {
        return;
    }

    std::unique_lock<std::shared_mutex> write_lock(cache_mutex_);
     
    if (initialized_) {
        return;
    }

    if (lib_dir.empty()) {
        initialized_ = true;
        return;
    }

     
    struct LibAndFn {
        DynamicLibrary lib;
        PluginRegisterFn reg_fn;
    };
    std::vector<LibAndFn> pending_libs;

#if defined(_WIN32) || defined(_WIN64)
    WIN32_FIND_DATAA find_data;
    std::string search_path = lib_dir + "\\*";
    HANDLE hFind = FindFirstFileA(search_path.c_str(), &find_data);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            std::string filename = find_data.cFileName;
            if (filename != "." && filename != "..") {
                if (!has_dynamic_library_extension(filename)) {
                    continue;
                }
                std::string full_path = lib_dir + "\\" + filename;
                DynamicLibrary lib(full_path);
                if (lib.isLoaded()) {
                    DLSymbol symbol = lib.getSymbol(kSoulMarkPluginInitFn);
                    if (symbol) {
                        pending_libs.push_back({std::move(lib), reinterpret_cast<PluginRegisterFn>(symbol)});
                    } else {
                        loaded_libraries_.push_back(std::move(lib));
                    }
                }
            }
        } while (FindNextFileA(hFind, &find_data));
        FindClose(hFind);
    }
#else
    DIR* dir = opendir(lib_dir.c_str());
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string filename = entry->d_name;
            if (filename == "." || filename == "..") {
                continue;
            }
            if (!has_dynamic_library_extension(filename)) {
                continue;
            }
            std::string full_path = lib_dir + "/" + filename;
            DynamicLibrary lib(full_path);
            if (lib.isLoaded()) {
                DLSymbol symbol = lib.getSymbol(kSoulMarkPluginInitFn);
                if (symbol) {
                    pending_libs.push_back({std::move(lib), reinterpret_cast<PluginRegisterFn>(symbol)});
                } else {
                    loaded_libraries_.push_back(std::move(lib));
                }
            }
        }
        closedir(dir);
    }
#endif

     
    write_lock.unlock();

     
    for (auto& lib_fn : pending_libs) {
        PluginInitApi init{this, &core_api()};
        lib_fn.reg_fn(&init);
        loaded_libraries_.push_back(std::move(lib_fn.lib));
    }

     
    write_lock.lock();
    initialized_ = true;
}

void SoulMarkManager::loadFromDynamicLibraries(const std::string& lib_dir) {
     
#if defined(_WIN32) || defined(_WIN64)
    WIN32_FIND_DATAA find_data;
    std::string search_path = lib_dir + "\\*";
    HANDLE hFind = FindFirstFileA(search_path.c_str(), &find_data);

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            std::string filename = find_data.cFileName;
            if (filename != "." && filename != "..") {
                if (!has_dynamic_library_extension(filename)) {
                    continue;
                }
                std::string full_path = lib_dir + "\\" + filename;
                DynamicLibrary lib(full_path);
                if (lib.isLoaded()) {
                     
                    DLSymbol symbol = lib.getSymbol(kSoulMarkPluginInitFn);
                    if (symbol) {
                        auto register_fn = reinterpret_cast<PluginRegisterFn>(symbol);
                        PluginInitApi init{this, &core_api()};
                        register_fn(&init);   
                    }
                     
                    loaded_libraries_.push_back(std::move(lib));
                }
            }
        } while (FindNextFileA(hFind, &find_data));
        FindClose(hFind);
    }
#else
    DIR* dir = opendir(lib_dir.c_str());
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != nullptr) {
            std::string filename = entry->d_name;
            if (filename == "." || filename == "..") {
                continue;
            }
            if (!has_dynamic_library_extension(filename)) {
                continue;
            }
            std::string full_path = lib_dir + "/" + filename;
            DynamicLibrary lib(full_path);
            if (lib.isLoaded()) {
                 
                DLSymbol symbol = lib.getSymbol(kSoulMarkPluginInitFn);
                if (symbol) {
                    auto register_fn = reinterpret_cast<PluginRegisterFn>(symbol);
                    PluginInitApi init{this, &core_api()};
                    register_fn(&init);   
                }
                 
                loaded_libraries_.push_back(std::move(lib));
            }
        }
        closedir(dir);
    }
#endif
}

EffectFn SoulMarkManager::getEffectFunc(int soulmarkId) {
    {
        std::shared_lock<std::shared_mutex> read_lock(cache_mutex_);
        auto it = effect_cache_.find(soulmarkId);
        if (it != effect_cache_.end()) {
            return it->second.fn;
        }
    }
     
    return &SoulMarkManager::noop_effect;
}

void SoulMarkManager::registerEffect(int soulmarkId, EffectFn effect,
                                      const std::string& source) {
    id_collision::instance().record(id_collision::Category::SoulMarkEffect, soulmarkId,
        source.empty() ? "SoulMarkManager::registerEffect [manual]" : source);
    std::unique_lock<std::shared_mutex> write_lock(cache_mutex_);
    auto it = effect_cache_.find(soulmarkId);
    if (it == effect_cache_.end()) {
        effect_cache_.emplace(soulmarkId, SoulFnRegistration{effect, source});
    } else if (effect == nullptr) {
        it->second = SoulFnRegistration{nullptr, {}};    
    } else if (it->second.fn == nullptr
               || registration_arbiter::should_replace(it->second.source, source)) {
        it->second = SoulFnRegistration{effect, source};    
    }
}

void SoulMarkManager::registerSoulMark(int soulmark_id, EffectFn effect_fn,
                                        const std::string& source) {
     
     
    registerEffect(soulmark_id, effect_fn, source);
}

void SoulMarkManager::registerSoulMarkProgram(int soulmark_id,
                                              const std::vector<SoulMarkNodeRef>& nodes,
                                              const std::string& source) {
    id_collision::instance().record(id_collision::Category::SoulMarkProgram, soulmark_id,
                                    source);
    std::unique_lock<std::shared_mutex> write_lock(cache_mutex_);
    program_cache_[soulmark_id] = nodes;
}

const std::vector<SoulMarkNodeRef>* SoulMarkManager::getSoulMarkProgram(int soulmarkId) const {
    std::shared_lock<std::shared_mutex> read_lock(cache_mutex_);
     
     
    auto it = program_cache_.find(soulmarkId == 2367 ? 1800060 : soulmarkId);
    if (it == program_cache_.end()) {
        return nullptr;
    }
    return &it->second;
}

void SoulMarkManager::registerSoulMarkHooks(int soulmark_id, const SoulMarkHooks& hooks,
                                             const std::string& source) {
     
    id_collision::instance().record(id_collision::Category::SoulMarkHook, soulmark_id,
                                    source);
    std::unique_lock<std::shared_mutex> write_lock(cache_mutex_);
    hooks_cache_[soulmark_id] = hooks;
}

const SoulMarkHooks* SoulMarkManager::getSoulMarkHooks(int soulmarkId) const {
    std::shared_lock<std::shared_mutex> read_lock(cache_mutex_);
    auto it = hooks_cache_.find(soulmarkId);
    if (it == hooks_cache_.end()) {
        return nullptr;
    }
    return &it->second;
}

void SoulMarkManager::registerSkillEffect(int effect_id, EffectFn effect_fn,
                                        const std::string& source) {
     
     
    (void)effect_id;
    (void)effect_fn;
    (void)source;
}

void SoulMarkManager::registerSoulMarks(
    const std::vector<std::pair<int, EffectFn>>& soulmarks) {
    for (const auto& [id, fn] : soulmarks) {
        registerEffect(id, fn, "SoulMarkManager::registerSoulMarks [batch]");
    }
}

void SoulMarkManager::registerSkillEffects(
    const std::vector<std::pair<int, EffectFn>>& effects) {
     
    (void)effects;
}

void SoulMarkManager::registerUnitAdmission(UnitAdmissionFn fn) {
     
    add_unit_admission(fn);
}

void SoulMarkManager::registerSoulMarkPreBattle(int soulmark_id, PreBattlePhase phase,
                                                PreBattlePatchFn fn,
                                                const std::string& source) {
     
     
     
     
    id_collision::instance().record(id_collision::Category::PreBattlePatch, soulmark_id,
                                    source, static_cast<int>(phase));
    pre_battle_patches_.push_back(PreBattlePatchEntry{soulmark_id, phase, fn, source});
}

void SoulMarkManager::registerStorageDisplay(const StorageDisplaySpec& spec) {
    display_reg::DisplayRegistry::instance().register_storage(spec);
}

void SoulMarkManager::registerMarkType(const MarkTypeSpec& spec) {
    display_reg::DisplayRegistry::instance().register_mark_type(spec);
}

void SoulMarkManager::registerCarryEffect(int effect_id, CarryEffectFn fn,
                                          const std::string& source) {
     
     
    EffectFactory::getInstance().registerCarryEffect(effect_id, fn, source);
}

void SoulMarkManager::run_pre_battle_patches(BattleContext* ctx, PreBattlePhase phase) {
    if (!ctx || pre_battle_patches_.empty()) {
        return;
    }
     
     
    for (int side = 0; side < 2; ++side) {
        for (int slot = 0; slot < 6; ++slot) {
            const ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
            if (pet.soulMark.id <= 0) {
                continue;
            }
            for (const PreBattlePatchEntry& entry : pre_battle_patches_) {
                if (entry.soulmark_id == pet.soulMark.id && entry.phase == phase) {
                    entry.fn(ctx, side, slot);
                }
            }
        }
    }
}

size_t SoulMarkManager::getLoadedLibraryCount() const {
    return loaded_libraries_.size();
}

std::vector<int> SoulMarkManager::registered_soulmark_ids() const {
     
     
     
    std::shared_lock<std::shared_mutex> read_lock(cache_mutex_);
    std::vector<int> ids;
    ids.reserve(effect_cache_.size() + program_cache_.size() + hooks_cache_.size());
    for (const auto& entry : effect_cache_) {
        ids.push_back(entry.first);
    }
    for (const auto& entry : program_cache_) {
        ids.push_back(entry.first);
    }
    for (const auto& entry : hooks_cache_) {
        ids.push_back(entry.first);
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

namespace {
 
 
 
 
 
 
 
 
 
EffectArgs bind_soulmark_args(const EffectArgs& args, int owner, int host_slot) {
    std::vector<int> merged;
    merged.push_back(owner);
    merged.push_back(1 - owner);
    merged.push_back(host_slot);
    if (args.owned_int_args.size() >= 2) {
        for (std::size_t i = 2; i < args.owned_int_args.size(); ++i) {
            merged.push_back(args.owned_int_args[i]);
        }
    }
    return EffectArgs(std::move(merged));
}

 
 
 
 
EffectResult soulmark_updater_refresh(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int mark_id = args.int_args[1];
    if (owner < 0 || owner > 1 || mark_id <= 0) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, mark_id);
    if (slot < 0) {
        return EffectResult::kOk;   
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    host.soulMark.register_soul_effect(ctx, owner,  slot == ctx->on_stage[owner],
                                        slot);
    return EffectResult::kOk;
}
}  

 
 
 
void SoulMark::register_updater(BattleContext* context, int owner) {
    if (!context || owner < 0 || owner > 1 || !has_program_) {
        return;
    }
    Effect wrapper(id, 0, owner,  -1,
                   EffectArgs(std::vector<int>{owner, id}), &soulmark_updater_refresh);
    auto ce = std::make_unique<ContinuousEffect>(
        wrapper, State::BATTLE_ROUND_COMPLETION, owner,  -1, context->roundCount
    );
    ce->source_id_ = id;    
    ce->scope_ = EffectScope::TEAM;   
    context->updater_effects.register_effect(State::BATTLE_ROUND_COMPLETION, owner,
                                             std::move(ce), context->round_effect_valid_id[owner]);
}

 
 
 
 
 
void SoulMark::activate_soul_mark(BattleContext* context, int owner, bool owner_on_stage,
                                  int host_slot, bool switched_in) {
    if (!context || owner < 0 || owner > 1) {
        return;
    }
     
     
     
     
    register_soul_effect(context, owner, owner_on_stage, host_slot);

    if (has_program_) {
        for (const auto& node : program_) {
             
            if (node.boss_invalid && context->is_boss_challenge) {
                continue;
            }
             
             
            const bool scope_live = (node.scope == SoulScope::ROSTER) || owner_on_stage;
            const bool missed_entry_bucket = switched_in && node.scope == SoulScope::STAGE
                && node.trigger_state == State::OPERATION_ENTER_EXIT_STAGE;
            if ((node.early || missed_entry_bucket) && node.effect_fn && scope_live) {
                node.effect_fn(context, bind_soulmark_args(args, owner, host_slot));
            }
        }
        if (hooks_.on_enter) {
            hooks_.on_enter(context, owner);
        }
        return;
    }
    if (!effect) {
        return;
    }
     
    effect(context, bind_soulmark_args(args, owner, host_slot));
}

 
 
 
 
 
void SoulMark::retrigger_entrance(BattleContext* context, int owner, int host_slot) {
    if (!context || owner < 0 || owner > 1 || host_slot < 0 || host_slot > 5) {
        return;
    }
    if (!has_program_) {
        return;   
    }
    const bool owner_on_stage = context->on_stage[owner] == host_slot;
    for (const auto& node : program_) {
        if (node.boss_invalid && context->is_boss_challenge) {
            continue;
        }
        const bool scope_live = (node.scope == SoulScope::ROSTER) || owner_on_stage;
        if (node.early && node.effect_fn && scope_live) {
            node.effect_fn(context, bind_soulmark_args(args, owner, host_slot));
        }
    }
    if (hooks_.on_enter) {
        hooks_.on_enter(context, owner);
    }
}

 
 
 
void SoulMark::deactivate_soul_mark(BattleContext* context, int owner) {
    if (!context || owner < 0 || owner > 1) {
        return;
    }
     
     
    window_anchor_round_.clear();
    if (hooks_.on_exit) {
        hooks_.on_exit(context, owner);
    }
}

 
 
 
 
 
 
void SoulMark::register_soul_effect(BattleContext* context, int owner, bool owner_on_stage,
                                    int host_slot) {
    if (!context || owner < 0 || owner > 1) {
        return;
    }
    if (has_program_) {
        for (std::size_t node_idx = 0; node_idx < program_.size(); ++node_idx) {
            const SoulMarkNodeRef& node = program_[node_idx];
            if (!node.effect_fn) {
                continue;
            }
             
             
            if (node.boss_invalid && context->is_boss_challenge) {
                continue;
            }
            const bool is_roster = (node.scope == SoulScope::ROSTER);
            if (!is_roster && !owner_on_stage) {
                continue;   
            }
             
             
             
             
            int node_duration = -1;
            if (node.duration_rounds > 0) {
                const auto anchor_it =
                    window_anchor_round_.find(static_cast<int>(node_idx));
                const int anchor = (anchor_it != window_anchor_round_.end())
                                       ? anchor_it->second
                                       : context->roundCount;
                if (anchor_it == window_anchor_round_.end()) {
                    window_anchor_round_.emplace(static_cast<int>(node_idx), anchor);
                }
                const int remaining = anchor + node.duration_rounds - context->roundCount;
                if (remaining <= 0) {
                    continue;    
                }
                node_duration = remaining;
            }
             
             
             
             
             
            const int node_effect_id = id * 100 + static_cast<int>(node_idx);
            Effect wrapper(node_effect_id, 0, owner,  -1,
                           bind_soulmark_args(args, owner, host_slot), node.effect_fn);
            auto ce = std::make_unique<ContinuousEffect>(
                wrapper, node.trigger_state, owner, node_duration, context->roundCount
            );
            ce->source_id_ = id;
            ce->soul_host_slot_ = host_slot;
             
            ce->scope_ = is_roster ? EffectScope::TEAM : EffectScope::ON_STAGE;
            ce->once_ = node.once;
            context->register_soulmark_effect(node.trigger_state, owner, std::move(ce));
        }
        return;
    }
    if (!effect) {
        return;
    }
    Effect wrapper(id, 0, owner,  -1, bind_soulmark_args(args, owner, host_slot), effect);
    auto ce = std::make_unique<ContinuousEffect>(
        wrapper, State::BATTLE_ROUND_START, owner,  -1, context->roundCount
    );
    ce->source_id_ = id;
    ce->scope_ = EffectScope::ON_STAGE;
    context->register_soulmark_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
}
