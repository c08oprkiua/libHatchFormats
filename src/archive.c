#include "hatch_formats/archive.h"
#include "hatch_formats/hashes.h"

#include "utils.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>



int internal_HatchFileHandle_write(HatchFileHandle *p_this, FILE *p_file){
    bool data_loaded = (p_this->data != NULL) && (p_this->size > 0);

    if (!data_loaded){
        if (!p_this->filename){
            printf("Data for HatchFileHandle is invalid!\n");
            return 0;
        }

        uint32_t expected_hash = HatchHashing_crc32_default(p_this->filename, strlen(p_this->filename));

        if(p_this->hash != expected_hash){
            printf("WARNING: Hash mismatch for %s:\n\tExpected: %u; Used: %u\n", p_this->filename, expected_hash, p_this->hash);
        }

        {
            FILE *data_file = fopen(p_this->filename, "rb");

            if (data_file){
                fseek(data_file, 0, SEEK_END);
                p_this->size = ftell(data_file);
                fseek(data_file, 0, SEEK_SET);

                p_this->data = malloc(p_this->size * sizeof(uint8_t));

                fread(p_this->data, sizeof(uint8_t), p_this->size, data_file);
            } else {
                printf("Could not open file %s with hash %u and size %zu", p_this->filename, p_this->hash, p_this->size);
            }
            fclose(data_file);
        }
    }

    p_this->offset = ftell(p_file);

    if (p_this->data_flag & HATCHFILE_ENCRYPTED){
        printf("TODO: File encryption\n");
    }

    if (p_this->data_flag & HATCHFILE_COMPRESSED){
#ifdef LIBHFMTS_HAS_ZLIB
        printf("TODO: Implement file compression. Dumping uncompressed file without compressing.\n");

#else
        printf("WARNING: libHatchFormats compiled without zlib. Writing uncompressed file without compressing.\n");

#endif
        p_this->compressed_size = p_this->size;

        return fwrite(p_this->data, sizeof(uint8_t), p_this->size, p_file);
    } else {
        DEBUGGING("Writing %s: %zu, %u\n", p_this->filename, p_this->size, p_this->hash);
        return fwrite(p_this->data, sizeof(uint8_t), p_this->size + 1, p_file);
    }
}


static int internal_HatchArchive_readwrite(HatchArchive *p_this, FILE *p_file, const ReadWritePass p_pass){
    ReadWriteFunc *rwfunc = p_pass > PASS_READ ? &corrected_fwrite : &fread;

    if (p_pass > PASS_READ){
        fwrite("HATCH", sizeof(char), 5, p_file);
    } else {
        char magic[5];
        fread(magic, sizeof(char), 5, p_file);

        if(memcmp(magic, "HATCH", 5)){
            printf("File magic for does not match that of a Hatch engine archive!\n");
            return 0;
        }
    }

    rwfunc(&p_this->major, sizeof(uint8_t), 1, p_file);
    rwfunc(&p_this->minor, sizeof(uint8_t), 1, p_file);
    rwfunc(&p_this->patch, sizeof(uint8_t), 1, p_file);

    rwfunc(&p_this->file_count, sizeof(uint16_t), 1, p_file);

    printf("Archive info:\n\tVersion %u.%u.%u\n\tFile count: %u\n", p_this->major, p_this->minor, p_this->patch, p_this->file_count);

    if (p_pass == PASS_READ){
        p_this->file_alloc_count = 1 << get_msb(p_this->file_count);

        p_this->files = (HatchFileHandle *) malloc(sizeof(HatchFileHandle) * p_this->file_alloc_count);
        p_this->hashes = (uint32_t *) malloc(sizeof(uint32_t) * p_this->file_alloc_count);
    }

    for (int cur_file = 0; cur_file < p_this->file_count; cur_file++){
        HatchFileHandle *new_file = &p_this->files[cur_file];
        if (p_pass == PASS_READ){
            new_file->filename = NULL;
            new_file->data = NULL;
        }
        rwfunc(&new_file->hash, sizeof(uint32_t), 1, p_file);
        rwfunc(&new_file->offset, sizeof(uint64_t), 1, p_file);
        rwfunc(&new_file->size, sizeof(uint64_t), 1, p_file);
        rwfunc(&new_file->data_flag, sizeof(uint32_t), 1, p_file);
        rwfunc(&new_file->compressed_size, sizeof(uint64_t), 1, p_file);

        p_this->hashes[cur_file] = new_file->hash;
    }

    if (p_pass == PASS_WRITE_1){
        for (int cur_file_idx = 0; cur_file_idx < p_this->file_count; cur_file_idx++){
            HatchFileHandle *cur_file = &p_this->files[cur_file_idx];

            if (!internal_HatchFileHandle_write(cur_file, p_file)){
                printf("Error when writing HatchArchive, aborting\n");
                fclose(p_file);
                return cur_file_idx;
            }
        }

        //and then rewrite header
        fseek(p_file, 0, SEEK_SET);
        internal_HatchArchive_readwrite(p_this, p_file, PASS_WRITE_2);

        fclose(p_file);
    }



    return p_this->file_count;
}

