#include "hatch_formats/archive.h"
#include "hatch_formats/hashes.h"

#include "utils.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

extern int CPP_HatchArchive_read(HatchArchive *p_this, FILE *p_file);
extern int CPP_HatchArchive_write(HatchArchive *p_this, FILE *p_file);
extern int CPP_HatchArchive_write_2(HatchArchive *p_this, FILE *p_file);

int internal_HatchArchive_check_resize(HatchArchive *p_this, uint32_t p_files_requested){
    uint32_t requested_po2 = 1 << get_msb(p_files_requested);

    uint32_t next_po2 = (requested_po2 < p_files_requested) ? requested_po2 << 1 : requested_po2;

    if (p_this->file_count >= UINT16_MAX || next_po2 >= UINT16_MAX){
        ERROR("Uint16 max size reached, can't add any more files to this HatchArchive!\n");
        return false;
    }

    return next_po2;
}

bool internal_HatchArchive_needs_resize(HatchArchive *p_this, uint32_t p_files_requested){
    return internal_HatchArchive_check_resize(p_this, p_files_requested) > p_this->file_alloc_count;
}

HatchFileHandle *internal_HatchArchive_add_handle(HatchArchive *p_this){
    uint16_t new_file_count = p_this->file_count + 1;

    HatchFileHandle *ret_handle = NULL;

    if (HatchArchive_resize(p_this, new_file_count) > new_file_count){
        ret_handle = &p_this->files[p_this->file_count];
        p_this->file_count = new_file_count;
    } else {
        ERROR("Adding handle failed!\n");
    }

    return ret_handle;
}

void HatchArchive_init(HatchArchive *p_this, const char *p_path){
    p_this->hashes = NULL;
    p_this->files = NULL;
    p_this->major = 1; p_this->minor = 0; p_this->patch = 0;
    p_this->file_count = 0;

    p_this->hashes = malloc(sizeof(uint32_t));
    p_this->files = malloc(sizeof(HatchFileHandle));

    HatchFileHandle_init(p_this->files);

    p_this->file_alloc_count = HatchArchive_resize(p_this, 1);

    if (p_path != NULL){
        HatchArchive_open(p_this, p_path);
    }
}

void HatchArchive_delete(HatchArchive *p_this){
    free(p_this->hashes);
    for (int i = 0; i < p_this->file_count; i++){
        HatchFileHandle_close(&p_this->files[i]);
    }
    free(p_this->files);
}

int HatchArchive_open(HatchArchive *p_this, const char *p_path){
    PTHIS_CHECK(0);

    DEBUGGING("Opening archive: %s\n", p_path);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open archive at %s\n", p_path); return 0;}

    return CPP_HatchArchive_read(p_this, cfile);
}

int HatchArchive_load(HatchArchive *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);
    fseek(cfile, 0, SEEK_SET);

    return CPP_HatchArchive_read(p_this, cfile);
}

int HatchArchive_save(HatchArchive *p_this, const char *p_path){
    PTHIS_CHECK(0);

    DEBUGGING("Saving archive: %s\n", p_path);

    FILE *cfile = fopen(p_path, "wb");

    if(!cfile){ printf("Could not open archive at %s\n", p_path); return 0;}

    return CPP_HatchArchive_write(p_this, cfile);
}

int HatchArchive_resize(HatchArchive *p_this, uint16_t p_file_count){
    PTHIS_CHECK(0);

    uint32_t new_alloc_size = internal_HatchArchive_check_resize(p_this, p_file_count);

    if (new_alloc_size > p_this->file_alloc_count){

        uint32_t old_alloc_size = p_this->file_alloc_count;

        DEBUGGING("Reallocating %u to %u for %u files\n", old_alloc_size, new_alloc_size, p_file_count);

        HatchFileHandle *new_files = realloc(p_this->files, sizeof(HatchFileHandle) * new_alloc_size);
        uint32_t *new_hashes = realloc(p_this->hashes, sizeof(HatchFileHandle) * new_alloc_size);

        if (new_files == NULL || new_hashes == NULL){
            printf("Reallocation failed!\n");
            return old_alloc_size;
        }

        p_this->files = new_files;
        p_this->hashes = new_hashes;
        p_this->file_alloc_count = new_alloc_size;
        VERBOSE("Reallocated successfully; %u, %u\n", p_file_count, new_alloc_size);

        for (int i = old_alloc_size; i < p_this->file_alloc_count; i++){
            HatchFileHandle_init(&p_this->files[i]);
        }
    }
    else {
        //TODO: Shrinking
        //VERBOSE("Resize skipped:\n\tCurrent alloc: %u, file count: %u\n", p_this->file_alloc_count, p_file_count);
    }

    return p_this->file_alloc_count;
}

