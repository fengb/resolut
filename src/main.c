#include "utils/logger.h"
#include <avm/tv.h>
#include <coreinit/title.h>
#include <gx2/surface.h>
#include <stdio.h>
#include <stdlib.h>
#include <wups.h>
#include <wups/config/WUPSConfigItemMultipleValues.h>
#include <wups/config/WUPSConfigItemStub.h>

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

static uint32_t sGX2CurrentWidth = 0;
static uint32_t sGX2CurrentHeight = 0;

static AVMTvResolution sDefaultResolution = 0;

static bool sConfigMenuOpen = false;

static ConfigItemMultipleValuesPair sResolutionOptions[] = {
    {0, "System"},
    {1080, "1080"},
    {720, "720"},
    {480, "480"},
};

static WUPSStorageError
WUPSStorageAPI_GetOrCreateSubItem(wups_storage_item parent, const char *key,
                                  wups_storage_item *outItem) {
    WUPSStorageError status = WUPSStorageAPI_GetSubItem(parent, key, outItem);
    if (status != WUPS_STORAGE_ERROR_NOT_FOUND) {
        return status;
    }
    return WUPSStorageAPI_CreateSubItem(parent, key, outItem);
}

static uint32_t LoadResolutionForTitle(uint64_t titleId) {
    char key[32];
    snprintf(key, sizeof(key), "0x%016llX", (unsigned long long)titleId);

    wups_storage_item resolutions;
    if (WUPSStorageAPI_GetOrCreateSubItem(NULL, "resolutions", &resolutions) !=
        WUPS_STORAGE_ERROR_SUCCESS) {
        // TODO: error
        return 0;
    }

    uint32_t value = 0;
    if (WUPSStorageAPI_GetU32(resolutions, key, &value) !=
        WUPS_STORAGE_ERROR_SUCCESS) {
        // TODO: error
        return 0;
    }
    return value;
}

static void SaveResolutionForTitle(uint64_t titleId, uint32_t value) {
    char key[32];
    snprintf(key, sizeof(key), "0x%016llX", (unsigned long long)titleId);

    wups_storage_item resolutions;
    if (WUPSStorageAPI_GetOrCreateSubItem(NULL, "resolutions", &resolutions) !=
        WUPS_STORAGE_ERROR_SUCCESS) {
        // TODO: error
        return;
    }

    if (value == 0) {
        WUPSStorageAPI_DeleteItem(resolutions, key);
    } else {
        WUPSStorageAPI_StoreU32(resolutions, key, value);
    }
    WUPSStorageAPI_SaveStorage(false);
}

static void ApplyResolution(uint32_t value) {
    if (value == 0) {
        if (sDefaultResolution != 0) {
            AVMSetTVScanResolution(sDefaultResolution);
        }
        return;
    }

    AVMTvResolution resolution;
    switch (value) {
    case 1080:
        resolution = AVM_TV_RESOLUTION_1080P;
        break;
    case 720:
        resolution = AVM_TV_RESOLUTION_720P;
        break;
    case 480:
        resolution = AVM_TV_RESOLUTION_480P;
        break;
    default:
        return;
    }
    AVMSetTVScanResolution(resolution);
}

static void ResolutionOptionChanged(ConfigItemMultipleValues *item,
                                    uint32_t newValue) {
    ApplyResolution(newValue);
    SaveResolutionForTitle(OSGetTitleID(), newValue);
}

static void gx2RecordResolution(const GX2ColorBuffer *buffer,
                                GX2ScanTarget scanTarget) {
    if (sConfigMenuOpen || buffer == NULL ||
        !(scanTarget & GX2_SCAN_TARGET_TV)) {
        return;
    }

    sGX2CurrentWidth = buffer->surface.width;
    sGX2CurrentHeight = buffer->surface.height;
}

WUPSConfigAPICallbackStatus
ConfigMenuOpenedCallback(WUPSConfigCategoryHandle root) {
    sConfigMenuOpen = true;

    uint64_t currentTitleId = OSGetTitleID();
    uint32_t selectedResolution = LoadResolutionForTitle(currentTitleId);

    int currentIndex = 0;
    for (int i = 0; i < 4; i++) {
        if (sResolutionOptions[i].value == selectedResolution) {
            currentIndex = i;
            break;
        }
    }

    char linebuf[32];
    snprintf(linebuf, sizeof(linebuf), "<Rendered resolution: %d>",
             sGX2CurrentHeight);

    if (WUPSConfigItemStub_AddToCategory(root, linebuf) !=
        WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to add stub item to root category");
        return WUPSCONFIG_API_CALLBACK_RESULT_ERROR;
    }

    char *identifier = malloc(32);
    snprintf(identifier, 32, "%016llX", currentTitleId);

    WUPSConfigItemMultipleValues_AddToCategory(
        root, identifier, "Output resolution", 0, currentIndex,
        sResolutionOptions, 4, ResolutionOptionChanged);

    return WUPSCONFIG_API_CALLBACK_RESULT_SUCCESS;
}

void ConfigMenuClosedCallback() { sConfigMenuOpen = false; }

/**
    Gets called ONCE when the plugin was loaded.
**/
INITIALIZE_PLUGIN() {
    // Logging only works when compiled with `make DEBUG=1`. See the README for
    // more information.
    initLogging();

    WUPSConfigAPIOptionsV1 configOptions = {.name = APP_NAME};
    if (WUPSConfigAPI_Init(configOptions, ConfigMenuOpenedCallback,
                           ConfigMenuClosedCallback) !=
        WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to init config api");
    }

    AVMGetTVScanMode(&sDefaultResolution);

    WUPSStorageAPI_SaveStorage(false);

    deinitLogging();
}

/**
    Gets called when the plugin will be unloaded.
**/
DEINITIALIZE_PLUGIN() {
    DEBUG_FUNCTION_LINE("DEINITIALIZE_PLUGIN of " APP_NAME);
}

/**
    Gets called when an application starts.
**/
ON_APPLICATION_START() {
    initLogging();

    uint32_t savedResolution = LoadResolutionForTitle(OSGetTitleID());
    ApplyResolution(savedResolution);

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
    gx2RecordResolution(buffer, scanTarget);
    real_GX2CopyColorBufferToScanBuffer(buffer, scanTarget);
}

WUPS_MUST_REPLACE(GX2CopyColorBufferToScanBuffer, WUPS_LOADER_LIBRARY_GX2,
                  GX2CopyColorBufferToScanBuffer);
