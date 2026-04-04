#include "hatch_formats/scene.h"
#include "utils.h"
#include <stdlib.h>

MAP_ARRAY_API(HatchSceneEntity, property, HatchSceneEntity, uint32_t, HatchSceneVar)

const int scene_magic = 0x4E435348; //'HSCN'

static void internal_HatchScene_skip_property(uint8_t p_type, FILE *p_file){
    switch (p_type) {
	case HSCN_VAR_INT8:
	case HSCN_VAR_UINT8:
	    fseek(p_file, 1, SEEK_CUR);
		break;
	case HSCN_VAR_INT16:
	case HSCN_VAR_UINT16:
	    fseek(p_file, 2, SEEK_CUR);
		break;
	case HSCN_VAR_ENUM:
	case HSCN_VAR_BOOL:
	case HSCN_VAR_COLOR:
	case HSCN_VAR_INT32:
	case HSCN_VAR_UINT32:
	case HSCN_VAR_UNKNOWN:
		fseek(p_file, 4, SEEK_CUR);
		break;
	case HSCN_VAR_VECTOR2:
		fseek(p_file, 8, SEEK_CUR);
		break;
	case HSCN_VAR_STRING:
	    uint16_t skip_cnt;
		fread(&skip_cnt, sizeof(uint16_t), 1, p_file);
	    fseek(p_file, skip_cnt * 2, SEEK_CUR);
		break;
	}
}

static void internal_HatchScene_skip_properties(uint8_t p_num, FILE *p_file){
    for (uint8_t i = 0; i < p_num; i++){
        fseek(p_file, sizeof(uint32_t) * 4,SEEK_CUR);

        uint8_t type; fread(&type, sizeof(uint8_t), 1, p_file);
        internal_HatchScene_skip_property(type, p_file);
    }
}

