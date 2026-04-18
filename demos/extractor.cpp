#include <assert.h>
#include <stdio.h>
#include <filesystem>
#include <stdlib.h>
#include <string.h>

const size_t string_buf_size = 512;
static const char *res_prefix = "Resources/";
static const char *raw_prefix = "RawFiles/";
static const char *out_hatch_file = "Data_writetest_comp.hatch";

size_t res_prefix_len = strlen(res_prefix);
size_t raw_prefix_len = strlen(raw_prefix);

/***
 * HatchExtractor demo
 *
 * Takes two arguments:
 * * A path to a Data.hatch file
 * * A path to a text file containing a list of file names
 *
 * And then with those, it will do a couple things:
 * * Read the file names line by line and see if those files can be matched to files in the Data.hatch file
 * * Extract matched files to Resources/
 * * Extract unidentified files to RawFiles/, attempting to identify their extension by file magic.
 * * If a file list is provided, will write back the matched files to out_hatch_file
*/

extern "C" {
    #include "hatch_formats/archive.h"
    #include "hatch_formats/hashes.h"
}

const char *detect_filetype(void *magic){
    if (not memcmp(magic, "GIF", 3)){return ".gif";}
    else if (not memcmp((uint8_t *)magic + 1, "PNG", 3)){ return ".png";}
    else if (not memcmp(magic, "OggS", 4)){return ".ogg";}
    //TODO: this should check the secondary magic, since "RIFF" in itself may not be wav...
    else if (not memcmp(magic, "RIFF", 4)){return ".wav";}
    //imposter bytecode, ie. hsl script bytecode
    else if (not memcmp(magic, "HTVM", 4)){return ".ibc"; }
    //the engine uses various xml formats, this could be tmx or dae whatever
    else if (not memcmp(magic, "<?xml", 5)){return ".xml";}
    else if (not memcmp(magic, "SPR", 3)){return ".anim.bin";}
    else if (not memcmp(magic, "HMDL", 4)){return ".hmdl";}
    else if (not memcmp(magic, "Kaydara FBX Binary", 18)){return ".fbx";}
    /*else if (magic.find("HPAL") != std::string::npos){
        return ".hpal";
    }
    else if (magic.find("TCOL") != std::string::npos){
        return ".tcol";
    }*/
    else {return ".bin";}
}

int main(int arg_count, char **arg_vector){
    assert(arg_count >= 2);

    const char *archive_path = arg_vector[1];
    const char *file_list = arg_vector[2];
    HatchArchive archive, write_test;

    HatchArchive_init(&archive, archive_path);

    FILE *list_file = fopen(file_list, "r");

    if (list_file){
        char cur_filename[string_buf_size];

        int name_count = 0;

        while(!feof(list_file)){
            memset(cur_filename, 0, string_buf_size);
            fgets(cur_filename, string_buf_size, list_file);
            size_t filename_len = strlen(cur_filename);

            if(cur_filename[filename_len - 1] == '\n'){
                cur_filename[filename_len - 1] = '\0';
                filename_len--;
            }

            uint32_t file_hash = HatchHashing_crc32_default(cur_filename, filename_len);

            HatchFileHandle *file = HatchArchive_get_handle(&archive, file_hash);

            if (file != NULL){
                file->filename = (char *) calloc(filename_len + 1, sizeof(char));
                memcpy(file->filename, cur_filename, filename_len + 1);
            } else {
                printf("File %s at line %u is not in the archive\n", cur_filename, name_count);
            }
            name_count++;
        }
    }

    char fileout_path_buffer[string_buf_size];

    //TODO: Implement re-encryption
    const uint32_t fileout_flags = HATCHFILE_COMPRESSED;

    FILE *write_file;

    HatchArchive_init(&write_test, NULL);
    HatchArchive_resize(&write_test, archive.file_count);

    for (int i = 0; i < archive.file_count; i++){
        memset(fileout_path_buffer, 0, string_buf_size);

        bool final_file = i == (archive.file_count - 1);

        HatchFileHandle *handle = &archive.files[i];

        HatchFileHandle_extract(handle, archive_path);

        if(final_file){

        }

        size_t filename_len = handle->filename != NULL ? strlen(handle->filename) : 0;

        if(filename_len > 0){
            //printf("File identified: %s", handle->filename);
            memcpy(fileout_path_buffer, res_prefix, res_prefix_len);
            memcpy(fileout_path_buffer + res_prefix_len, handle->filename, filename_len);

            HatchArchive_add_file_data(&write_test, handle->hash, handle->data, handle->size, fileout_flags);
        } else {
            const char* ext = detect_filetype(handle->data);

            sprintf(fileout_path_buffer, "RawFiles/%u%s", handle->hash, ext);
        }

        std::filesystem::path parent_path = std::filesystem::path(fileout_path_buffer).parent_path();

        if (!std::filesystem::exists(parent_path)){
            std::filesystem::create_directories(parent_path);
        }

        write_file = fopen(fileout_path_buffer, "wb");

        if (write_file){
            fwrite(handle->data, sizeof(uint8_t), handle->size, write_file);
        }
        else {
            printf("Failed to open file %s\n", fileout_path_buffer);
        }

        HatchFileHandle_close(handle);
        fclose(write_file);
    }

    if (list_file){
        HatchArchive_save(&write_test, out_hatch_file);
    }

    return 0;
}