// Reading: Will decompress data if compressed size != regular size, and then store it in p_file
// Writing: Will read all of p_file and compress it if the compression flag is set.
// Returns bytes read/written
static size_t internal_HatchFileHandle_compression(HatchFileHandle *p_this, FILE *p_file, const bool p_write){
    if (p_write){
        if (p_this->data_flag & HATCHFILE_COMPRESSED){
            //TODO: Compress file.
            return -1;
        } else {
            if (!(p_this->data) || !(p_this->size > 0)){
                printf("Data for HatchFileHandle is invalid!");
                return 0;
            }
            return fwrite(p_this->data, sizeof(uint8_t), p_this->size, p_file);
        }
    } else { //read
        if (p_this->size != p_this->compressed_size){
            printf("TODO: Implement file decompression. Dumping raw compressed file without decompressing.\n");

            return fread(p_this->data, p_this->compressed_size, sizeof(uint8_t), p_file);
        } else {
            return fread(p_this->data, p_this->size, sizeof(uint8_t), p_file);
        }
    }
}

static void internal_HatchFileHandle_encryption(HatchFileHandle *p_this, const bool p_write){
    if (p_write){
        printf("TODO: Encrypting files\n");
    } else {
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
}

HatchFileHandle *internal_HatchArchive_add_handle(HatchArchive *p_this){

    uint16_t new_file_count = p_this->file_count + 1;

    DEBUGGING("Adding handle: %u -> %u\n", p_this->file_count, new_file_count);

    if (new_file_count > p_this->file_alloc_count){
        uint32_t next_po2 = p_this->file_alloc_count << 1;

        DEBUGGING("Reallocating %u to %u for %u files\n", p_this->file_alloc_count, next_po2, new_file_count);

        if (p_this->file_count >= UINT16_MAX || next_po2 >= UINT16_MAX){
            printf("Uint16 max size reached, can't add any more files to this HatchArchive!\n");
            return NULL;
        }



        HatchFileHandle *new_files = realloc(p_this->files, sizeof(HatchFileHandle) * next_po2);
        uint32_t *new_hashes = realloc(p_this->hashes, sizeof(HatchFileHandle) * next_po2);

        if (new_files == NULL || new_hashes == NULL){
            printf("Reallocation for more HatchFileHeaders failed!\n");
            //if (p_this->files){free(p_this->files);}
            //if (p_this->hashes){free(p_this->hashes);}
            return NULL;
        } else {
            p_this->files = new_files;
            p_this->hashes = new_hashes;
            p_this->file_alloc_count = next_po2;
            printf("Reallocated successfully; %u, %u\n", p_this->file_count, next_po2);
        }
    }

    p_this->file_count = new_file_count;

    return &p_this->files[p_this->file_count - 1];
}

HatchArchive *HatchArchive_new(){
    HatchArchive *p_this = malloc(sizeof(HatchArchive));
    p_this->hashes = NULL;
    p_this->files = NULL;
    p_this->major = 1; p_this->minor = 0; p_this->patch = 0;

    HatchArchive_init(p_this, 0);

    return p_this;
}

void HatchArchive_init(HatchArchive *p_this, uint16_t p_init_file_count){
    p_this->file_count = 0;

    int current_shift_offset = 0;
    for(int file_cnt = p_init_file_count; file_cnt > 0; file_cnt >>= 1){
        current_shift_offset++;
    }

    p_this->file_alloc_count = 1 << (current_shift_offset);

    p_this->hashes = malloc(sizeof(uint32_t) * p_this->file_alloc_count);
    p_this->files = malloc(sizeof(HatchFileHandle) * p_this->file_alloc_count);


    p_this->major = 1; p_this->minor = 0; p_this->patch = 0;

    printf("INIT STATUS: %u, %u\n", p_init_file_count, p_this->file_alloc_count);
}

int HatchArchive_open(HatchArchive *p_this, const char *p_path){
    PTHIS_CHECK(0);

    DEBUGGING("Opening archive: %s\n", p_path);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open archive at %s\n", p_path); return 0;}

    return internal_HatchArchive_readwrite(p_this, cfile, PASS_READ);
}

int HatchArchive_load(HatchArchive *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);
    fseek(cfile, 0, SEEK_SET);

    return internal_HatchArchive_readwrite(p_this, cfile, PASS_READ);
}

