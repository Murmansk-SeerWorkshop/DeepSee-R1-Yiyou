#include <utils/sbs_rand.h>
#include <utils/registration_arbiter.h>
#include <effects/effect.h>

#include <effects/display_registry.h>
#include <fsm/battleContext.h>
#include <plugin/plugin_interface.h>
#include <plugin/core_api.h>

#include <cstdlib>
#include <algorithm>
#include <array>
#include <cstring>
#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <unordered_set>

#if defined(_WIN32) || defined(_WIN64)
    #include <windows.h>
#endif

#if !defined(_WIN32) && !defined(_WIN64)
    #include <dirent.h>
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
    constexpr std::array<const char*, 1> kExts = {".so"};
    for (const char* ext : kExts) {
        if (filename.size() >= std::strlen(ext)
            && filename.compare(filename.size() - std::strlen(ext), std::strlen(ext), ext) == 0) {
            return true;
        }
    }
    return false;
}
#endif

}  

EffectFactory::EffectFactory() : initialized_(false) {
}

void EffectFactory::init() {
     
     
}

EffectFactory& EffectFactory::instance() {
    static EffectFactory registry;
    return registry;
}

EffectFactory& EffectFactory::getInstance(const std::string& lib_dir) {
    auto& registry = instance();
    registry.ensureInitialized(lib_dir);
    return registry;
}

