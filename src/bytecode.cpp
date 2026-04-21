#include "rwutils.hpp"
#include "hatch_formats/bytecode.h"
#include "hatch_formats/hashes.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define HATCH_BYTECODE_MAGIC "HVTM"

constexpr int supported_bytecode_version = 0x06;

SRWIO_FUNC int internal_Bytecode_readwrite(HSLBytecode *p_this, FILE *srwio_file){
    SRWIO_RWFUNC; SRWIO_STRINGFUNC;

    uint32_t magic;
    SRWIO_VAL(magic);

    if (memcmp(&magic, "HTVM", 4)){ //TODO: this probably doesn't work as-is
        printf("File magic check failed!\n");
        return 0;
    }

    SRWIO_VAL(p_this->version);
    SRWIO_VAL(p_this->options);

    if (p_this->version > supported_bytecode_version){
        printf("Bytecode version %u is over current maximum supported version\n", p_this->version);
        return 0;
    }

    bool has_debug_info = p_this->options & HAS_DEBUG_INFO;

    printf("Bytecode:\n\tVersion: %u\n\tDebug flags: %X\n", p_this->version, p_this->options);

    //These 2 bytes are currently just spacing
    fseek(srwio_file, 2, SEEK_CUR);

    SRWIO_VAL(p_this->function_count);

    printf("Functions: %u\n", p_this->function_count);

    if (p_this->function_count == 0){
        ERROR("Function count is 0!\n");
        return 0;
    }

    if constexpr (!SRWIO_IS_WRITING) {
        p_this->function_hashes = (uint32_t *) malloc(sizeof(uint32_t) * p_this->function_count);
        p_this->functions = (HSLFunction *) malloc(sizeof(HSLFunction) * p_this->function_count);
    }

    for (int i_func = 0; i_func < p_this->function_count; i_func++){
        HSLFunction *new_func = &p_this->functions[i_func];

        SRWIO_VAL(new_func->code_length);


        if (p_this->version < 0x0001){
            SRWIO_VAL(new_func->arg_count);
        } else {
            rwfunc(&new_func->arg_count, sizeof(uint8_t), 1, srwio_file);
            rwfunc(&new_func->min_arg_count, sizeof(uint8_t), 1, srwio_file);
        }

        if (p_this->version > 0x0002){
            SRWIO_VAL(new_func->opcode_count);
            new_func->opcode_count &= 0xFFFFFFFF;
        }

        new_func->hash = 0;
        SRWIO_VAL(new_func->hash);

        if constexpr (!SRWIO_IS_WRITING) {
            new_func->bytecode = (uint8_t *) malloc(new_func->code_length);
        }

        rwfunc(new_func->bytecode, sizeof(uint8_t), new_func->code_length, srwio_file);

        printf("New func:\n\tidx: %u\n\thash: %u\n\tbytecode length: %u\n\topcode count: %u\n\targ count: %u\n\tmin arg count: %u\n",
            i_func,
            new_func->hash,
            new_func->code_length,
            new_func->opcode_count,
            new_func->arg_count,
            new_func->min_arg_count
        );

        if (has_debug_info){
            printf("\tDebug lines size: %zu\n", new_func->code_length * sizeof(int));
            if constexpr (!SRWIO_IS_WRITING){
                new_func->lines = (int *) malloc(new_func->code_length * sizeof(int));
            }

            rwfunc(new_func->lines, sizeof(int), new_func->code_length, srwio_file);
        }

        SRWIO_VAL(new_func->const_count);

        if(!SRWIO_IS_WRITING){
            printf("\tConst count: %u\n", new_func->const_count);
            new_func->const_vars = (HSLVariable *) malloc(new_func->const_count * sizeof(HSLVariable));
        }

        for (int i_const = 0; i_const < new_func->const_count; i_const++){
            HSLVariable *cur = &new_func->const_vars[i_const];
            SRWIO_VAL(cur->type);

            switch (cur->type){
                case 1:{ //int
                    SRWIO_VAL(cur->i);
                    printf("Const %i; int: %i\n", i_const, cur->i);
                    break;
                }
                case 2:{ //float
                    SRWIO_VAL(cur->f); //This might cause issues?
                    printf("Const %i; float: %f\n", i_const, cur->f);
                    break;
                }
                case 3:{ //string
                    cur->str = strfunc(cur->str, srwio_file);
                    printf("Const %i; String: %s\n", i_const, cur->str);
                    break;
                }
                case 4:{ //hitbox
                    uint16_t hb_left, hb_top, hb_right, hb_bottom;
                    SRWIO_VAL(hb_left);
                    SRWIO_VAL(hb_top);
                    SRWIO_VAL(hb_right);
                    SRWIO_VAL(hb_bottom);

                    break;
                }
            }
        } //end i_const

        if (p_this->options & HAS_BYTECODE_VARNAMES){
            uint16_t num_locals, num_module_locals;
            SRWIO_VAL(num_locals);

            if (num_locals){
                for (int i_local = 0; i_local < num_locals; i_local++){
                    HSLDebugVariable var;
                    var.name = strfunc(var.name, srwio_file);
                    SRWIO_VAL(var.flags);
                }
            }

            SRWIO_VAL(num_module_locals);
            if (num_module_locals){
                for (int i_local = 0; i_local < num_module_locals; i_local++){
                    HSLDebugVariable var;
                    var.name = strfunc(var.name, srwio_file);
                    SRWIO_VAL(var.flags);
                }
            }
        }

        if (p_this->options & HAS_BREAKPOINTS){
            uint16_t breakpoint_count;
            if (breakpoint_count){
                for (int i_brk; i_brk < breakpoint_count; i_brk++){
                    uint32_t single_breakpoint;
                    SRWIO_VAL(single_breakpoint);
                }
            }
        }

    } //end i_func

    if (has_debug_info){
        SRWIO_VAL(p_this->token_count);

        if constexpr (!SRWIO_IS_WRITING){
            p_this->token_hashes = (uint32_t *) malloc(sizeof(uint32_t) * p_this->token_count);
            p_this->token_names = (char **) malloc(sizeof(char *) * p_this->token_count);
        }

        for (int i_tok = 0; i_tok < p_this->token_count; i_tok++){
            p_this->token_names[i_tok] = strfunc(p_this->token_names[i_tok], srwio_file);
            uint32_t str_hash = HatchHashing_murmur_default(p_this->token_names[i_tok], strlen(p_this->token_names[i_tok]));

            printf("Token %u:\n\tName: %s\n\tHash: %u\n", i_tok ,p_this->token_names[i_tok], str_hash);

            HSLFunction *tokened = HSLBytecode_get_function(p_this, str_hash);

            if (tokened){
                tokened->name = p_this->token_names[i_tok];
            } else {
                printf("\tDebug name %s not mapped to any function!\n", p_this->token_names[i_tok]);
            }
        } //end i_tok
    }

    if (p_this->options & HAS_SOURCE_FILENAME){
        p_this->source_file = strfunc(p_this->source_file, srwio_file);
        printf("Source file name : %s\n", p_this->source_file);
    }

    fclose(srwio_file);
    return 1;
}

extern "C" int CPP_Bytecode_read(HSLBytecode *p_this, FILE *srwio_file){
    return internal_Bytecode_readwrite<SRWIO_READ>(p_this, srwio_file);
}

extern "C" int CPP_Bytecode_write(HSLBytecode *p_this, FILE *srwio_file){
    return internal_Bytecode_readwrite<SRWIO_WRITE>(p_this, srwio_file);
}
