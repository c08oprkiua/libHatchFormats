#ifndef LIBHATCHFMTS_HSCN_H
#define LIBHATCHFMTS_HSCN_H

#include <stdint.h>

#include "utils.h"

/**
 *
 *
 *
 */

typedef struct HatchSceneScrollData {

    uint16_t relative_parallax, constant_parallax;
    uint8_t can_deform;
} HatchSceneScrollData;

typedef struct HatchSceneLayer {
    const char *name;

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

    uint32_t editor_bg_1, editor_bg_2;

    uint8_t kit_count, layer_count;
    uint8_t major, minor, patch;

    HatchSceneLayer *layers;

} HatchScene;

int HatchScene_open(HatchScene *p_this, const char *p_path);

int HatchScene_load(HatchScene *p_this, uint8_t *p_data, size_t p_data_size);

#endif
