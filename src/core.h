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

bool core_use_50hz();
void core_apply_resolution(uint32_t value);
void core_record_resolution(const GX2ColorBuffer *buffer,
                            GX2ScanTarget scanTarget);