#ifndef LIBHATCHFMTS_RWUTILS_HPP
#define LIBHATCHFMTS_RWUTILS_HPP

#include "simple_readwrite.hpp"
#include "utils.h"

#include "byteswap.h"

#define SRWIO_STRINGFUNC constexpr ReadWriteHeaderString &strfunc = SRWIO_IS_WRITING ? write_headered_string : read_headered_string;

#define READING_PRINTOUT(format, ...) if constexpr (!SRWIO_IS_WRITING){printf(format __VA_OPT__(, __VA_ARGS__)); }
#define WRITING_PRINTOUT(format, ...) if constexpr (SRWIO_IS_WRITING){printf(format __VA_OPT__(, __VA_ARGS__)); }

SRWIO_FUNC int internal_float_u8_readwrite(float *p_float, FILE *srwio_file){
    SRWIO_RWFUNC;

    uint8_t raw_float;
    if constexpr (SRWIO_IS_WRITING){
        raw_float = *p_float * 255;
        SRWIO_VAL(raw_float);
    } else {
        SRWIO_VAL(raw_float);
        *p_float = (float)raw_float / 255;
    }

    return raw_float;
}

template<typename t_base>
constexpr
t_base swap_endian(t_base p_in){
    constexpr int type_size = sizeof(t_base);
    constexpr int type_half = sizeof(t_base) / 2;

    t_base swapped;

    if constexpr (type_size == 2){
        swapped = bswap_16(p_in);
    }
    if constexpr (type_size == 4){
        swapped = bswap_32(p_in);
    }
    if constexpr (type_size == 8){
        swapped = bswap_64(p_in);
    }

    return swapped;
}

#define SRWIO_VAL_ENDIANSWAPPED(val)\
if constexpr(SRWIO_IS_WRITING){\
    typeof(val) swapped = swap_endian(val);\
    fwrite(&swapped, sizeof(swapped), 1, srwio_file);\
}\
if constexpr(!SRWIO_IS_WRITING){\
    typeof(val) swapped;\
    fread(&swapped, sizeof(swapped), 1, srwio_file);\
    val = swap_endian(swapped);\
}\

#define SRWIO_READ_CALLOC(obj, ptr, count)\
if constexpr (!SRWIO_IS_WRITING){\
    ptr = (obj *) calloc(count, sizeof(obj));\
}\

#define SRWIO_READ_MALLOC(obj, ptr, count)\
if constexpr (!SRWIO_IS_WRITING){\
    ptr = (obj *) malloc(count * sizeof(obj));\
}\


#endif