int HatchArchive_save(HatchArchive *p_this, const char *p_path){
    PTHIS_CHECK(0);

    DEBUGGING("Saving archive: %s\n", p_path);

    FILE *cfile = fopen(p_path, "wb");

    if(!cfile){ printf("Could not open archive at %s\n", p_path); return 0;}

    return internal_HatchArchive_readwrite(p_this, cfile, PASS_WRITE_1);
}

bool HatchArchive_has_file_name(HatchArchive *p_this, const char *p_filename){
    uint32_t file_hash = HatchHashing_crc32_default(p_filename, strlen(p_filename));

    HatchFileHandle *file = HatchArchive_get_handle(p_this, file_hash);
    return file != NULL;
}

HatchFileHandle *HatchArchive_add_file_data(HatchArchive *p_this, uint8_t *p_data, const size_t p_data_size, const uint32_t p_flags){
    PTHIS_CHECK(NULL);

    HatchFileHandle *new_handle = internal_HatchArchive_add_handle(p_this);

    new_handle->data_flag = p_flags;
    new_handle->data = p_data;
    new_handle->size = p_data_size;

    return new_handle;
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

int HatchFileHandle_open(HatchFileHandle *p_this, const char *p_path){
    PTHIS_CHECK(0);

    FILE *cfile = fopen(p_path, "rb");

    fseek(cfile, p_this->offset, SEEK_SET);

    size_t read_bytes;

    p_this->data = (uint8_t *) malloc(p_this->size);

    if (p_this->size != p_this->compressed_size){
        printf("TODO: Implement file decompression. Dumping raw compressed file without decompressing.\n");

        read_bytes = fread(p_this->data, p_this->compressed_size, sizeof(uint8_t), cfile);
    } else {
        read_bytes = fread(p_this->data, p_this->size, sizeof(uint8_t), cfile);
    }

    if (p_this->data_flag & HATCHFILE_ENCRYPTED){
        internal_HatchFileHandle_encryption(p_this, false);
    }

    fclose(cfile);
    return read_bytes;
}

int HatchFileHandle_close(HatchFileHandle *p_this){
    PTHIS_CHECK(0);

    if (p_this->data){
        free(p_this->data);
    }

    return 0;
}

#undef PTHIS_CHECK
