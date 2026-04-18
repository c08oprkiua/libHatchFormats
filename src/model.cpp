#include "rwutils.hpp"
#include "hatch_formats/model.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define HATCH_MODEL_MAGIC 0x484D444C // HMDL

SRWIO_FUNC int internal_MaterialInfo_readwrite(HatchMaterialInfo *p_this, FILE *srwio_file){
    SRWIO_RWFUNC; SRWIO_STRINGFUNC;

    char *texture_path;
    strfunc(texture_path, srwio_file);
    uint32_t color_idx;
    SRWIO_VAL(color_idx);
}

SRWIO_FUNC int internal_Model_readwrite(HatchModel *p_this, FILE *srwio_file){
    SRWIO_RWFUNC; SRWIO_STRINGFUNC;

    uint32_t magic;

    SRWIO_VAL(magic);

    uint8_t version; //should be 0 for now

    SRWIO_VAL(version);

    uint16_t mesh_count;

    SRWIO_VAL(mesh_count);

    uint32_t vertex_data_offset, normal_data_offset, uv_data_offset, color_data_offset, mesh_data_offset, material_data_offset, anim_data_offset;

    //TODO: Compute offsets in write mode

    SRWIO_VAL(vertex_data_offset);
    SRWIO_VAL(normal_data_offset);
    SRWIO_VAL(uv_data_offset);
    SRWIO_VAL(color_data_offset);
    SRWIO_VAL(mesh_data_offset);
    SRWIO_VAL(material_data_offset);
    SRWIO_VAL(anim_data_offset);

    fseek(srwio_file, vertex_data_offset, SEEK_SET);{
        uint32_t vertex_count;
        SRWIO_VAL(vertex_count);

        for (int i_vert = 0; i_vert < vertex_count; i_vert++){
            int64_t v_x, v_y, v_z;
            SRWIO_VAL(v_x);
            SRWIO_VAL(v_y);
            SRWIO_VAL(v_z);
        }
    }

    fseek(srwio_file, normal_data_offset, SEEK_SET);{
        uint32_t normal_count;
        SRWIO_VAL(normal_count);

        for (int i_norm = 0; i_norm < normal_count; i_norm++){
            int64_t n_x, n_y, n_z;
            SRWIO_VAL(n_x);
            SRWIO_VAL(n_y);
            SRWIO_VAL(n_z);
        }
    }

    fseek(srwio_file, uv_data_offset, SEEK_SET);{
        uint32_t uv_coord_count;
        SRWIO_VAL(uv_coord_count);

        for (int i_uv = 0; i_uv < uv_coord_count; i_uv++){
            uint64_t uv_x, uv_y;
            SRWIO_VAL(uv_x);
            SRWIO_VAL(uv_y);
        }
    }

    fseek(srwio_file, color_data_offset, SEEK_SET);{
        uint32_t color_count;
        SRWIO_VAL(color_count);

        for (int i_color; i_color < color_count; i_color++){
            uint8_t r, g, b, a;
            SRWIO_VAL(r);
            SRWIO_VAL(g);
            SRWIO_VAL(b);
            SRWIO_VAL(a);
        }
    }

    fseek(srwio_file, material_data_offset, SEEK_SET);{
        uint8_t material_count;
        SRWIO_VAL(material_count);

        if (material_count){
            char *material_name = (char *)malloc(512);
            strfunc(material_name, srwio_file);

            uint8_t content_flags;
            SRWIO_VAL(content_flags);

            //diffuse
            if(content_flags & 1){
                internal_MaterialInfo_readwrite<t_pass>(NULL, srwio_file);
            }
            //specular
            if(content_flags & 2){
                internal_MaterialInfo_readwrite<t_pass>(NULL, srwio_file);
            }
            //ambient
            if(content_flags & 4){
                internal_MaterialInfo_readwrite<t_pass>(NULL, srwio_file);
            }
            //emissive
            if(content_flags & 8){
                internal_MaterialInfo_readwrite<t_pass>(NULL, srwio_file);
            }
            //shininess
            if(content_flags & 16){
                float shininess, shininess_strength;
                internal_float_u8_readwrite<t_pass>(&shininess, srwio_file);
                internal_float_u8_readwrite<t_pass>(&shininess_strength, srwio_file);
            }
            //opacity
            if(content_flags & 32){
                float opacity;
                internal_float_u8_readwrite<t_pass>(&opacity, srwio_file);
            }




            free(material_name);
        }
    }

    fseek(srwio_file, anim_data_offset, SEEK_SET);{
        uint16_t anim_count;
        SRWIO_VAL(anim_count);

        if (anim_count){
            for (int i_anim = 0; i_anim < anim_count; i_anim++){
                char *anim_name = (char *) malloc(512);
                strfunc(anim_name, srwio_file);
                uint32_t start_frame, length;
                SRWIO_VAL(start_frame);
                SRWIO_VAL(length);
            }
        }
    }

    fseek(srwio_file, mesh_data_offset, SEEK_SET);{
        for (int i_mesh = 0; i_mesh < mesh_count; i_mesh++){
            char *mesh_name;
            strfunc(mesh_name, srwio_file);

            uint8_t vertex_typeflags;
            SRWIO_VAL(vertex_typeflags);
            // 1 == normal
            // 2 == uv
            // 4 == color
            // 8 == material
            if (vertex_typeflags & 8){
                uint8_t material_idx;
                SRWIO_VAL(material_idx);
            }

            uint32_t mesh_vertex_count, mesh_tri_count; //must be > 0
            SRWIO_VAL(mesh_vertex_count);
            SRWIO_VAL(mesh_tri_count);

            uint16_t mesh_frame_count; //must be > 0
            SRWIO_VAL(mesh_frame_count);

            for (int i_frame = 0; i_frame < mesh_frame_count; i_frame++){
                for (int i_vert = 0; i_vert < mesh_vertex_count; i_vert++){
                    uint32_t vertex_idx;
                    SRWIO_VAL(vertex_idx);
                }
            }

            if (vertex_typeflags & 1){ //normals
                for (int i_frame = 0; i_frame < mesh_frame_count; i_frame++){
                    for (int i_vert = 0; i_vert < mesh_vertex_count; i_vert++){
                        uint32_t normal_idx;
                        SRWIO_VAL(normal_idx);
                    }
                }
            }

            if (vertex_typeflags & 2){
                for (int i_frame = 0; i_frame < mesh_frame_count; i_frame++){
                    for (int i_vert = 0; i_vert < mesh_vertex_count; i_vert++){
                        uint32_t uvcoord_idx;
                        SRWIO_VAL(uvcoord_idx);
                    }
                }
            }

            if (vertex_typeflags & 4){
                for (int i_frame = 0; i_frame < mesh_frame_count; i_frame++){
                    for (int i_vert = 0; i_vert < mesh_vertex_count; i_vert++){
                        uint32_t color_idx;
                        SRWIO_VAL(color_idx);
                    }
                }
            }

            for (int i_tri = 0; i_tri < mesh_tri_count; i_tri++){
                uint32_t tri_idx_1, tri_idx_2, tri_idx_3;
                SRWIO_VAL(tri_idx_1);
                SRWIO_VAL(tri_idx_2);
                SRWIO_VAL(tri_idx_3);
            }
        }
    }
}
