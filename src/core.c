#include "core.h"

struct core_data core;

void core_init() {
    AVMGetTVScanMode(&core.sys_resolution);
    core.disabled = 0;
}

void core_apply_resolution(uint32_t value) {
    if (value == 0) {
        if (core.sys_resolution) {
            AVMSetTVScanResolution(core.sys_resolution);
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

void core_record_resolution(const GX2ColorBuffer *buffer,
                            GX2ScanTarget scanTarget) {
    if (core.disabled > 0 || buffer == NULL ||
        !(scanTarget & GX2_SCAN_TARGET_TV)) {
        return;
    }

    core.render_width = buffer->surface.width;
    core.render_height = buffer->surface.height;
}
