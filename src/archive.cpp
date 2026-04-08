#include "simple_readwrite.hpp"
#include "hatch_formats/archive.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "utils.h"

int internal_HatchFileHandle_pack(HatchFileHandle *p_this, FILE *p_file, uint64_t p_data_offset){
    uint64_t header_offset = ftell(p_file);

    p_this->offset = p_data_offset;
    fseek(p_file, p_data_offset, SEEK_SET);

    DEBUGGING("Writing %u: %zu (Compressed: %zu)\n", p_this->hash, p_this->size, p_this->compressed_size);
    size_t written_bytes = 0;

    if (p_this->data){
        written_bytes = fwrite(p_this->data, sizeof(uint8_t), p_this->compressed_size, p_file);
    } else {
        ERROR("No data provided to writeout!\n");
    }

    fseek(p_file, header_offset, SEEK_SET);
    return written_bytes;
}

SRWIO_FUNC int internal_Archive_readwrite(HatchArchive *p_this, FILE *srwio_file){
    SRWIO_RWFUNC;

    if constexpr (t_pass > SRWIO_READ){
        fwrite("HATCH", sizeof(char), 5, srwio_file);
    } else {
        char magic[5];
        fread(magic, sizeof(char), 5, srwio_file);

        if(memcmp(magic, "HATCH", 5)){
            ERROR("File magic for does not match that of a Hatch engine archive!\n");
            return 0;
        }
    }

    SRWIO_VAL(p_this->major);
    SRWIO_VAL(p_this->minor);
    SRWIO_VAL(p_this->patch);

    SRWIO_VAL(p_this->file_count);

    printf("Archive info:\n\tVersion %u.%u.%u\n\tFile count: %u\n",
        p_this->major,
        p_this->minor,
        p_this->patch,
        p_this->file_count
    );

    if constexpr (t_pass == SRWIO_READ){
        HatchArchive_resize(p_this, p_this->file_count);
    }

    constexpr uint64_t sizeof_header = (4 + 8 + 8 + 4 + 8);

    uint64_t data_start_offset = (p_this->file_count * sizeof_header) + ftell(srwio_file);

    for (int cur_file = 0; cur_file < p_this->file_count; cur_file++){
        HatchFileHandle *new_file = &p_this->files[cur_file];

        if constexpr (t_pass == SRWIO_READ){
            HatchFileHandle_init(new_file);
        }
        if constexpr (t_pass >= SRWIO_WRITE){
            HatchFileHandle_pack(new_file);

            data_start_offset += internal_HatchFileHandle_pack(new_file, srwio_file, data_start_offset);
            //If you need to align data to any sort of boundary (eg. 4 byte), here's where you'd do it
            data_start_offset += 1;
            DEBUGGING("Write offset: 0x%zX\n", data_start_offset);
        }

        SRWIO_VAL(new_file->hash);
        SRWIO_VAL(new_file->offset);
        SRWIO_VAL(new_file->size);
        SRWIO_VAL(new_file->data_flag);
        SRWIO_VAL(new_file->compressed_size);

        p_this->hashes[cur_file] = new_file->hash;
    }

    return p_this->file_count;
}

extern "C" int CPP_HatchArchive_read(HatchArchive *p_this, FILE *p_file){
    return internal_Archive_readwrite<SRWIO_READ>(p_this, p_file);
}

extern "C" int CPP_HatchArchive_write(HatchArchive *p_this, FILE *p_file){
    return internal_Archive_readwrite<SRWIO_WRITE_1>(p_this, p_file);
}

extern "C" int CPP_HatchArchive_write_2(HatchArchive *p_this, FILE *p_file){
    return internal_Archive_readwrite<SRWIO_WRITE_2>(p_this, p_file);
}