bool HatchArchive_has_file_name(HatchArchive *p_this, const char *p_filename){
    uint32_t file_hash = HatchHashing_crc32_default(p_filename, strlen(p_filename));

    HatchFileHandle *file = HatchArchive_get_handle(p_this, file_hash);
    return file != NULL;
}

HatchFileHandle *HatchArchive_add_file_data(HatchArchive *p_this, uint32_t p_hash, uint8_t *p_data, const size_t p_data_size, const uint32_t p_flags){
    PTHIS_CHECK(NULL);

    HatchFileHandle *new_handle = internal_HatchArchive_add_handle(p_this);

    if (new_handle){
        new_handle->hash = p_hash;
        new_handle->data_flag = p_flags;
        new_handle->size = p_data_size;
        new_handle->compressed_size = p_data_size;
        new_handle->data = malloc(sizeof(uint8_t) * p_data_size);
        memcpy(new_handle->data, p_data, p_data_size);

        return new_handle;
    } else {
        return NULL;
    }
}

HatchFileHandle *HatchArchive_add_file(HatchArchive *p_this, const char *p_filename, const uint32_t p_flags){
    PTHIS_CHECK(NULL);

    HatchFileHandle *new_handle = internal_HatchArchive_add_handle(p_this);

    if (new_handle){
        size_t filename_len = strlen(p_filename);

        new_handle->hash = HatchHashing_crc32_default(p_filename, filename_len);
        new_handle->data_flag = p_flags;

        new_handle->filename = malloc(filename_len);
        memcpy(new_handle->filename, p_filename, filename_len);

        FILE *handle_file = fopen(p_filename, "rb");

        fseek(handle_file, 0, SEEK_END);
        new_handle->size = ftell(handle_file);
        fclose(handle_file);
    }

    return new_handle;
}

HatchFileHandle *HatchArchive_get_handle(HatchArchive *p_this, const uint32_t p_hash){
    PTHIS_CHECK(NULL);

    for(int i = 0; i < p_this->file_count; i++){
        if (p_this->hashes[i] == p_hash){
            return &p_this->files[i];
        }
    }
    return NULL;
}

uint8_t *HatchArchive_open_handle(HatchArchive *p_this, HatchFileHandle *p_handle){
    PTHIS_CHECK(NULL);

}

void HatchFileHandle_init(HatchFileHandle *p_this){
    PTHIS_CHECK();

    p_this->filename = NULL;
    p_this->hash = 0;
    p_this->data = NULL;
    p_this->offset = 0;
    p_this->data_flag = 0;
    p_this->compressed_size = 0;
    p_this->size = 0;
}


int HatchFileHandle_open(HatchFileHandle *p_this, const char *p_path){
    PTHIS_CHECK(0);

    size_t path_len = strlen(p_path);
    char *trimmed_path;

    if (!memcmp("Resources/", p_path, 10)){
        printf("Has a Resources/ prefix\n");

        trimmed_path = malloc(path_len + 1); //causes asan to tweak out?
    }

    //TODO: Strip off the "Resources/" prefix, if present
    memcpy(trimmed_path, p_path, path_len);

    FILE *data_file = fopen(p_path, "rb");

    if (data_file){
        fseek(data_file, 0, SEEK_END);
        p_this->size = ftell(data_file);
        p_this->compressed_size = p_this->size;
        fseek(data_file, 0, SEEK_SET);

        HatchFileHandle_close(p_this);

        p_this->data = (uint8_t *) malloc(p_this->size * sizeof(uint8_t));

        fread(p_this->data, sizeof(uint8_t), p_this->size, data_file);
    } else {
        printf("Could not open file %s to load into HatchFileHandle.\n", p_path);
    }
    fclose(data_file);

    size_t trimmed_len = strlen(trimmed_path);
    p_this->filename = trimmed_path;
    p_this->hash = HatchHashing_crc32_default(trimmed_path, trimmed_len);

    return 0;
}

int HatchFileHandle_load(HatchFileHandle *p_this, uint32_t p_filename_hash, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    HatchFileHandle_close(p_this);

    p_this->hash = p_filename_hash;
    p_this->data = p_data;
    p_this->size = p_data_size;
    return 0;
}

