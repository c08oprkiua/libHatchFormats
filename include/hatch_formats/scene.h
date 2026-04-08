#ifndef LIBHATCHFMTS_HSCN_H
#define LIBHATCHFMTS_HSCN_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>

typedef enum HatchSceneVarType {
	HSCN_VAR_UINT8,
	HSCN_VAR_UINT16,
	HSCN_VAR_UINT32,
	HSCN_VAR_INT8,
	HSCN_VAR_INT16,
	HSCN_VAR_INT32,
	HSCN_VAR_ENUM,
	HSCN_VAR_BOOL,
	HSCN_VAR_STRING,
	HSCN_VAR_VECTOR2,
	HSCN_VAR_UNKNOWN,
	HSCN_VAR_COLOR
} HatchSceneVarType;

typedef struct HatchSceneString {
    uint16_t length;
    uint16_t *data;
} HatchSceneString;

typedef union HatchSceneVar {
    uint8_t integer_8;
    uint16_t integer_16;
    uint32_t integer_32;
    uint32_t color;
    uint32_t enumerator;
    uint32_t boolean;
    uint32_t unknown;
    uint64_t vec2;
    HatchSceneString str;
} HatchSceneVar;

typedef struct HatchSceneHash {
    uint32_t a, b, c, d;
} HatchSceneHash;

typedef struct HatchSceneClass {
    char *class_name;
    char **property_names;
    uint8_t *property_types;
    uint8_t property_count;
} HatchSceneClass;

typedef struct HatchSceneEntity {
    HatchSceneHash *property_hashes;
    uint8_t *property_types;
    HatchSceneVar *property_values;


    HatchSceneHash hash;
    uint32_t initial_x, initial_y;
    uint8_t filter, property_count;

} HatchSceneEntity;

typedef struct HatchSceneScrollData {
    uint16_t relative_parallax, constant_parallax;
    uint8_t can_deform;
} HatchSceneScrollData;

typedef struct HatchSceneLayer {
    char *name;

    uint16_t width, height;

    uint16_t relative_y, constant_y;
    uint16_t scroll_info_count;

    uint8_t draw_behavior, draw_group;

    HatchSceneScrollData *scroll_info;

    uint32_t scroll_index_data_compressed_size, scroll_index_data_uncompressed_size;
    uint8_t *scroll_indexes;

    uint32_t tile_data_compressed_size, tile_data_uncompressed_size;
    uint32_t *tile_data;
} HatchSceneLayer;

typedef struct HatchScene {
    HatchSceneLayer *layers;
    HatchSceneClass *classes;
    HatchSceneEntity *entities;

    uint32_t editor_bg_1, editor_bg_2;

    uint16_t class_count, entity_count;
    uint8_t kit_count, layer_count;
    uint8_t major, minor, patch;
} HatchScene;

HatchScene *HatchScene_new();
void HatchScene_delete();
int HatchScene_open(HatchScene *p_this, const char *p_path);
int HatchScene_save(HatchScene *p_this, const char *p_path);
int HatchScene_load(HatchScene *p_this, uint8_t *p_data, size_t p_data_size);

void HatchScene_add_entity(HatchScene *p_this, HatchSceneEntity *p_type);
bool HatchScene_remove_entity(HatchScene *p_this, uint32_t p_hash);

#ifdef __cplusplus
}
#endif

#endif
