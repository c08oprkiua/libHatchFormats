#include "hatch_formats/anim.h"

#include "utils.h"

int internal_HatchAnimation_readwrite(HatchAnimation *p_this, FILE *p_file, const ReadWritePass p_pass){
    ReadWriteFunc *rwfunc = p_pass > PASS_READ ? &corrected_fwrite : &fread;


    return 0;
}

int HatchAnimation_open(HatchAnimation *p_this, const char *p_path){
    PTHIS_CHECK(0);

    DEBUGGING("Opening archive: %s\n", p_path);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open archive at %s\n", p_path); return 0;}

    return internal_HatchAnimation_readwrite(p_this, cfile, PASS_READ);
}

int HatchAnimation_load(HatchAnimation *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);
    fseek(cfile, 0, SEEK_SET);

    return internal_HatchAnimation_readwrite(p_this, cfile, PASS_READ);
}
