 
 
 
 

#include "common.h"

 
extern "C" void suit_plugin_register(void* api) {
     
    suit_reg::SuitPluginApi* init = static_cast<suit_reg::SuitPluginApi*>(api);
    if (!init || !init->core) {
        return;   
    }
    verify_plugin_abi(init->core);   
    g_core = init->core;
    suit_reg::flush(api);
}
