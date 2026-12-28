#pragma once
#include <windows.h>
#include <string>
#include <stdexcept>
#include <dirent.h>
// 调用处只传固定的相对资源名。先解 UTF-8，再由 Windows 宽字符 API 解析当前目录。
inline std::wstring wide(const char *s){
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,nullptr,0);
    if(!n)throw std::runtime_error("invalid plugin path");
    std::wstring w(n,0);
    if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s,-1,w.data(),n))
        throw std::runtime_error("invalid plugin path");
    w.resize(n-1);
    return w;
}
inline std::string narrow(const wchar_t *w){
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w,-1,nullptr,0,nullptr,nullptr);
    if(!n)throw std::runtime_error("invalid filename");
    std::string s(n,0);
    WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,w,-1,s.data(),n,nullptr,nullptr);
    s.resize(n-1);
    return s;
}
inline HMODULE plugin_open(const char* name) {
    auto file=wide(name);
    DWORD n=GetFullPathNameW(file.c_str(),0,nullptr,nullptr);
    if(!n)return nullptr;
    std::wstring full(n,0);
    DWORD count=GetFullPathNameW(file.c_str(),n,full.data(),nullptr);
    if(!count || count>=n)return nullptr;
    auto h=LoadLibraryExW(full.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DEFAULT_DIRS|LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
    if(!h)throw std::runtime_error("plugin load failed "+std::string(name)+" "+std::to_string(GetLastError()));
    return h;
}
struct PluginFile { WIN32_FIND_DATAW item{}; std::string cFileName; };
inline HANDLE plugin_first(const char* path,PluginFile* f){
    auto h=FindFirstFileW(wide(path).c_str(),&f->item);
    if(h!=INVALID_HANDLE_VALUE) f->cFileName=narrow(f->item.cFileName);
    return h;
}
inline BOOL plugin_next(HANDLE h,PluginFile* f){
    if(!FindNextFileW(h,&f->item))return FALSE;
    f->cFileName=narrow(f->item.cFileName);
    return TRUE;
}
#define WIN32_FIND_DATAA PluginFile
#define FindFirstFileA plugin_first
#define FindNextFileA plugin_next
#define LoadLibraryA plugin_open
#ifdef SUIT_DIRECTORY
struct PluginDirent { std::string d_name; };
inline PluginDirent* plugin_read(_WDIR* dir){
    auto e=_wreaddir(dir);
    if(!e)return nullptr;
    static thread_local PluginDirent entry;
    entry.d_name=narrow(e->d_name);
    return &entry;
}
#define DIR _WDIR
#define dirent PluginDirent
#define opendir(p) _wopendir(wide(p).c_str())
#define readdir plugin_read
#define closedir _wclosedir
#endif
