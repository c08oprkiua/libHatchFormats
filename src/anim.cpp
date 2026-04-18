#include "rwutils.hpp"
#include "hatch_formats/anim.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "utils.h"

#define RSDK_SPRITE_MAGIC 0x00525053

SRWIO_FUNC int internal_Animation_readwrite(HatchAnimation *p_this, FILE *srwio_file){
    SRWIO_RWFUNC; SRWIO_STRINGFUNC;

    uint32_t magic = SRWIO_IS_WRITING ? RSDK_SPRITE_MAGIC : 0;

    SRWIO_VAL(magic);

    if constexpr (!SRWIO_IS_WRITING){
        //assert(magic == RSDK_SPRITE_MAGIC);
    }

    SRWIO_VAL(p_this->total_frame_count);
    SRWIO_VAL(p_this->sprite_sheet_count);

    for (int i = 0; i < p_this->sprite_sheet_count; i++) {

        char * sheet_filepath = (char *) malloc(512);

        strfunc(sheet_filepath, srwio_file);

        free(sheet_filepath);
    }

    uint8_t hitbox_count;

    SRWIO_VAL(hitbox_count);

    for (int i_hitbox = 0; i_hitbox < hitbox_count; i_hitbox++){
        char *hitbox_name = (char *) malloc(512);

        strfunc(hitbox_name, srwio_file);

        free(hitbox_name);
    }

    uint16_t animation_count;

    SRWIO_VAL(animation_count);

    for (int i_anim = 0; i_anim < animation_count; i_anim++) {
        char *anim_name = (char *) malloc(512);

        strfunc(anim_name, srwio_file);

        uint16_t frame_count, anim_speed;
        uint8_t frame_to_loop, flags;

        SRWIO_VAL(frame_count);
        SRWIO_VAL(anim_speed);
        SRWIO_VAL(frame_to_loop);
        SRWIO_VAL(flags);

        for (int i_frame; i_frame < frame_count; i_frame++){
            uint8_t frame_sheets;
            SRWIO_VAL(frame_sheets);

            uint16_t duration, advance, x, y, width, height, offset_x, offset_y;

            SRWIO_VAL(duration);
            SRWIO_VAL(advance);
            SRWIO_VAL(x);
            SRWIO_VAL(y);
            SRWIO_VAL(width);
            SRWIO_VAL(height);
            SRWIO_VAL(offset_x);
            SRWIO_VAL(offset_y);

            for (int i_hitbox = 0; i_hitbox < hitbox_count; i_hitbox++){
                char *hitbox_name = (char *) malloc(512);

                uint16_t h_left, h_top, h_right, h_bottom;

                strfunc(hitbox_name, srwio_file);

                SRWIO_VAL(h_left);
                SRWIO_VAL(h_top);
                SRWIO_VAL(h_right);
                SRWIO_VAL(h_bottom);

                free(hitbox_name);
            } //end i_hitbox
        } //end i_frame

        free(anim_name);
    } //end i_anim
}
