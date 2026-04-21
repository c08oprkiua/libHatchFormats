#include "rwutils.hpp"
#include "hatch_formats/scene.h"
#include <stdlib.h>

constexpr int scene_magic = 0x4E435348; //'HSCN'

SRWIO_FUNC int internal_HatchScene_readwrite(HatchScene *p_this, FILE *cfile){
    SRWIO_RWFUNC; SRWIO_STRINGFUNC;

    if constexpr (SRWIO_IS_WRITING){
        fwrite(&scene_magic, sizeof(uint32_t), 1, cfile);
    }
    else {
        uint32_t magic;

        fread(&magic, sizeof(uint32_t), 1, cfile);

        if (magic != scene_magic){
            printf("Magic check failed on Hatch scene\n");
            return 0;
        }
    }

    rwfunc(&p_this->major, sizeof(uint8_t), 1, cfile);
    rwfunc(&p_this->minor, sizeof(uint8_t), 1, cfile);
    rwfunc(&p_this->patch, sizeof(uint8_t), 1, cfile);

    //LOAD TILESET

    rwfunc(&p_this->editor_bg_1, sizeof(uint32_t), 1, cfile);
    rwfunc(&p_this->editor_bg_2, sizeof(uint32_t), 1, cfile);

    //NOTE: This is exactly how Hatch checks it; it does not check major/minor
    if (p_this->patch > 1){
        fseek(cfile, 1, SEEK_CUR);
    }

    rwfunc(&p_this->kit_count, sizeof(uint8_t), 1, cfile);
    rwfunc(&p_this->layer_count, sizeof(uint8_t), 1, cfile);

    if (p_this->layer_count > 0){
        if constexpr (!SRWIO_IS_WRITING){
            p_this->layers = (HatchSceneLayer *) malloc(sizeof(HatchSceneLayer) * p_this->layer_count);
        }

        for (int i_layer = 0; i_layer < p_this->layer_count; i_layer++){
            HatchSceneLayer *current_layer = &p_this->layers[i_layer];

            current_layer->name = strfunc(current_layer->name, cfile);

            rwfunc(&current_layer->draw_behavior, sizeof(uint8_t), 1, cfile);
            rwfunc(&current_layer->draw_group, sizeof(uint8_t), 1, cfile);
            rwfunc(&current_layer->width, sizeof(uint16_t), 1, cfile);
            rwfunc(&current_layer->height, sizeof(uint16_t), 1, cfile);

            rwfunc(&current_layer->relative_y, sizeof(uint16_t), 1, cfile);
            rwfunc(&current_layer->constant_y, sizeof(uint16_t), 1, cfile);

            rwfunc(&current_layer->scroll_info_count, sizeof(uint16_t), 1, cfile);

            if constexpr (!SRWIO_IS_WRITING) {
                if (current_layer->scroll_info_count > 0){
                    current_layer->scroll_info =
                        (HatchSceneScrollData *) malloc(sizeof(HatchSceneScrollData) * current_layer->scroll_info_count);
                }
            }

            for (uint16_t cur_scroll_idx = 0; cur_scroll_idx < current_layer->scroll_info_count; cur_scroll_idx++){
                HatchSceneScrollData *current_scroll = &current_layer->scroll_info[cur_scroll_idx];

                rwfunc(&current_scroll->relative_parallax, sizeof(uint16_t), 1, cfile);
                rwfunc(&current_scroll->constant_parallax, sizeof(uint16_t), 1, cfile);
                rwfunc(&current_scroll->can_deform, sizeof(uint8_t), 1, cfile);
                //unused padding
                fseek(cfile, 1, SEEK_CUR);
            }

            //TODO: read/write branching for compressing/decompressing this data
            // This is currently set up for a very scuffed skip-read

            rwfunc(&current_layer->scroll_index_data_compressed_size, sizeof(uint32_t), 1, cfile);
            rwfunc(&current_layer->scroll_index_data_uncompressed_size, sizeof(uint32_t), 1, cfile);
            //TODO: Zlib decompression
            fseek(cfile, current_layer->scroll_index_data_compressed_size, SEEK_CUR);

            rwfunc(&current_layer->tile_data_compressed_size, sizeof(uint32_t), 1, cfile);
            rwfunc(&current_layer->tile_data_uncompressed_size, sizeof(uint32_t), 1, cfile);
            //TODO: Zlib decompression
            fseek(cfile, current_layer->tile_data_compressed_size, SEEK_CUR);
        }
    }

    rwfunc(&p_this->class_count, sizeof(uint16_t), 1, cfile);

    if constexpr (!SRWIO_IS_WRITING){
        p_this->classes = (HatchSceneClass *) malloc(p_this->class_count * sizeof(HatchSceneClass));
    }

    for (int class_idx = 0; class_idx < p_this->class_count; class_idx++){
        HatchSceneClass *cur_class = &p_this->classes[class_idx];

        cur_class->class_name = strfunc(cur_class->class_name, cfile);

        rwfunc(&cur_class->property_count, sizeof(uint8_t), 1, cfile);

        if constexpr (!SRWIO_IS_WRITING){
            cur_class->property_names = (char **) calloc(sizeof(char *), cur_class->property_count);
            cur_class->property_types = (uint8_t *) calloc(sizeof(uint8_t), cur_class->property_count);
        }

        for (int prop_idx = 0; prop_idx < cur_class->property_count; prop_idx++){
            cur_class->property_names[prop_idx] = strfunc(cur_class->property_names[prop_idx], cfile);
            rwfunc(&cur_class->property_types[prop_idx], sizeof(uint8_t), 1, cfile);
        }
    }

    rwfunc(&p_this->entity_count, sizeof(uint16_t), 1, cfile);
    if constexpr (!SRWIO_IS_WRITING){
        p_this->entities = (HatchSceneEntity *) calloc(p_this->entity_count, sizeof(HatchSceneEntity));
    }

    for (int i_ent = 0; i_ent < p_this->entity_count; i_ent++){
        HatchSceneEntity *cur_entity = &p_this->entities[i_ent];

        //The engine recognizes a magic hash of
        // {.a = 0x19191919, .b = 0x29292929, .c = 0x39393939, .d = 0x49494949}
        // for skipping entities of an "unknown" class.
        rwfunc(&cur_entity->hash.a, sizeof(uint32_t), 1, cfile);
        rwfunc(&cur_entity->hash.b, sizeof(uint32_t), 1, cfile);
        rwfunc(&cur_entity->hash.c, sizeof(uint32_t), 1, cfile);
        rwfunc(&cur_entity->hash.d, sizeof(uint32_t), 1, cfile);

        //engine converts these to floats; `float = uint32_t / 65536.0` when reading
        rwfunc(&cur_entity->initial_x, sizeof(uint32_t), 1, cfile);
        rwfunc(&cur_entity->initial_y, sizeof(uint32_t), 1, cfile);

        rwfunc(&cur_entity->filter, sizeof(uint8_t), 1, cfile);
        rwfunc(&cur_entity->property_count, sizeof(uint8_t), 1, cfile);

        if constexpr (!SRWIO_IS_WRITING){
            cur_entity->property_hashes = (HatchSceneHash *) malloc(sizeof(HatchSceneHash) * cur_entity->property_count);
            cur_entity->property_types = (uint8_t *) malloc(sizeof(uint8_t) * cur_entity->property_count);
            cur_entity->property_values = (HatchSceneVar *) calloc(sizeof(HatchSceneVar), cur_entity->property_count);
        }

        for(int i_prop = 0; i_prop < cur_entity->property_count; i_prop++){
            rwfunc(&cur_entity->property_hashes[i_prop].a, sizeof(uint32_t), 1, cfile);
            rwfunc(&cur_entity->property_hashes[i_prop].b, sizeof(uint32_t), 1, cfile);
            rwfunc(&cur_entity->property_hashes[i_prop].c, sizeof(uint32_t), 1, cfile);
            rwfunc(&cur_entity->property_hashes[i_prop].d, sizeof(uint32_t), 1, cfile);

            rwfunc(&cur_entity->property_types[i_prop], sizeof(uint8_t), 1, cfile);

            switch (cur_entity->property_types[i_prop]) {
				case HSCN_VAR_INT8:
				case HSCN_VAR_UINT8:
                    rwfunc(&cur_entity->property_values[i_prop].integer_8, sizeof(uint8_t), 1, cfile);
					break;
				case HSCN_VAR_INT16:
				case HSCN_VAR_UINT16:
					rwfunc(&cur_entity->property_values[i_prop].integer_16, sizeof(uint16_t), 1, cfile);
					break;
				case HSCN_VAR_ENUM:
				case HSCN_VAR_BOOL:
				case HSCN_VAR_COLOR:
				case HSCN_VAR_INT32:
				case HSCN_VAR_UINT32:
				case HSCN_VAR_UNKNOWN:
					rwfunc(&cur_entity->property_values[i_prop].integer_32, sizeof(uint32_t), 1, cfile);
					break;
				case HSCN_VAR_VECTOR2:
				    //Vector 2 is first x, then y, when read. each value is converted to float the same was as before:
					// `float = uint32_t / 65536.0`.
				    rwfunc(&cur_entity->property_values[i_prop].vec2, sizeof(uint64_t), 1, cfile);
					break;
				case HSCN_VAR_STRING:
                    rwfunc(&cur_entity->property_values[i_prop].str.length, sizeof(uint16_t), 1, cfile);

                    if constexpr (!SRWIO_IS_WRITING){
                        cur_entity->property_values[i_prop].str.data = (uint16_t *) calloc(sizeof(uint16_t), cur_entity->property_values[i_prop].str.length);
                    }

				    rwfunc(&cur_entity->property_values[i_prop].str.data, sizeof(uint16_t), cur_entity->property_values[i_prop].str.length, cfile);
					break;
				}
        }
    }

    fclose(cfile);

    return 0;
}

extern "C" int CPP_Scene_read(HatchScene *p_this, FILE *srwio_file){
    return internal_HatchScene_readwrite<SRWIO_READ>(p_this, srwio_file);
}

extern "C" int CPP_Scene_write(HatchScene *p_this, FILE *srwio_file){
    return internal_HatchScene_readwrite<SRWIO_WRITE>(p_this, srwio_file);
}
