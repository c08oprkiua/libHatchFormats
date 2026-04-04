#ifndef LIBHATCHFMTS_ANIM_H
#define LIBHATCHFMTS_ANIM_H

#include <stdint.h>
#include <stddef.h>

typedef struct HatchAnimation {
    uint32_t total_frame_count;
    uint8_t sprite_sheet_count;

} HatchAnimation;

int HatchAnimation_open(HatchAnimation *p_this, const char *p_path);
int HatchAnimation_load(HatchAnimation *p_this, uint8_t *p_data, size_t p_data_size);


#endif
