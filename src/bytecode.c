#include "hatch_formats/bytecode.h"
#include "hatch_formats/hashes.h"

#include "utils.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>


const char *read_str(FILE *p_file){
    char strbuf[512];
    int strpos = 0;

    for (; strpos < 512; strpos++){
        strbuf[strpos] = fgetc(p_file);
        if (strbuf[strpos] == '\0'){
            break;
        }
    }

    const char *ret = (const char *) malloc(strpos * sizeof(char));
    memcpy((void *) ret, strbuf, strpos);

    return ret;
}

static int internal_HSLBytecode_readwrite(HSLBytecode *p_this, FILE *cfile){

    char magic[4];

    fread(magic, sizeof(char), 4, cfile);

    if (memcmp(magic, "HTVM", 4)){
        printf("File magic check failed!\n");
        return 0;
    }

    fread(&p_this->version, sizeof(uint8_t), 1, cfile);
    fread(&p_this->options, sizeof(uint8_t), 1, cfile);

    if (p_this->version > 0x0003){
        printf("Bytecode version %u is over current maximum supported version\n", p_this->version);
        return 0;
    }

    bool has_debug_info = p_this->options & HAS_DEBUG_INFO, has_source_filename = p_this->options & HAS_SOURCE_FILENAME;

    printf("Bytecode:\n\tVersion: %u\n\tDebug info: %b\n\tSource filename: %b\n", p_this->version, has_debug_info, has_source_filename);

    //These 2 bytes are currently just spacing
    fseek(cfile, 2, SEEK_CUR);

    fread(&p_this->function_count, sizeof(int), 1, cfile);

    printf("Functions: %u\n", p_this->function_count);

    if (p_this->function_count == 0){
        printf("Function count is 0!\n");
        return 0;
    }


    p_this->function_hashes = (uint32_t *) malloc(sizeof(uint32_t) * p_this->function_count);
    p_this->functions = (HSLFunction *) malloc(sizeof(HSLFunction) * p_this->function_count);

    for (int i = 0; i < p_this->function_count; i++){
        HSLFunction *new_func = &p_this->functions[i];

        fread(&new_func->code_length, sizeof(int), 1, cfile);

        if (p_this->version < 0x0001){
            fread(&new_func->arg_count, sizeof(int), 1, cfile);
        } else {
            fread(&new_func->arg_count, sizeof(uint8_t), 1, cfile);
            fread(&new_func->min_arg_count, sizeof(uint8_t), 1, cfile);
        }

        if (p_this->version > 0x0002){
            fread(&new_func->opcode_count, sizeof(uint32_t), 1, cfile);
            new_func->opcode_count &= 0xFFFFFFFF;
        }

        new_func->hash = 0;
        fread(&new_func->hash, sizeof(uint32_t), 1, cfile);

        new_func->bytecode = (uint8_t *) malloc(new_func->code_length);
        fread(new_func->bytecode, sizeof(uint8_t), new_func->code_length, cfile);

        printf("New func:\n\tidx: %u\n\thash: %u\n\tbytecode length: %u\n\topcode count: %u\n\targ count: %u\n\tmin arg count: %u\n",
            i,
            new_func->hash,
            new_func->code_length,
            new_func->opcode_count,
            new_func->arg_count,
            new_func->min_arg_count
        );

        if (has_debug_info){
            printf("\tDebug lines size: %zu\n", new_func->code_length * sizeof(int));
            new_func->lines = (int *) malloc(new_func->code_length * sizeof(int));

            fread(new_func->lines, sizeof(int), new_func->code_length, cfile);
        }


        fread(&new_func->const_count, sizeof(uint32_t), 1, cfile);
        printf("\tConst count: %u\n", new_func->const_count);

        if (new_func->const_count > 0){
            new_func->const_vars = (HSLVariable *) malloc(new_func->const_count * sizeof(HSLVariable));

            for (int i = 0; i < new_func->const_count; i++){
                HSLVariable *cur = &new_func->const_vars[i];
                fread(&cur->type, sizeof(uint8_t), 1, cfile);


                switch (cur->type){
                    case 1: //int
                        fread(&cur->i, sizeof(int), 1, cfile);
                        printf("Const %i; int: %i\n", i, cur->i);
                        break;
                    case 2: //float
                        fread(&cur->i, sizeof(int), 1, cfile);
                        printf("Const %i; float: %f\n", i, cur->f);
                        break;
                    case 3: //object
                        cur->str = read_str(cfile);
                        printf("Const %i; String: %s\n", i, cur->str);
                        break;
                }
            }
        }
    }

    if (has_debug_info){
        int token_count;
        fread(&token_count, sizeof(uint32_t), 1, cfile);
        p_this->token_count = token_count;

        if (token_count > 0){
            p_this->token_hashes = (uint32_t *) malloc(sizeof(uint32_t) * token_count);
            p_this->token_names = (const char **) malloc(sizeof(char *) * token_count);

            char token_str[512];

            for (int i = 0; i < token_count; i++){

                const char *token_str = read_str(cfile);
                uint32_t str_hash = HatchHashing_murmur_default(token_str, strlen(token_str));

                p_this->token_names[i] = token_str;
                p_this->token_hashes[i] = str_hash;

                printf("Token %u:\n\tName: %s\n\tHash: %u\n", i ,token_str, str_hash);

                HSLFunction *tokened = HSLBytecode_get_function(p_this, str_hash);

                if (tokened){
                    tokened->name = token_str;
                } else {
                    printf("\tDebug name %s not mapped to any function!\n", token_str);
                }
            }
        }
    }

    if (has_source_filename){
        p_this->source_file = (const char *) malloc(sizeof(char) * 512);

        fgets((char *) p_this->source_file, sizeof(char) * 512, cfile);

        printf("Source file name : %s\n", p_this->source_file);

    }

    fclose(cfile);
    return 1;
}

int HSLBytecode_open(HSLBytecode *p_this, const char *p_path){
    PTHIS_CHECK(0);

    printf("Opening bytecode: %s\n", p_path);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open bytecode at %s\n", p_path); return 0;}

    return internal_HSLBytecode_readwrite(p_this, cfile);
}

int HSLBytecode_load(HSLBytecode *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);

    fseek(cfile, 0, SEEK_SET);

    return internal_HSLBytecode_readwrite(p_this, cfile);
}



HSLFunction *HSLBytecode_get_function(HSLBytecode *p_this, const uint32_t p_hash){
    PTHIS_CHECK(NULL);

    if (p_this->function_count > 0){
        for (int i = 0; i < p_this->function_count; i++){
            if (p_hash == p_this->function_hashes[i]){
                return &p_this->functions[i];
            }
        }
    }
    return NULL;
}
