#pragma once
#include <plugin/plugin_interface.h>
#include <cstdio>

 
namespace ade_b37e2c67 {
inline bool decodeInt(const std::any& item,DecodedValue& out) {
    auto v=std::any_cast<int>(&item);
    if(!v)return false;
    std::snprintf(out.text,sizeof(out.text),"%d",*v);
    return true;
}
}
#define ade_6fe4b5df_DISPLAY_INT(key,label) \
    namespace { const bool display##key = ::plugin_reg::add_storage_display( \
        {key,label,"int",::ade_b37e2c67::decodeInt}, \
        ::id_collision::source_of(__FILE__,__LINE__,"STATE_DISPLAY")); }
