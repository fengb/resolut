#include <avm/tv.h>
#include <gx2/surface.h>

struct core_data {
    uint16_t render_width;
    uint16_t render_height;
    AVMTvResolution sys_resolution;
    int disabled;
};

extern struct core_data core;

void core_init();
void core_deinit();

bool core_sys_50hz();
uint16_t core_sys_height_px();
void core_apply_resolution(uint32_t value);
void core_record_resolution(const GX2ColorBuffer *buffer,
                            GX2ScanTarget scanTarget);