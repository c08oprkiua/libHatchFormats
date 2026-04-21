#ifndef LIBHATCHFMTS_ANIM_H
#define LIBHATCHFMTS_ANIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

typedef struct HatchAnimationHitbox {
    int16_t left, top, right, bottom;
} HatchAnimationHitbox;

typedef struct HatchAnimationFrame {
    HatchAnimationHitbox *hitboxes;
    uint16_t advance, x, y, width, height;
    int16_t duration, offset_x, offset_y;
    uint8_t frame_sheets;
} HatchAnimationFrame;

typedef struct HatchAnimation {
    char *name;
    HatchAnimationFrame *frames;
    uint16_t frame_count, anim_speed;
    uint8_t frame_to_loop, flags;
} HatchAnimation;

typedef struct HatchAnimationCollection {
    HatchAnimation *anims;
    HatchAnimationFrame *frames;
    HatchAnimationHitbox *hitboxes;

    char **spritesheet_paths;
    char **hitbox_names;

    uint32_t total_frame_count;
    uint16_t animation_count;
    uint8_t sprite_sheet_count, hitbox_count;
} HatchAnimationCollection;

int HatchAnimationCollection_open(HatchAnimationCollection *p_this, const char *p_path);
int HatchAnimationCollection_load(HatchAnimationCollection *p_this, uint8_t *p_data, size_t p_data_size);

int HatchAnimationCollection_delete(HatchAnimationCollection *p_this);

int HatchAnimationCollection_save(HatchAnimationCollection *p_this, const char *p_path);


int HatchAnimationCollection_expand(HatchAnimationCollection *p_this, uint16_t p_anims_count);


#ifdef __cplusplus
}
#endif

#endif
