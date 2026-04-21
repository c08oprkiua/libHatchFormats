#include "hatch_formats/anim.h"

#define CUTE_ASEPRITE_IMPLEMENTATION
#include "libs/cute_aseprite.h"

#include <assert.h>
#include <string.h>
/**
 * Converter that converts a metadata JSON + PNG spritesheet into
 * a Hatch Animation file.
 */

int main(int arg_count, char **arg_array){

    assert(arg_count == 3);

    HatchAnimationCollection h_anim;

    //HatchAnimationCollection_init(&h_anim);
    HatchAnimationCollection_open(&h_anim, arg_array[2]);

    HatchAnimationCollection_save(&h_anim, "./AnimWriteTest.bin");

    char *infile_extension = strrchr(arg_array[1], '.');

    size_t ext_len = (infile_extension != NULL) ?  strlen(infile_extension) : 0;

    if (ext_len == 6 && (memcmp(infile_extension, ".json", ext_len))){

    }
    else if (ext_len == 5 && (memcmp(infile_extension, ".ase", ext_len))){
        ase_t *ase_anim = cute_aseprite_load_from_file(arg_array[1], NULL);

        cute_aseprite_free(ase_anim);
    }








    HatchAnimationCollection_delete(&h_anim);


    return 0;
}