int HatchFileHandle_extract(HatchFileHandle *p_this, const char *p_path){
    PTHIS_CHECK(0);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){
        ERROR("Failed to open archive to extract data for HatchFileHandle\n");
        return 0;
    }

    fseek(cfile, p_this->offset, SEEK_SET);

    p_this->data = (uint8_t *) malloc(p_this->size);

    VERBOSE("Handle:\n\t%u, 0x%zX 0x%zX\n", p_this->hash, p_this->size, p_this->compressed_size);

    size_t read_bytes;
    if (p_this->size != p_this->compressed_size){
        CompressionResults results;
        results.compressed_data = malloc(p_this->compressed_size);
        results.uncompressed_data = p_this->data;
        results.uncompressed_size = p_this->size;

        read_bytes = fread(results.compressed_data, p_this->compressed_size, sizeof(uint8_t), cfile);
        results.compressed_size = read_bytes;
        //assert(read_bytes == p_this->compressed_size);

        read_zlib_data(&results);

        memcpy(p_this->data, results.uncompressed_data, results.uncompressed_size);
        free(results.compressed_data);

    } else {
        read_bytes = fread(p_this->data, p_this->size, sizeof(uint8_t), cfile);
    }

    if (p_this->data_flag & HATCHFILE_ENCRYPTED){
        uint8_t keyA[16];
        uint8_t keyB[16];
        uint32_t sizeHash = HatchHashing_crc32_default(&p_this->size, sizeof(p_this->size));

        // Populate Key A
        uint32_t* keyA32 = (uint32_t*)&keyA[0];
        keyA32[0] = p_this->hash; keyA32[1] = p_this->hash;
        keyA32[2] = p_this->hash; keyA32[3] = p_this->hash;

        // Populate Key B
        uint32_t* keyB32 = (uint32_t*)&keyB[0];
        keyB32[0] = sizeHash; keyB32[1] = sizeHash;
        keyB32[2] = sizeHash; keyB32[3] = sizeHash;

        int swapNibbles = 0;
        int indexKeyA = 0;
        int indexKeyB = 8;
        int xorValue = (p_this->size >> 2) & 0x7F;
        for (uint32_t x = 0; x < p_this->size; x++) {
            uint8_t temp = p_this->data[x];

            temp ^= xorValue ^ keyB[indexKeyB++];

            if (swapNibbles){
                temp = (((temp & 0x0F) << 4) | ((temp & 0xF0) >> 4));
            }

            temp ^= keyA[indexKeyA++];

            p_this->data[x] = temp;

            if (indexKeyA <= 15) {
                if (indexKeyB > 12) {
                    indexKeyB = 0;
                    swapNibbles ^= 1;
                }
            }
            else if (indexKeyB <= 8) {
                indexKeyA = 0;
                swapNibbles ^= 1;
            }
            else {
                xorValue = (xorValue + 2) & 0x7F;
                if (swapNibbles) {
                    swapNibbles = false;
                    indexKeyA = xorValue % 7;
                    indexKeyB = (xorValue % 12) + 2;
                }
                else {
                    swapNibbles = true;
                    indexKeyA = (xorValue % 12) + 3;
                    indexKeyB = xorValue % 7;
                }
            }
        }
    }

    fclose(cfile);
    return read_bytes;
}

int HatchFileHandle_pack(HatchFileHandle *p_this){
    PTHIS_CHECK(0);

    bool data_loaded = (p_this->data != NULL) && (p_this->size > 0);

    if (!data_loaded){
        if (!p_this->filename){
            printf("Data for HatchFileHandle is invalid! A filename must be present when data is not loaded.\n");
            return 0;
        }

        uint32_t expected_hash = HatchHashing_crc32_default(p_this->filename, strlen(p_this->filename));

        if(p_this->hash != expected_hash){
            printf("WARNING: Hash mismatch for %s:\n\tExpected: %u; Used: %u\n", p_this->filename, expected_hash, p_this->hash);
        }

        HatchFileHandle_open(p_this, p_this->filename);
    }

    if(p_this->data == NULL){
        ERROR("Failed to pack HatchFileHandle: No data present\n");
    }

    uint8_t *packed_data = p_this->data;

    if (p_this->data_flag & HATCHFILE_ENCRYPTED){
        printf("TODO: File encryption\n");
    }

    p_this->compressed_size = 0;
    if (p_this->data_flag & HATCHFILE_COMPRESSED){
        CompressionResults compress;
        compress.uncompressed_data = packed_data;
        compress.uncompressed_size = p_this->size;
        int comp_res = write_zlib_data(&compress);

        if (comp_res > 0){
            free(packed_data);
            p_this->compressed_size = compress.compressed_size;
            packed_data = compress.compressed_data;
        }
    }

    p_this->data = packed_data;

    return (p_this->compressed_size > 0) ? p_this->compressed_size : p_this->size;
}

int HatchFileHandle_close(HatchFileHandle *p_this){
    PTHIS_CHECK(0);

    if(p_this->filename != NULL){
        free(p_this->filename);
        p_this->filename = NULL;
    }

    if (p_this->data != NULL){
        free(p_this->data);
        p_this->data = NULL;
    }
    p_this->size = 0;
    p_this->compressed_size = 0;

    return 0;
}
