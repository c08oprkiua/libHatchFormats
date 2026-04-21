#ifndef LIBHATCHFMTS_UTILS_H
#define LIBHATCHFMTS_UTILS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

// common misc tools for reading/writing and common macros
// This is NOT to be included in any header files of the library!

// Definite errors, ie. things the user would want to catch happening.
#ifdef LIBHFMTS_ERROR
#define ERROR(...) printf(__VA_ARGS__)
#define PTHIS_CHECK(ret) if(!p_this){ printf("p_this is not initialized!\n"); return ret;}
#else
#define ERROR(...)
#define PTHIS_CHECK(ret)
#endif

// Things that may be of concern but may also be intended by the user.
#ifdef LIBHFMTS_DEBUG
#define DEBUGGING(...) printf(__VA_ARGS__)
#else
#define DEBUGGING(...)
#endif

// Extra verbose stuff.
#ifdef LIBHFMTS_VERBOSE
#define VERBOSE(...) printf(__VA_ARGS__)
#else
#define VERBOSE(...)
#endif

// For checking if a pointer points into an array
#define IN_ARRAY_RANGE(val, start, end) (( val >= start) && ( val < end ))

#define FREE_NULL(ptr) free(ptr); ptr = 0;

#define BASIC_ARRAY_API(prefix, suffix, this_type, array_type)\
void prefix##_add_##suffix(this_type *p_this, array_type *p_type);\
bool prefix##_remove_##suffix(this_type *p_this, uint32_t p_idx);\
int prefix##_expand_##suffix(this_type *p_this, uint32_t p_new_size);\
int prefix##_shrink_##suffix(this_type *p_this, uint32_t p_new_size);\

#define MAP_ARRAY_API(prefix, suffix, this_type, key_type, value_type)\
void prefix##_add_##suffix(this_type *p_this, value_type p_type);\
bool prefix##_has_##suffix(this_type *p_this, key_type p_key);\
value_type prefix##_get_##suffix(this_type *p_this, key_type p_key);\
int prefix##_get_##suffix##_idx(this_type *p_this, int p_idx);\
bool prefix##_remove_##suffix(this_type *p_this, key_type p_key);\

#define SERIALIZE_API(this_type)\
void this_type##_new(this_type *p_this);\
void this_type##_delete(this_type *p_this);\
int this_type##_open(this_type *p_this, const char *p_path);\
int this_type##_save(this_type *p_this, const char *p_path);\
int this_type##_load(this_type *p_this, uint8_t *p_data, size_t p_data_size);\

typedef enum ReadWritePass {
    PASS_READ = 0,
    PASS_WRITE_1 = 1,
    PASS_WRITE_2
} ReadWritePass;

// I've thought about changing the library to C++ to make this optimize-able with templates, but nah
typedef size_t (ReadWriteFunc)(void *, size_t, size_t, FILE *);
typedef char *(ReadWriteHeaderString)(void *, FILE *);
typedef size_t (ReadWriteZlibData)(uint32_t *p_comp, uint32_t *p_uncomp, uint8_t *p_data, FILE *);

//literally just fwrite but without the const in the first arg, so that signatures match
size_t corrected_fwrite(void *a1, size_t a2, size_t a3, FILE *a4);
//will allocate p_str
char * read_headered_string(void *p_str, FILE *p_file);
char * write_headered_string(void *p_str, FILE *p_file);

typedef struct CompressionResults {
    void *compressed_data;
    void *uncompressed_data;
    size_t compressed_size;
    size_t uncompressed_size;
} CompressionResults;

size_t read_zlib_data(CompressionResults *p_this);
size_t write_zlib_data(CompressionResults *p_this);

static inline int get_msb(int p_num){
    int current_shift_offset = 0;
    for(int bit_idx = p_num; bit_idx > 0; bit_idx >>= 1){
        current_shift_offset++;
    }
    return current_shift_offset;
}

//TODO:
// File names should be owned by library; raw file data in archives should not

#ifdef __cplusplus
}
#endif

#endif
