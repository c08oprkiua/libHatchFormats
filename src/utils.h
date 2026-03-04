#ifndef LIBHATCHFMTS_UTILS_H
#define LIBHATCHFMTS_UTILS_H

#include <stddef.h>
#include <stdio.h>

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

#define COMPRESSED_DATA(name, type)uint32_t  name##_compressed_size, name##_uncompressed_size; type *name

typedef size_t (ReadWriteFunc)(void *, size_t, size_t, FILE *);

size_t corrected_fwrite(void *arg1, size_t arg2, size_t arg3, FILE *p_file){
    return fwrite(arg1, arg2, arg3, p_file);
}

//TODO:
// File names should be owned by library; raw file data in archives should not

#endif
