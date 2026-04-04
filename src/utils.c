#include "utils.h"
#include <stdlib.h>
#include <string.h>

size_t corrected_fwrite(void *a1, size_t a2, size_t a3, FILE *a4){
    return fwrite(a1, a2, a3, a4);
}

void read_headered_string(char *p_str, FILE *p_file){
    uint8_t name_len;

    fread(&name_len, sizeof(uint8_t), 1, p_file);
    if (name_len > 0){
        p_str = (char *) malloc(name_len * sizeof(char));
        fread((void *) p_str, sizeof(char), name_len, p_file);
    }
}

void write_headered_string(char *p_str, FILE *p_file){
    uint8_t name_len = strlen(p_str);

    fwrite(&name_len, sizeof(uint8_t), 1, p_file);
    if (name_len > 0){
        fwrite((void *) p_str, sizeof(char), name_len, p_file);
    }
}

size_t read_zlib_data(uint32_t *p_compressed, uint32_t *p_uncompressed, uint8_t *p_data, FILE *p_file){
    fread(p_compressed, sizeof(uint32_t), 1, p_file);
    fread(p_compressed, sizeof(uint32_t), 1, p_file);

#ifdef LIBHFMTS_HAS_ZLIB
    printf("TODO: Implement zlib compression\n");

#else
    printf("WARNING: LibHatchFormats not compiled with zlib; skipping reading of zlib data\n");
    return fseek(p_file, *p_compressed, SEEK_CUR);
#endif
}

size_t write_zlib_data(uint32_t *p_compressed, uint32_t *p_uncompressed, uint8_t *p_data, FILE *p_file){
#ifdef LIBHFMTS_HAS_ZLIB
    printf("TODO: Implement zlib compression\n");

#else
    printf("WARNING: LibHatchFormats not compiled with zlib; skipping reading of zlib data\n");
    return fseek(p_file, *p_compressed, SEEK_CUR);
#endif
}
