#include "hatch_formats/bytecode.h"
#include "hatch_formats/hashes.h"

#include "utils.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

extern int CPP_Bytecode_write(HSLBytecode *p_this, FILE *srwio_file);
extern int CPP_Bytecode_read(HSLBytecode *p_this, FILE *srwio_file);

int HSLBytecode_open(HSLBytecode *p_this, const char *p_path){
    PTHIS_CHECK(0);

    printf("Opening bytecode: %s\n", p_path);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open bytecode at %s\n", p_path); return 0;}

    return CPP_Bytecode_read(p_this, cfile);
}

int HSLBytecode_load(HSLBytecode *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);

    fseek(cfile, 0, SEEK_SET);

    return CPP_Bytecode_read(p_this, cfile);
}

HSLFunction *HSLBytecode_get_function(HSLBytecode *p_this, const uint32_t p_hash){
    PTHIS_CHECK(NULL);

    if (p_this->function_count > 0){
        for (int i = 0; i < p_this->function_count; i++){
            if (p_hash == p_this->function_hashes[i]){
                return &p_this->functions[i];
            }
        }
    }
    return NULL;
}
