#include "rwutils.hpp"
#include "hatch_formats/anim.h"
#include <stdlib.h>
#include <stdint.h>

#include "rwutils.hpp"

#define RSDK_SPRITE_MAGIC 0x00525053

SRWIO_FUNC int internal_Animation_readwrite(HatchAnimationCollection *p_this, FILE *srwio_file){
    SRWIO_RWFUNC; SRWIO_STRINGFUNC;

    uint32_t magic = SRWIO_IS_WRITING ? RSDK_SPRITE_MAGIC : 0;

    SRWIO_VAL(magic);

    if constexpr (!SRWIO_IS_WRITING){
        //assert(magic == RSDK_SPRITE_MAGIC);
    }

    SRWIO_VAL(p_this->total_frame_count);
    SRWIO_READ_CALLOC(HatchAnimationFrame, p_this->frames, p_this->total_frame_count);

    SRWIO_VAL(p_this->sprite_sheet_count);
    SRWIO_READ_CALLOC(char *, p_this->spritesheet_paths, p_this->sprite_sheet_count);

    for (int i_sheet = 0; i_sheet < p_this->sprite_sheet_count; i_sheet++) {
        p_this->spritesheet_paths[i_sheet] = strfunc(p_this->spritesheet_paths[i_sheet], srwio_file);
    }

    SRWIO_VAL(p_this->hitbox_count);

    SRWIO_READ_MALLOC(char *, p_this->hitbox_names, p_this->hitbox_count);

    for (int i_hitbox = 0; i_hitbox < p_this->hitbox_count; i_hitbox++){
        p_this->hitbox_names[i_hitbox] = strfunc(p_this->hitbox_names[i_hitbox], srwio_file);
    }

    SRWIO_VAL(p_this->animation_count);

    SRWIO_READ_CALLOC(HatchAnimation, p_this->anims, p_this->animation_count);
    SRWIO_READ_CALLOC(HatchAnimationHitbox, p_this->hitboxes, p_this->hitbox_count * p_this->total_frame_count);

    uint32_t current_frame_total = 0;

    for (int i_anim = 0; i_anim < p_this->animation_count; i_anim++) {
        HatchAnimation *cur_anim = &p_this->anims[i_anim];

        cur_anim->name = strfunc(cur_anim->name, srwio_file);

        SRWIO_VAL(cur_anim->frame_count);
        SRWIO_VAL(cur_anim->anim_speed);
        SRWIO_VAL(cur_anim->frame_to_loop);
        SRWIO_VAL(cur_anim->flags);

        if constexpr (!SRWIO_IS_WRITING){
            cur_anim->frames = (cur_anim->frame_count > 0) ? &p_this->frames[current_frame_total] : NULL;
        }

        for (int i_frame = 0; i_frame < cur_anim->frame_count; i_frame++){
            HatchAnimationFrame *cur_frame = &cur_anim->frames[i_frame];

            SRWIO_VAL(cur_frame->frame_sheets);

            SRWIO_VAL(cur_frame->duration);
            SRWIO_VAL(cur_frame->advance);
            SRWIO_VAL(cur_frame->x);
            SRWIO_VAL(cur_frame->y);
            SRWIO_VAL(cur_frame->width);
            SRWIO_VAL(cur_frame->height);
            SRWIO_VAL(cur_frame->offset_x);
            SRWIO_VAL(cur_frame->offset_y);

            if constexpr (!SRWIO_IS_WRITING){
                cur_frame->hitboxes = &p_this->hitboxes[(current_frame_total + i_frame) * p_this->hitbox_count];
            }

            for (int i_hitbox = 0; i_hitbox < p_this->hitbox_count; i_hitbox++){
                HatchAnimationHitbox *cur_hitbox = &cur_frame->hitboxes[i_hitbox];
                SRWIO_VAL(cur_hitbox->left);
                SRWIO_VAL(cur_hitbox->top);
                SRWIO_VAL(cur_hitbox->right);
                SRWIO_VAL(cur_hitbox->bottom);
            } //end i_hitbox
        } //end i_frame

        current_frame_total += cur_anim->frame_count;
    } //end i_anim

    return 0;
}

extern "C" int CPP_Animation_read(HatchAnimationCollection *p_this, FILE *srwio_file){
    return internal_Animation_readwrite<SRWIO_READ>(p_this, srwio_file);
}

extern "C" int CPP_Animation_write(HatchAnimationCollection *p_this, FILE *srwio_file){
    return internal_Animation_readwrite<SRWIO_WRITE>(p_this, srwio_file);
}
