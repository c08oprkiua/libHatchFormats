#include <assert.h>
#include <stdio.h>
#include <filesystem>
#include <stdlib.h>
#include <string.h>

const size_t string_buf_size = 512;
static const char *res_prefix = "Resources/";
static const char *raw_prefix = "RawFiles/";
static const char *out_hatch_file = "Data_writetest.hatch";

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

const char * detect_filetype(void *magic){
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

    HatchArchive archive, write_test;

    assert(arg_count >= 2);

    const char *archive_path = arg_vector[1];
    const char *file_list = arg_vector[2];

    HatchArchive_open(&archive, archive_path);
    HatchArchive_init(&write_test, 5);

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
                file->filename = (char *) malloc(filename_len);
                memset(file->filename, 0, filename_len);
                memcpy(file->filename, cur_filename, filename_len);
            } else {
                printf("File %s at line %u is not in the archive\n", cur_filename, name_count);
            }
            name_count++;
        }
    }

    const int buffsize = 512;
    char buff[buffsize];

    FILE *write;

    for (int i = 0; i < archive.file_count; i++){
        memset(buff, 0, buffsize);
        HatchFileHandle *handle = &archive.files[i];
        HatchFileHandle *writeout_file = NULL;

        HatchFileHandle_open(handle, archive_path);

        if(handle->filename && strlen(handle->filename) > 0){
            sprintf(buff, "Resources/%s", handle->filename);

            writeout_file = HatchArchive_add_file_data(&write_test, handle->data, handle->size, 0);
            memcpy(writeout_file, handle, sizeof(HatchFileHandle));
            writeout_file->data_flag = 0;
        } else {
            const char* ext = detect_filetype(handle->data);

            sprintf(buff, "RawFiles/%u%s", handle->hash, ext);
        }

        std::filesystem::path parent = std::filesystem::path(buff).parent_path();

        if (!std::filesystem::exists(parent)){
            std::filesystem::create_directories(parent);
        }

        //TODO: Implement re-encryption and compression
        handle->data_flag = 0;

        write = fopen(buff, "wb");

        if (write){
            fwrite(handle->data, sizeof(uint8_t), handle->size, write);
        }
        else {
            printf("Failed to open file %s\n", buff);
        }

        if (writeout_file){
            //Don't close the file because that will free the data
            handle->data = NULL;
        } else {
            HatchFileHandle_close(handle);
        }

        fclose(write);
    }

    if (list_file){
        HatchArchive_save(&write_test, out_hatch_file);
    }

    return 0;
}
