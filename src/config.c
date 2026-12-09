#include "config.h"
#include "core.h"
#include "logger.h"

#include <coreinit/title.h>
#include <stdio.h>
#include <stdlib.h>
#include <wups.h>
#include <wups/config/WUPSConfigItemMultipleValues.h>
#include <wups/config/WUPSConfigItemStub.h>

static char s_res_option_sys_buffer[16] = "System (?)";
static char s_res_option_sd_buffer[16] = "SD (480)";

static ConfigItemMultipleValuesPair s_resolution_options[] = {
    {0, s_res_option_sys_buffer},
    {1080, "1080"},
    {720, "720"},
    {480, s_res_option_sd_buffer},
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

static void save_resolution(uint64_t titleId, uint32_t value) {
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

static void ResolutionOptionChanged(ConfigItemMultipleValues *item,
                                    uint32_t newValue) {
    core_apply_resolution(newValue);
    save_resolution(OSGetTitleID(), newValue);
}

static WUPSConfigAPICallbackStatus
ConfigMenuOpenedCallback(WUPSConfigCategoryHandle root) {
    core.disabled++;

    uint64_t title_id = OSGetTitleID();
    uint32_t saved_resolution = config_load_resolution(title_id);

    int selected_index = 0;
    for (int i = 0; i < 4; i++) {
        if (s_resolution_options[i].value == saved_resolution) {
            selected_index = i;
            break;
        }
    }

    char linebuf[64];
    snprintf(linebuf, sizeof(linebuf), "<Rendered resolution: %dx%d>",
             core.render_width, core.render_height);

    if (WUPSConfigItemStub_AddToCategory(root, linebuf) !=
        WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to add stub item to root category");
        return WUPSCONFIG_API_CALLBACK_RESULT_ERROR;
    }

    char *identifier = malloc(32);
    snprintf(identifier, 32, "%016llX", title_id);

    WUPSConfigItemMultipleValues_AddToCategory(
        root, identifier, "Output resolution", 0, selected_index,
        s_resolution_options, 4, ResolutionOptionChanged);

    return WUPSCONFIG_API_CALLBACK_RESULT_SUCCESS;
}

static void ConfigMenuClosedCallback() { core.disabled--; }

void config_init() {
    WUPSConfigAPIOptionsV1 options = {.name = APP_NAME};
    if (WUPSConfigAPI_Init(options, ConfigMenuOpenedCallback,
                           ConfigMenuClosedCallback) !=
        WUPSCONFIG_API_RESULT_SUCCESS) {
        DEBUG_FUNCTION_LINE_ERR("Failed to init config api");
    }

    WUPSStorageAPI_SaveStorage(false);

    uint16_t height = core_sys_height_px();
    snprintf(s_res_option_sys_buffer, sizeof(s_res_option_sys_buffer),
             "System (%d)", height);

    if (core_sys_50hz()) {
        strcpy(s_res_option_sd_buffer, "SD (576)");
    } else {
        strcpy(s_res_option_sd_buffer, "SD (480)");
    }
}

uint32_t config_load_resolution(uint64_t titleId) {
    if (!titleId) {
        titleId = OSGetTitleID();
    }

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
