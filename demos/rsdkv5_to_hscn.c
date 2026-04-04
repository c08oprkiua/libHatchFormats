#include "hatch_formats/scene.h"

#include <stdio.h>
#include <assert.h>
#include <stdlib.h>


#define READ_STRING(out)\
    fread(&string_buffer_len, sizeof(uint8_t), 1, rsdk_file);\
    out = (char *) malloc(string_buffer_len * sizeof(char));\
    fread(out, sizeof(char), string_buffer_len, rsdk_file);

int main(int arg_count, char * arg_vector[]){

    assert(arg_count >= 2);

    HatchScene out_scene;

    FILE *rsdk_file = fopen(arg_vector[1], "rb");

    if (rsdk_file){
        uint8_t string_buffer_len;
        char *string_buffer;

        uint32_t signature = 0;

        fread(&signature, sizeof(uint32_t), 1, rsdk_file);

        if (signature != 0x4E4353){ //"SCN"
            printf("Invalid RSDK signature\n");
            return 1;
        }

        //Stored in BGRA BE, but since LE -> BE conversions, it becomes RGBA when loaded into LE
        fread(&out_scene.editor_bg_1, sizeof(uint32_t), 1, rsdk_file);
        fread(&out_scene.editor_bg_2, sizeof(uint32_t), 1, rsdk_file);

        //skip some constants
        fseek(rsdk_file, 7, SEEK_CUR);

        //Stamp name
        READ_STRING(string_buffer);

        fseek(rsdk_file, 1, SEEK_CUR);

        fread(&out_scene.layer_count, sizeof(uint8_t), 1, rsdk_file);

        out_scene.layers = calloc(out_scene.layer_count, sizeof(HatchSceneLayer));

        for (int cur_layer_idx = 0; cur_layer_idx < out_scene.layer_count; cur_layer_idx++){
            HatchSceneLayer *cur_layer = &out_scene.layers[cur_layer_idx];

            READ_STRING(cur_layer->name);

            fread(&cur_layer->draw_behavior, sizeof(uint8_t), 1, rsdk_file);
            fread(&cur_layer->draw_group, sizeof(uint8_t), 1, rsdk_file);

            fread(&cur_layer->width, sizeof(uint16_t), 1, rsdk_file);
            fread(&cur_layer->height, sizeof(uint16_t), 1, rsdk_file);

            fread(&cur_layer->relative_y, sizeof(uint16_t), 1, rsdk_file); //CHECK
            fread(&cur_layer->constant_y, sizeof(uint16_t), 1, rsdk_file); //CHECK

            fread(&cur_layer->scroll_info_count, sizeof(uint16_t), 1, rsdk_file);

            cur_layer->scroll_info = calloc(cur_layer->scroll_info_count, sizeof(HatchSceneScrollData));

            for (int scroll_idx = 0; scroll_idx < cur_layer->scroll_info_count; scroll_idx++){
                HatchSceneScrollData *cur_scroll = &cur_layer->scroll_info[scroll_idx];
                fread(&cur_scroll->relative_parallax, sizeof(uint16_t), 1, rsdk_file);
                fread(&cur_scroll->constant_parallax, sizeof(uint16_t), 1, rsdk_file);
                fread(&cur_scroll->can_deform, sizeof(uint8_t), 1, rsdk_file);
                fseek(rsdk_file, 1, SEEK_CUR);
            }

            // funny story: This is zlib compressed data in both HSCN and RSDK.
            // If you've noticed so far, HSCN is a *lot* like RSDK.
            // I'm not gonna bother actually processing this data
            fread(&cur_layer->scroll_index_data_compressed_size, sizeof(uint32_t), 1, rsdk_file);
            fread(&cur_layer->scroll_index_data_uncompressed_size, sizeof(uint32_t), 1, rsdk_file);
            cur_layer->scroll_indexes = malloc(sizeof(uint8_t) * cur_layer->scroll_index_data_compressed_size);
            fread(cur_layer->scroll_indexes, sizeof(uint8_t), cur_layer->scroll_index_data_compressed_size, rsdk_file);

            fread(&cur_layer->tile_data_compressed_size, sizeof(uint32_t), 1, rsdk_file);
            fread(&cur_layer->tile_data_uncompressed_size, sizeof(uint32_t), 1, rsdk_file);
            cur_layer->tile_data = malloc(sizeof(uint8_t) * cur_layer->tile_data_compressed_size);
            fread(cur_layer->tile_data, sizeof(uint8_t), cur_layer->tile_data_compressed_size, rsdk_file);
        }

        fread(&out_scene.entity_count, sizeof(uint8_t), 1, rsdk_file);
        out_scene.entities = malloc(sizeof(HatchSceneEntity) * out_scene.entity_count);

        for(int cur_ent_idx = 0; cur_ent_idx < out_scene.entity_count; cur_ent_idx++){
            HatchSceneEntity *cur_ent = &out_scene.entities[cur_ent_idx];

            fread(&cur_ent->hash.a, sizeof(uint32_t), 1, rsdk_file);
            fread(&cur_ent->hash.b, sizeof(uint32_t), 1, rsdk_file);
            fread(&cur_ent->hash.c, sizeof(uint32_t), 1, rsdk_file);
            fread(&cur_ent->hash.d, sizeof(uint32_t), 1, rsdk_file);

            fread(&cur_ent->property_count, sizeof(uint8_t), 1, rsdk_file);

            cur_ent->property_hashes = malloc(sizeof(uint32_t) * cur_ent->property_count);
            cur_ent->property_types = malloc(sizeof(uint8_t) * cur_ent->property_count);
            cur_ent->property_values = calloc(cur_ent->property_count, sizeof(HatchSceneVar));

            for (int cur_prop_idx = 0; cur_prop_idx < cur_ent->property_count; cur_prop_idx++){
                fread(&cur_ent->property_hashes[cur_prop_idx].a, sizeof(uint32_t), 1, rsdk_file);
                fread(&cur_ent->property_hashes[cur_prop_idx].b, sizeof(uint32_t), 1, rsdk_file);
                fread(&cur_ent->property_hashes[cur_prop_idx].c, sizeof(uint32_t), 1, rsdk_file);
                fread(&cur_ent->property_hashes[cur_prop_idx].d, sizeof(uint32_t), 1, rsdk_file);
                fread(&cur_ent->property_types[cur_prop_idx], sizeof(uint8_t), 1, rsdk_file);
            }
        }
    }

    return 0;
}
