#ifndef LIBHATCHFMTS_UTILS_H
#define LIBHATCHFMTS_UTILS_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

// common misc tools for reading/writing and common macros
// This is NOT to be included in any header files of the library!

#ifdef LIBHFMTS_DEBUG
#define DEBUGGING(stuff) stuff
#else
#define DEBUGGING(stuff)
#endif

#ifdef LIBHFMTS_VERBOSE
#define VERBOSE(stuff) stuff
#else
#define VERBOSE(stuff)
#endif

#define PTHIS_CHECK(ret) if(!p_this){ printf("p_this is not initialized!\n"); return ret;}

typedef enum ReadWritePass {
    PASS_READ = 0,
    PASS_WRITE_1 = 1,
    PASS_WRITE_2
} ReadWritePass;

typedef size_t (ReadWriteFunc)(void *, size_t, size_t, FILE *);
typedef void (ReadWriteHeaderString)(char *, FILE *);
typedef size_t (ReadWriteZlibData)(uint32_t *p_comp, uint32_t *p_uncomp, uint8_t *p_data, FILE *);

//literally just fwrite but without the const in the first arg, so that signatures match
size_t corrected_fwrite(void *a1, size_t a2, size_t a3, FILE *a4);

void read_headered_string(char *p_str, FILE *p_file);
void write_headered_string(char *p_str, FILE *p_file);

size_t read_zlib_data(uint32_t *p_compressed, uint32_t *p_uncompressed, uint8_t *p_data, FILE *p_file);
size_t write_zlib_data(uint32_t *p_compressed, uint32_t *p_uncompressed, uint8_t *p_data, FILE *p_file);

//TODO:
// File names should be owned by library; raw file data in archives should not

#endif
