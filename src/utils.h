#ifndef LIBHATCHFMTS_UTILS_H
#define LIBHATCHFMTS_UTILS_H

#include <stddef.h>
#include <stdio.h>
#include <stdint.h>

// common misc tools for reading/writing and common macros
// This is NOT to be included in any header files of the library!

#ifdef LIBHFMTS_DEBUG
#define DEBUGGING(...) printf(__VA_ARGS__)
#else
#define DEBUGGING(...)
#endif

#ifdef LIBHFMTS_VERBOSE
#define VERBOSE(...) printf(__VA_ARGS__)
#else
#define VERBOSE(...)
#endif

#define PTHIS_CHECK(ret) if(!p_this){ printf("p_this is not initialized!\n"); return ret;}

#define BASIC_ARRAY_API(prefix, suffix, this_type, array_type)\
void prefix##_add_##suffix(this_type *p_this, array_type *p_type);\
bool prefix##_remove_##suffix(this_type *p_this, uint32_t p_idx);\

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
typedef void (ReadWriteHeaderString)(char *, FILE *);
typedef size_t (ReadWriteZlibData)(uint32_t *p_comp, uint32_t *p_uncomp, uint8_t *p_data, FILE *);

//literally just fwrite but without the const in the first arg, so that signatures match
size_t corrected_fwrite(void *a1, size_t a2, size_t a3, FILE *a4);

void read_headered_string(char *p_str, FILE *p_file);
void write_headered_string(char *p_str, FILE *p_file);

size_t read_zlib_data(uint32_t *p_compressed, uint32_t *p_uncompressed, uint8_t *p_data, FILE *p_file);
size_t write_zlib_data(uint32_t *p_compressed, uint32_t *p_uncompressed, uint8_t *p_data, FILE *p_file);

static inline int get_msb(int p_num){
    int current_shift_offset = 0;
    for(int file_cnt = p_num; file_cnt > 0; file_cnt >>= 1){
        current_shift_offset++;
    }
    return current_shift_offset;
}

//TODO:
// File names should be owned by library; raw file data in archives should not

#endif
