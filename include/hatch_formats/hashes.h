#ifndef LIBHATCHFMTS_HASHES_H
#define LIBHATCHFMTS_HASHES_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

//these are some magic values that could change
#define HATCH_CRC_MAGIC_VALUE 0xFFFFFFFFU
#define HATCH_MURMUR_MAGIC_VALUE 0xDEADBEEF
#define CRC32_KEY 0xEDB88320
#define MURMUR_KEY 0x5bd1e995

uint32_t HatchHashing_crc32(const void* p_data, size_t p_size, uint32_t p_crc);

uint32_t HatchHashing_murmur(const void* data, size_t size, uint32_t hash);


#define HatchHashing_crc32_default(data, size) HatchHashing_crc32(data, size, HATCH_CRC_MAGIC_VALUE)
#define HatchHashing_murmur_default(data, size) HatchHashing_murmur(data, size, HATCH_MURMUR_MAGIC_VALUE)

#ifdef __cplusplus
};
#endif

#endif
