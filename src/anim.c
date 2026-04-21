#include "hatch_formats/anim.h"

#include <assert.h>
#include <stdlib.h>

#include "utils.h"

extern int CPP_Animation_read(HatchAnimationCollection *p_this, FILE *srwio_file);
extern int CPP_Animation_write(HatchAnimationCollection *p_this, FILE *srwio_file);

int HatchAnimationCollection_open(HatchAnimationCollection *p_this, const char *p_path){
    PTHIS_CHECK(0);
    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ return 0;}

    return CPP_Animation_read(p_this, cfile);
}

int HatchAnimationCollection_load(HatchAnimationCollection *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);
    fseek(cfile, 0, SEEK_SET);

    return CPP_Animation_read(p_this, cfile);
}

int HatchAnimationCollection_save(HatchAnimationCollection *p_this, const char *p_path){

    FILE *cfile = fopen(p_path, "wb");

    if(!cfile){ return 0;}

    return CPP_Animation_write(p_this, cfile);
}

int HatchAnimationCollection_delete(HatchAnimationCollection *p_this){

    for (int i_sheet = 0; i_sheet < p_this->sprite_sheet_count; i_sheet++){
        FREE_NULL(p_this->spritesheet_paths[i_sheet]);

    }
    FREE_NULL(p_this->spritesheet_paths);

    for (int i_hitbox = 0; i_hitbox < p_this->hitbox_count; i_hitbox++){
        FREE_NULL(p_this->hitbox_names[i_hitbox]);
    }
    FREE_NULL(p_this->hitbox_names);

    // we need to check each animation and frame for pointers that fall outside of the
    // contiguous array within the HatchAnimationCollection
    HatchAnimationFrame *frame_low_bound = p_this->frames;
    HatchAnimationFrame *frame_up_bound = frame_low_bound + p_this->total_frame_count;
    HatchAnimationHitbox *hitbox_low_bound = p_this->hitboxes;
    HatchAnimationHitbox *hitbox_up_bound = hitbox_low_bound + (p_this->hitbox_count * p_this->total_frame_count);

    for (int i_anim = 0; i_anim < p_this->animation_count; i_anim++){
        HatchAnimation *cur_anim = &p_this->anims[i_anim];

        for (int i_frame = 0; i_frame < cur_anim->frame_count; i_frame++){
            HatchAnimationFrame *cur_frame = &cur_anim->frames[i_frame];

            if (!IN_ARRAY_RANGE(cur_frame->hitboxes, hitbox_low_bound, hitbox_up_bound)){
                printf("Hitboxes at %p external to %p and %p\n", cur_frame->hitboxes, hitbox_low_bound, hitbox_up_bound);
                fflush(stdout);
                FREE_NULL(cur_frame->hitboxes);
            }
        }

        if (!IN_ARRAY_RANGE(cur_anim->frames, frame_low_bound, frame_up_bound)){
            fflush(stdout);
            FREE_NULL(cur_anim->frames);
        }
        FREE_NULL(cur_anim->name);
    }

    FREE_NULL(p_this->anims);
    FREE_NULL(p_this->frames);
    FREE_NULL(p_this->hitboxes);

    return 0;

}
