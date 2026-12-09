#include "config.h"
#include "core.h"
#include "logger.h"

#include <wups.h>

/**
    Mandatory plugin information.
    If not set correctly, the loader will refuse to use the plugin.
**/
WUPS_PLUGIN_NAME(APP_NAME);
WUPS_PLUGIN_DESCRIPTION("Automatically change resolution based on title ID");
WUPS_PLUGIN_VERSION("v0.1");
WUPS_PLUGIN_AUTHOR("fengb");
WUPS_PLUGIN_LICENSE("BSD");

/**
    All of this defines can be used in ANY file.
    It's possible to split it up into multiple files.

**/

WUPS_USE_WUT_DEVOPTAB();    // Use the wut devoptabs
WUPS_USE_STORAGE(APP_NAME); // Unique id for the storage api

/**
    Gets called ONCE when the plugin was loaded.
**/
INITIALIZE_PLUGIN() {
    // Logging only works when compiled with `make DEBUG=1`. See the README for
    // more information.
    initLogging();

    core_init();
    config_init();

    deinitLogging();
}

/**
    Gets called when the plugin will be unloaded.
**/
DEINITIALIZE_PLUGIN() {
    core_deinit();
    DEBUG_FUNCTION_LINE("DEINITIALIZE_PLUGIN of " APP_NAME);
}

/**
    Gets called when an application starts.
**/
ON_APPLICATION_START() {
    initLogging();

    uint32_t resolution = config_load_resolution(0);
    core_apply_resolution(resolution);

    DEBUG_FUNCTION_LINE("ON_APPLICATION_START of " APP_NAME);
}

/**
 * Gets called when an application actually ends
 */
ON_APPLICATION_ENDS() { deinitLogging(); }

/**
    Gets called when an application request to exit.
**/
ON_APPLICATION_REQUESTS_EXIT() {
    DEBUG_FUNCTION_LINE_INFO("ON_APPLICATION_REQUESTS_EXIT of " APP_NAME);
}

DECL_FUNCTION(void, GX2CopyColorBufferToScanBuffer,
              const GX2ColorBuffer *buffer, GX2ScanTarget scanTarget) {
    core_record_resolution(buffer, scanTarget);
    real_GX2CopyColorBufferToScanBuffer(buffer, scanTarget);
}

WUPS_MUST_REPLACE(GX2CopyColorBufferToScanBuffer, WUPS_LOADER_LIBRARY_GX2,
                  GX2CopyColorBufferToScanBuffer);
