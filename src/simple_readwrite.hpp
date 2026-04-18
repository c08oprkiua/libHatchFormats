#ifndef SIMPLE_CPP_READ_WRITE_HPP
#define SIMPLE_CPP_READ_WRITE_HPP

/**
 * Simple Read Write IO
 *
 * Author: c08oprkua, 2026
 *
 * A simple wrapper around the C fread/fwrite API to make two-way file de/serialization functions easier to write.
*/

#include <stdio.h>
#include <stdint.h>

#if __cplusplus < 201703L
#error "Simple Read-Write IO requires C++17 or later."
#endif

#ifdef __GNUC__
#define SRWIO_FORCE_INLINE __attribute__((always_inline)) inline
#else
//TODO: At least windows lol
#define SRWIO_FORCE_INLINE inline
#endif

enum Pass : int32_t {
    SRWIO_READ_2 = -1,
    SRWIO_READ_1 = 0,
    SRWIO_WRITE_1 = 1,
    SRWIO_WRITE_2 = 2,

    SRWIO_READ = SRWIO_READ_1,
    SRWIO_WRITE = SRWIO_WRITE_1
};

typedef size_t (SimpleReadWriteFunc)(void *, size_t, size_t, FILE *);

SRWIO_FORCE_INLINE size_t srwio_fwrite(void *a1, size_t a2, size_t a3, FILE *a4){
    return fwrite(a1, a2, a3, a4);
}

#define SRWIO_FUNC template <Pass t_pass>

#define SRWIO_RWFUNC constexpr SimpleReadWriteFunc *rwfunc{t_pass > 0 ? &srwio_fwrite : &fread}

#define SRWIO_IS_WRITING (t_pass > SRWIO_READ_1)

#define SRWIO_BEGIN_FILE(file_path, file_attributes)\
    constexpr SimpleReadWriteFunc *rwfunc{t_pass > 0 ? &srwio_fwrite : &fread};\
    FILE *srwio_file;\
    if constexpr (t_pass >= SRWIO_WRITE_1){\
        srwio_file = fopen(file_path, "w" file_attributes);\
    } else if constexpr (t_pass < SRWIO_WRITE_1){\
        srwio_file = fopen(file_path, "r" file_attributes);\
    }\

#define SRWIO_VAL(val)\
    rwfunc(&val, sizeof(val), 1, srwio_file)


#endif
