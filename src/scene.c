#include "hatch_formats/scene.h"
#include "utils.h"
#include <stdio.h>


static int internal_HatchScene_readwrite(HatchScene *p_this, FILE *cfile){
    uint32_t magic;

    fread(&magic, sizeof(uint32_t), 1, cfile);

    if (magic != 0x4E435348){ //'HSCN'
        printf("Magic check failed on Hatch scene\n");
        return 0;
    }

    fread(&p_this->major, sizeof(uint8_t), 1, cfile);
    fread(&p_this->minor, sizeof(uint8_t), 1, cfile);
    fread(&p_this->patch, sizeof(uint8_t), 1, cfile);

    //LOAD TILESET

    fread(&p_this->editor_bg_1, sizeof(uint32_t), 1, cfile);
    fread(&p_this->editor_bg_2, sizeof(uint32_t), 1, cfile);

    //NOTE: This is exactly how Hatch checks it; it does not check major/minor
    if (p_this->patch > 1){
        fseek(cfile, 1, SEEK_CUR);
    }


    fread(&p_this->kit_count, sizeof(uint8_t), 1, cfile);
    fread(&p_this->layer_count, sizeof(uint8_t), 1, cfile);

    if (p_this->layer_count > 0){
        p_this->layers = (HatchSceneLayer *) malloc(sizeof(HatchSceneLayer) * p_this->layer_count);

        for (int cur_layer_idx = 0; cur_layer_idx < p_this->layer_count; cur_layer_idx++){
            HatchSceneLayer *current_layer = &p_this->layers[cur_layer_idx];

            //Read headered string
            uint8_t name_len;
            fread(&name_len, sizeof(uint8_t), 1, cfile);
            if (name_len > 0){
                current_layer->name = malloc(name_len * sizeof(char));
                fread((void *) current_layer->name, sizeof(char), name_len, cfile);
            }

            fread(&current_layer->draw_behavior, sizeof(uint8_t), 1, cfile);
            fread(&current_layer->draw_group, sizeof(uint8_t), 1, cfile);
            fread(&current_layer->width, sizeof(uint16_t), 1, cfile);
            fread(&current_layer->height, sizeof(uint16_t), 1, cfile);

            fread(&current_layer->relative_y, sizeof(uint16_t), 1, cfile);
            fread(&current_layer->constant_y, sizeof(uint16_t), 1, cfile);

            fread(&current_layer->scroll_info_count, sizeof(uint16_t), 1, cfile);

            if (&current_layer->scroll_info_count > 0){
                current_layer->scroll_info = malloc(sizeof(HatchSceneScrollData) * current_layer->scroll_info_count);
            }

            for (uint16_t cur_scroll_idx = 0; cur_scroll_idx < current_layer->scroll_info_count; cur_scroll_idx++){
                HatchSceneScrollData *current_scroll = &current_layer->scroll_info[cur_scroll_idx];

                fread(&current_scroll->relative_parallax, sizeof(uint16_t), 1, cfile);
                fread(&current_scroll->constant_parallax, sizeof(uint16_t), 1, cfile);
                fread(&current_scroll->can_deform, sizeof(uint8_t), 1, cfile);

                fseek(cfile, 1, SEEK_CUR);
            }

            fread(&current_layer->scroll_index_data_compressed_size, sizeof(uint32_t), 1, cfile);
            fread(&current_layer->scroll_index_data_uncompressed_size, sizeof(uint32_t), 1, cfile);
            //TODO: Zlib decompression
            fseek(cfile, current_layer->scroll_index_data_compressed_size, SEEK_CUR);


            fread(&current_layer->tile_data_compressed_size, sizeof(uint32_t), 1, cfile);
            fread(&current_layer->tile_data_uncompressed_size, sizeof(uint32_t), 1, cfile);
            //TODO: Zlib decompression
            fseek(cfile, current_layer->tile_data_compressed_size, SEEK_CUR);
        }





    }

    fclose(cfile);
}

int HatchScene_open(HatchScene *p_this, const char *p_path){
    PTHIS_CHECK(0);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open scene at %s\n", p_path); return 0;}

    return internal_HatchScene_readwrite(p_this, cfile);
}

int HatchScene_load(HatchScene *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);

    fseek(cfile, 0, SEEK_SET);

    return internal_HatchScene_readwrite(p_this, cfile);
}
