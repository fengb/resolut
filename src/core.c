#include "core.h"

struct core_data core;

void core_init() {
    AVMGetTVScanMode(&core.sys_resolution);
    core.disabled = 0;
}

void core_deinit() {
    core_apply_resolution(0);
}

bool core_use_50hz() {
    switch (core.sys_resolution) {
    case AVM_TV_RESOLUTION_576P:
    case AVM_TV_RESOLUTION_720P_50HZ:
    case AVM_TV_RESOLUTION_1080I_50HZ:
    case AVM_TV_RESOLUTION_1080P_50HZ:
        return true;
    default:
        return false;
    }
}

AVMTvResolution target_resolution(uint32_t value) {
    if (!core.sys_resolution) {
        return 0;
    }

    if (core_use_50hz()) {
        switch (value) {
        case 0:
            return core.sys_resolution;
        case 1080:
            return AVM_TV_RESOLUTION_1080P_50HZ;
        case 720:
            return AVM_TV_RESOLUTION_720P_50HZ;
        case 480:
            return AVM_TV_RESOLUTION_576P;
        default:
            return 0;
        }
    } else {
        switch (value) {
        case 0:
            return core.sys_resolution;
        case 1080:
            return AVM_TV_RESOLUTION_1080P;
        case 720:
            return AVM_TV_RESOLUTION_720P;
        case 480:
            return AVM_TV_RESOLUTION_480P;
        default:
            return 0;
        }
    }
}

void core_apply_resolution(uint32_t value) {
    AVMTvResolution resolution = target_resolution(value);
    if (resolution) {
        AVMSetTVScanResolution(resolution);
    }
}

void core_record_resolution(const GX2ColorBuffer *buffer,
                            GX2ScanTarget scanTarget) {
    if (core.disabled > 0 || buffer == NULL ||
        !(scanTarget & GX2_SCAN_TARGET_TV)) {
        return;
    }

    core.render_width = buffer->surface.width;
    core.render_height = buffer->surface.height;
}