static int internal_HatchScene_readwrite(HatchScene *p_this, FILE *cfile, const ReadWritePass p_pass){
    ReadWriteFunc *rwfunc = p_pass > PASS_READ ? &corrected_fwrite : &fread;
    ReadWriteHeaderString *rwstring = p_pass > PASS_READ ? &write_headered_string : &read_headered_string;

    if (p_pass == PASS_READ){
        uint32_t magic;

        fread(&magic, sizeof(uint32_t), 1, cfile);

        if (magic != scene_magic){
            printf("Magic check failed on Hatch scene\n");
            return 0;
        }
    }
    else {
        fwrite(&scene_magic, sizeof(uint32_t), 1, cfile);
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
        if (p_pass == PASS_READ){
            p_this->layers = (HatchSceneLayer *) malloc(sizeof(HatchSceneLayer) * p_this->layer_count);
        }

        for (int cur_layer_idx = 0; cur_layer_idx < p_this->layer_count; cur_layer_idx++){
            HatchSceneLayer *current_layer = &p_this->layers[cur_layer_idx];

            rwstring(current_layer->name, cfile);

            rwfunc(&current_layer->draw_behavior, sizeof(uint8_t), 1, cfile);
            rwfunc(&current_layer->draw_group, sizeof(uint8_t), 1, cfile);
            rwfunc(&current_layer->width, sizeof(uint16_t), 1, cfile);
            rwfunc(&current_layer->height, sizeof(uint16_t), 1, cfile);

            rwfunc(&current_layer->relative_y, sizeof(uint16_t), 1, cfile);
            rwfunc(&current_layer->constant_y, sizeof(uint16_t), 1, cfile);

            rwfunc(&current_layer->scroll_info_count, sizeof(uint16_t), 1, cfile);

            if (&current_layer->scroll_info_count > 0 && p_pass == PASS_READ){
                current_layer->scroll_info = malloc(sizeof(HatchSceneScrollData) * current_layer->scroll_info_count);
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

    if (p_pass == PASS_READ){
        p_this->classes = calloc(p_this->class_count, sizeof(HatchSceneClass));
    }

    for (int class_idx = 0; class_idx < p_this->class_count; class_idx++){
        HatchSceneClass *cur_class = &p_this->classes[class_idx];

        rwstring(cur_class->class_name, cfile);

        rwfunc(&cur_class->property_count, sizeof(uint8_t), 1, cfile);

        if(p_pass == PASS_READ){
            cur_class->property_names = calloc(sizeof(char *), cur_class->property_count);
            cur_class->property_types = calloc(sizeof(uint8_t), cur_class->property_count);
        }

        for (int prop_idx = 0; prop_idx < cur_class->property_count; prop_idx++){
            rwstring(cur_class->property_names[prop_idx], cfile);
            rwfunc(&cur_class->property_types[prop_idx], sizeof(uint8_t), 1, cfile);
        }
    }

    rwfunc(&p_this->entity_count, sizeof(uint16_t), 1, cfile);
    if (p_pass == PASS_READ){
        p_this->entities = calloc(p_this->entity_count, sizeof(HatchSceneEntity));
    }

    for (int ent_idx = 0; ent_idx < p_this->entity_count; ent_idx++){
        HatchSceneEntity *cur_entity = &p_this->entities[ent_idx];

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

        if (p_pass == PASS_READ){
            cur_entity->property_hashes = malloc(sizeof(HatchSceneHash) * cur_entity->property_count);
            cur_entity->property_types = malloc(sizeof(uint8_t) * cur_entity->property_count);
            cur_entity->property_values = calloc(sizeof(HatchSceneVar), cur_entity->property_count);
        }

        for(int prop_idx = 0; prop_idx < cur_entity->property_count; prop_idx++){
            rwfunc(&cur_entity->property_hashes[prop_idx].a, sizeof(uint32_t), 1, cfile);
            rwfunc(&cur_entity->property_hashes[prop_idx].b, sizeof(uint32_t), 1, cfile);
            rwfunc(&cur_entity->property_hashes[prop_idx].c, sizeof(uint32_t), 1, cfile);
            rwfunc(&cur_entity->property_hashes[prop_idx].d, sizeof(uint32_t), 1, cfile);

            rwfunc(&cur_entity->property_types[prop_idx], sizeof(uint8_t), 1, cfile);

            switch (cur_entity->property_types[prop_idx]) {
				case HSCN_VAR_INT8:
				case HSCN_VAR_UINT8:
                    rwfunc(&cur_entity->property_values[prop_idx].integer_8, sizeof(uint8_t), 1, cfile);
					break;
				case HSCN_VAR_INT16:
				case HSCN_VAR_UINT16:
					rwfunc(&cur_entity->property_values[prop_idx].integer_16, sizeof(uint16_t), 1, cfile);
					break;
				case HSCN_VAR_ENUM:
				case HSCN_VAR_BOOL:
				case HSCN_VAR_COLOR:
				case HSCN_VAR_INT32:
				case HSCN_VAR_UINT32:
				case HSCN_VAR_UNKNOWN:
					rwfunc(&cur_entity->property_values[prop_idx].integer_32, sizeof(uint32_t), 1, cfile);
					break;
				case HSCN_VAR_VECTOR2:
				    //Vector 2 is first x, then y, when read. each value is converted to float the same was as before:
					// `float = uint32_t / 65536.0`.
				    rwfunc(&cur_entity->property_values[prop_idx].vec2, sizeof(uint64_t), 1, cfile);
					break;
				case HSCN_VAR_STRING:
                    rwfunc(&cur_entity->property_values[prop_idx].str.length, sizeof(uint16_t), 1, cfile);

                    if (p_pass == PASS_READ){
                        cur_entity->property_values[prop_idx].str.data = calloc(sizeof(uint16_t), cur_entity->property_values[prop_idx].str.length);
                    }

				    rwfunc(&cur_entity->property_values[prop_idx].str.data, sizeof(uint16_t), cur_entity->property_values[prop_idx].str.length, cfile);
					break;
				}
        }
    }

    fclose(cfile);

    return 0;
}

int HatchScene_open(HatchScene *p_this, const char *p_path){
    PTHIS_CHECK(0);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open scene at %s\n", p_path); return 0;}

    return internal_HatchScene_readwrite(p_this, cfile, PASS_READ);
}

int HatchScene_load(HatchScene *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);

    fseek(cfile, 0, SEEK_SET);

    return internal_HatchScene_readwrite(p_this, cfile, PASS_READ);
}
