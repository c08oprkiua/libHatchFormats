#ifndef LIBHATCHFMTS_RWUTILS_HPP
#define LIBHATCHFMTS_RWUTILS_HPP

#include "simple_readwrite.hpp"
#include "utils.h"

#define SRWIO_STRINGFUNC constexpr ReadWriteHeaderString &strfunc = SRWIO_IS_WRITING ? write_headered_string : read_headered_string;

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
}

#endif