void EffectFactory::ensureInitialized(const std::string& lib_dir) {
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
                    DLSymbol symbol = lib.getSymbol(kSkillPluginInitFn);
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
                DLSymbol symbol = lib.getSymbol(kSkillPluginInitFn);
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

void EffectFactory::loadFromDynamicLibraries(const std::string& lib_dir) {
     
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
                     
                    DLSymbol symbol = lib.getSymbol(kSkillPluginInitFn);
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
                 
                DLSymbol symbol = lib.getSymbol(kSkillPluginInitFn);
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

Effect EffectFactory::getEffect(int id, EffectArgs args) {
    EffectFn fn = nullptr;
    {
        std::shared_lock<std::shared_mutex> read_lock(cache_mutex_);
        auto it = effect_cache_.find(id);
        if (it != effect_cache_.end()) {
            fn = it->second.fn;
        }
    }

     
     
     
     
     
     
     
    if (fn == nullptr && !find_carry_effect(id)) {
        static std::mutex missing_mutex;
        static std::unordered_set<int> missing_reported;
        std::lock_guard<std::mutex> guard(missing_mutex);
        if (missing_reported.insert(id).second) {
            std::cerr << "[effect] 未注册的 effect id = " << id
                      << "（数据引用了它，但没有插件实现它）——效果将被静默跳过" << std::endl;
        }
    }
    Effect effect(id, 0, 0, 0, std::move(args), fn);
    return effect;
}

EffectPtr EffectFactory::createEffect(int id, EffectArgs args) {
    Effect effect = getEffect(id, std::move(args));
    if (effect.logic == nullptr) {
        return nullptr;
    }
    return std::make_shared<Effect>(effect);
}

bool EffectFactory::no_confilict(int id1, int id2) {
    if ((id1 == 0 && id2 == 1) || (id1 == 1 && id2 == 0)) {
        return false;
    }
    return true;
}

void EffectFactory::registerEffect(int effectId, EffectFn effect,
                                   const std::string& source) {
    register_effect(effectId, effect, source, BattleCallbackCopy::Unverified);
}

void EffectFactory::register_effect(int effect_id, EffectFn fn, const std::string& source,
                                    BattleCallbackCopy copy) {
    id_collision::instance().record(id_collision::Category::SkillEffect, effect_id,
        source.empty() ? "EffectFactory::registerEffect [manual]" : source);
    std::unique_lock<std::shared_mutex> write_lock(cache_mutex_);
    auto it = effect_cache_.find(effect_id);
    const EffectFnRegistration entry{fn, source, fn ? copy : BattleCallbackCopy::Unverified};
    if (it == effect_cache_.end()) {
        effect_cache_.emplace(effect_id, entry);
    } else if (fn == nullptr) {
         
         
        it->second = {};
    } else if (it->second.fn == nullptr
               || registration_arbiter::should_replace(it->second.source, source)) {
         
        it->second = entry;
    }
     
}

bool EffectFactory::is_clone_audited(const Effect& effect) {
    if (!effect.logic) return false;
    const auto& registry = instance();
    std::shared_lock<std::shared_mutex> lock(registry.cache_mutex_);
    const auto it = registry.effect_cache_.find(effect.id);
    return it != registry.effect_cache_.end() && it->second.fn == effect.logic &&
           it->second.copy == BattleCallbackCopy::Audited;
}

void EffectFactory::registerSoulMark(int soulmark_id, EffectFn effect_fn,
                                  const std::string& source) {
     
    (void)soulmark_id;
    (void)effect_fn;
    (void)source;
}

void EffectFactory::registerSoulMarkProgram(
    int soulmark_id, const std::vector<SoulMarkNodeRef>& nodes,
    const std::string& source) {
     
    (void)soulmark_id;
    (void)nodes;
    (void)source;
}

void EffectFactory::registerSkillEffect(int effect_id, EffectFn effect_fn,
                                    const std::string& source) {
    register_effect(effect_id, effect_fn, source, BattleCallbackCopy::Unverified);
}

void EffectFactory::registerAuditedSkillEffect(int effect_id, EffectFn effect_fn,
                                              const std::string& source) {
    register_effect(effect_id, effect_fn, source, BattleCallbackCopy::Audited);
}

void EffectFactory::registerSoulMarks(
    const std::vector<std::pair<int, EffectFn>>& soulmarks) {
     
    (void)soulmarks;
}

void EffectFactory::registerSkillEffects(
    const std::vector<std::pair<int, EffectFn>>& effects) {
    for (const auto& [id, fn] : effects) {
        registerEffect(id, fn, "EffectFactory::registerSkillEffects [batch]");
    }
}

void EffectFactory::registerStorageDisplay(const StorageDisplaySpec& spec) {
    display_reg::DisplayRegistry::instance().register_storage(spec);
}

void EffectFactory::registerMarkType(const MarkTypeSpec& spec) {
    display_reg::DisplayRegistry::instance().register_mark_type(spec);
}

void EffectFactory::registerUnitAdmission(UnitAdmissionFn fn) {
     
    add_unit_admission(fn);
}

void EffectFactory::registerCarryEffect(int effect_id, CarryEffectFn fn,
                                        const std::string& source) {
     
     
     
    id_collision::instance().record(id_collision::Category::CarryEffect, effect_id,
                                    source);
    carry_effects_[effect_id] = fn;
}

CarryEffectFn EffectFactory::find_carry_effect(int effect_id) const {
    const auto it = carry_effects_.find(effect_id);
    return it != carry_effects_.end() ? it->second : nullptr;
}

std::vector<int> EffectFactory::registered_effect_ids() const {
     
     
    std::shared_lock<std::shared_mutex> read_lock(cache_mutex_);
    std::vector<int> ids;
    ids.reserve(effect_cache_.size() + carry_effects_.size());
    for (const auto& entry : effect_cache_) {
        ids.push_back(entry.first);
    }
    for (const auto& entry : carry_effects_) {
        ids.push_back(entry.first);
    }
    std::sort(ids.begin(), ids.end());
    ids.erase(std::unique(ids.begin(), ids.end()), ids.end());
    return ids;
}

void EffectFactory::registerSoulMarkPreBattle(int soulmark_id, PreBattlePhase phase,
                                              PreBattlePatchFn fn,
                                              const std::string& source) {
     
     
     
    id_collision::instance().record(id_collision::Category::PreBattlePatch, soulmark_id,
                                    source, static_cast<int>(phase));
    pre_battle_patches_.push_back(PreBattlePatchEntry{soulmark_id, phase, fn, source});
}

void EffectFactory::run_pre_battle_patches(BattleContext* ctx, PreBattlePhase phase) {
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

size_t EffectFactory::getLoadedLibraryCount() const {
    return loaded_libraries_.size();
}