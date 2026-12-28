#ifndef DYNAMIC_LIBRARY_H
#define DYNAMIC_LIBRARY_H

#include <string>
#include <vector>
#include <unordered_map>
#include <functional>

 
#if defined(_WIN32) || defined(_WIN64)
    #define PLATFORM_DL_EXT ".dll"
    #define PLATFORM_PATH_SEP "\\"

    #include <windows.h>

    using DLHandle = HMODULE;
    using DLSymbol = FARPROC;

    #define DL_OPEN(path) LoadLibraryA(path)
    #define DL_CLOSE(handle) FreeLibrary(handle)
    #define DL_SYM(handle, name) GetProcAddress(handle, name)
    #define DL_ERROR() std::string(GetLastError() ? "LoadLibrary failed" : "GetProcAddress failed")

#else
    #define PLATFORM_DL_EXT ".so"
    #define PLATFORM_PATH_SEP "/"

    #include <dlfcn.h>

    using DLHandle = void*;
    using DLSymbol = void*;

    #define DL_OPEN(path) dlopen(path, RTLD_NOW)
    #define DL_CLOSE(handle) dlclose(handle)
    #define DL_SYM(handle, name) dlsym(handle, name)
    #define DL_ERROR() std::string(dlerror() ? dlerror() : "dlsym failed")

#endif

 
class EffectFactory;
class SoulMarkManager;

 
class DynamicLibrary {
public:
    explicit DynamicLibrary(const std::string& path);
    ~DynamicLibrary();

     
    DynamicLibrary(const DynamicLibrary&) = delete;
    DynamicLibrary& operator=(const DynamicLibrary&) = delete;

     
    DynamicLibrary(DynamicLibrary&& other) noexcept;
    DynamicLibrary& operator=(DynamicLibrary&& other) noexcept;

    bool isLoaded() const { return handle_ != nullptr; }
    const std::string& path() const { return path_; }

     
    DLSymbol getSymbol(const char* name);

     
    bool hasSymbol(const char* name);

     
    const std::string& error() const { return error_; }

private:
    std::string path_;
    DLHandle handle_;
    std::string error_;
};

 
class DynamicLibraryLoader {
public:
    DynamicLibraryLoader() = default;

     
     
     
    int loadFromDirectory(const std::string& dir_path,
                          const std::string& extension = PLATFORM_DL_EXT);

     
    const std::vector<DynamicLibrary>& libraries() const { return libraries_; }

     
     
    DynamicLibrary* findLibraryWithSymbol(const char* symbol_name);

     
    template<typename InitFn>
    bool callInitFunction(const std::string& lib_path, const char* fn_name, InitFn fn) {
        for (auto& lib : libraries_) {
            if (lib.path() == lib_path || lib.path().find(lib_path) != std::string::npos) {
                DLSymbol symbol = lib.getSymbol(fn_name);
                if (symbol) {
                    auto init_fn = reinterpret_cast<InitFn>(symbol);
                    init_fn();
                    return true;
                }
            }
        }
        return false;
    }

private:
    std::vector<DynamicLibrary> libraries_;
    std::unordered_map<std::string, DynamicLibrary*> symbol_to_library_;
};

#endif  