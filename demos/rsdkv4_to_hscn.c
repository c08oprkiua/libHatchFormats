#include <assert.h>
#include <stdio.h>
#include "hatch_formats/scene.h"

/**
*
*
*/



int main(int arg_count, char **arg_vector){
    assert(arg_count >= 3);

    HatchScene hatch;

    FILE *rsdk_file = fopen(arg_vector[1], "rb");

    HatchScene_open(&hatch, arg_vector[2]);

    return 0;
}
