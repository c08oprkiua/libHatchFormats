#include "hatch_formats/hashes.h"

uint32_t HatchHashing_crc32(const void* p_data, size_t p_size, uint32_t p_crc){
    int j = 0;
    uint32_t byte = 0, mask = 0;
    uint8_t* message = (uint8_t*)p_data;

    while (p_size) {
        byte = *message;
        p_crc = p_crc ^ byte;
        for (j = 7; j >= 0; j--) {
            mask = -(p_crc & 1);
            p_crc = (p_crc >> 1) ^ (CRC32_KEY & mask);
        }
        message++;
		p_size--;
    }
    return ~p_crc;
}

uint32_t HatchHashing_murmur(const void* data, size_t size, uint32_t hash){
    const unsigned int m = MURMUR_KEY;
    const int r = 24;
	unsigned int h = hash ^ (uint32_t)size;

	const unsigned char *u_data = (const unsigned char*) data;

	while (size >= 4) {
		//unsigned int k = *(unsigned int*) data;
		unsigned int k = *(unsigned int*) data;

		k *= m;
		k ^= k >> r;
		k *= m;

		h *= m;
		h ^= k;

		u_data += 4;
		size -= 4;
	}

	// Handle the last few bytes of the input array
	switch (size) {
	case 3:
		h ^= u_data[2] << 16;
	case 2:
		h ^= u_data[1] << 8;
	case 1:
		h ^= u_data[0];
		h *= m;
	}

	// Do a few final mixes of the hash to ensure the last few
	// bytes are well-incorporated.
	h ^= h >> 13;
	h *= m;
	h ^= h >> 15;
	return h;
}
