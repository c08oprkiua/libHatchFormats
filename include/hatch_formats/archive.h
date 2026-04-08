#ifndef LIBHATCHFMTS_ARCHIVE_H
#define LIBHATCHFMTS_ARCHIVE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HatchFileHandle {
	char *filename;
	uint32_t hash;
	uint32_t data_flag;
	uint64_t offset;
	uint64_t size;
	uint64_t compressed_size;
	uint8_t *data;
} HatchFileHandle;

//Flags that define how a file is handled in a HatchArchive.
typedef enum HatchFileFlags {
    //Encrypt the file.
    HATCHFILE_ENCRYPTED = 1 << 1,

    // WARNING: LIBHATCHFORMATS UNOFFICIAL FLAG
    // Compress the file. Compression uses (and thus requires) zlib.
    HATCHFILE_COMPRESSED = 1 << 8,
} HatchFileFlags;

typedef struct HatchArchive {
    // The amount of hashes and files allocated will always be 1 << (msb_of_file_count)
    // Eg. for 840 files, alloc is 1024
    uint32_t *hashes; HatchFileHandle *files;
    uint16_t file_count, file_alloc_count;
    uint8_t major, minor, patch;
} HatchArchive;

// Initializes a HatchArchive
// p_path can be optionally passed in as a path to an archive to open.
void HatchArchive_init(HatchArchive *p_this, const char *p_path);
// De-structs a HatchArchive for safe freeing.
void HatchArchive_delete(HatchArchive *p_this);
// Open a HatchArchive from the supplied file path.
// This will NOT load the data each HatchFileHandle in the archive, for space reasons.
int HatchArchive_open(HatchArchive *p_this, const char *p_path);
// Open a HatchArchive from the supplied data loaded into RAM.
// This will NOT load the data each HatchFileHandle in the archive, for space reasons.
int HatchArchive_load(HatchArchive *p_this, uint8_t *p_data, size_t p_data_size);
// Save a HatchArchive to the supplied file path.
int HatchArchive_save(HatchArchive *p_this, const char *p_path);

//Resize the HatchArchive to have at least p_file_count amount of files allocated in heap memory, rounded
// to the next largest power-of-2.
int HatchArchive_resize(HatchArchive *p_this, uint16_t p_file_count);

// Shorthand check function to see if a HatchArchive has a particular file, by name.
bool HatchArchive_has_file_name(HatchArchive *p_this, const char *p_filename);
// Add a file accessible at p_path to the HatchArchive, with the provided p_flags (HatchFileFlags) for how to handle the file.
// This will copy p_data, so once this is called, the data provided to p_data can be freed.
HatchFileHandle *HatchArchive_add_file_data(HatchArchive *p_this, uint32_t p_hash, uint8_t *p_data, const size_t p_data_size, const uint32_t p_flags);
// Add a file accessible at p_path to the HatchArchive, with the provided p_flags for how to handle the file.
HatchFileHandle *HatchArchive_add_file(HatchArchive *p_this, const char *p_filename, const uint32_t p_flags);
// Returns a pointer to the HatchFileHandle associated with p_hash, or NULL if file not found.
// If you have a file path for input, use HatchHashing_murmur_default to hash the name.
HatchFileHandle *HatchArchive_get_handle(HatchArchive *p_this, const uint32_t p_hash);

uint8_t *HatchArchive_open_handle(HatchArchive *p_this, HatchFileHandle *p_handle);

// Initialize a HatchFileHandle.
void HatchFileHandle_init(HatchFileHandle *p_this);
// Load the contents of the file at p_path into the HatchFileHandle p_this.
int HatchFileHandle_open(HatchFileHandle *p_this, const char *p_path);
// Load the contents of the supplied data loaded into RAM into the HatchFileHandle.
// p_filename_hash is a hash of the filename associated with this file data.
int HatchFileHandle_load(HatchFileHandle *p_this, uint32_t p_filename_hash, uint8_t *p_data, size_t p_data_size);
// Open a HatchFileHandle based on the archive at p_path, loading its data into RAM and unencrypting it in the process.
// This data is then retrievable as the data property on the HatchFileHandle
int HatchFileHandle_extract(HatchFileHandle *p_this, const char *p_path);
// Pack (encrypt and compress) a HatchFileHandle to be put into a HatchArchive, or used for other things, based on its flags.
// This will overwrite the data field on the HatchFileHandle with the newly processed data.
// Returns the size of the new data.
int HatchFileHandle_pack(HatchFileHandle *p_this);
// Close a HatchFileHandle, freeing its loaded file data.
int HatchFileHandle_close(HatchFileHandle *p_this);

#ifdef __cplusplus
};
#endif

#endif
