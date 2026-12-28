 
 
 
 
 

#include "common.h"

 
 
extern "C" void soulmark_plugin_register(void* api) {
     
    PluginInitApi* init = static_cast<PluginInitApi*>(api);
    if (!init || !init->core || !init->registry) {
        return;   
    }
    verify_plugin_abi(init->core);   
    g_core = init->core;
    plugin_reg::flush(init->registry);
}
