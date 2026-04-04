#ifndef LIBHATCHFMTS_ARCHIVE_H
#define LIBHATCHFMTS_ARCHIVE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef struct HatchFileHandle {
	char *filename;
	uint32_t hash;
	uint32_t data_flag;
	uint64_t offset;
	uint64_t size;
	uint64_t compressed_size;
	uint8_t *data;
} HatchFileHandle;

typedef enum HatchFileFlags {
    HATCHFILE_ENCRYPTED = 1 << 1,

    //UNOFFICIAL FLAG
    HATCHFILE_COMPRESSED = 1 << 8,
} HatchFileFlags;

typedef struct HatchArchive {
    // The amount of hashes and files allocated will always be 1 << (msb_of_file_count)
    // Eg. for 840 files, alloc is 1024
    uint32_t *hashes; HatchFileHandle *files;
    uint16_t file_count, file_alloc_count;
    uint8_t major, minor, patch;
} HatchArchive;

// Initializes a new HatchArchive
HatchArchive *HatchArchive_new();
// De-structs a HatchArchive for save freeing.
void HatchArchive_delete(HatchArchive *p_this);
void HatchArchive_init(HatchArchive *p_this, uint16_t p_init_file_count);
// Open a HatchArchive from the supplied file path.
// This will NOT load the data each HatchFileHandle in the archive, for space reasons.
int HatchArchive_open(HatchArchive *p_this, const char *p_path);
// Save a HatchArchive to the supplied file path.
int HatchArchive_save(HatchArchive *p_this, const char *p_path);
// Open a HatchArchive from the supplied data loaded into RAM.
// This will NOT load the data each HatchFileHandle in the archive, for space reasons.
int HatchArchive_load(HatchArchive *p_this, uint8_t *p_data, size_t p_data_size);


// Shorthand check function to see if a HatchArchive has a particular file, by name.
bool HatchArchive_has_file_name(HatchArchive *p_this, const char *p_filename);
// Add a file accessible at p_path to the HatchArchive, with the provided p_flags for how to handle the file.
HatchFileHandle *HatchArchive_add_file_data(HatchArchive *p_this, uint8_t *p_data, const size_t p_data_size, const uint32_t p_flags);
// Add a file accessible at p_path to the HatchArchive, with the provided p_flags for how to handle the file.
HatchFileHandle *HatchArchive_add_file(HatchArchive *p_this, const char *p_filename, const uint32_t p_flags);
// Returns a pointer to the HatchFileHandle associated with p_hash.
// Returns NULL if file not found.
// If you have a file path for input, use HatchHashing_murmur_default to hash the name.
HatchFileHandle *HatchArchive_get_handle(HatchArchive *p_this, const uint32_t p_hash);

uint8_t *HatchArchive_open_handle(HatchArchive *p_this, HatchFileHandle *p_handle);

// Open a HatchFileHandle, loading its data into RAM and unencrypting it in the process.
int HatchFileHandle_open(HatchFileHandle *p_this, const char *p_path);

int HatchFileHandle_close(HatchFileHandle *p_this);

#endif
