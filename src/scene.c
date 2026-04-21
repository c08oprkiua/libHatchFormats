#include "hatch_formats/scene.h"
#include "utils.h"
#include <stdlib.h>

MAP_ARRAY_API(HatchSceneEntity, property, HatchSceneEntity, uint32_t, HatchSceneVar)

extern int CPP_Scene_read(HatchScene *p_this, FILE *srwio_file);
extern int CPP_Scene_write(HatchScene *p_this, FILE *srwio_file);

int HatchScene_open(HatchScene *p_this, const char *p_path){
    PTHIS_CHECK(0);

    FILE *cfile = fopen(p_path, "rb");

    if(!cfile){ printf("Could not open scene at %s\n", p_path); return 0;}

    return CPP_Scene_read(p_this, cfile);
}

int HatchScene_load(HatchScene *p_this, uint8_t *p_data, size_t p_data_size){
    PTHIS_CHECK(0);

    FILE *cfile = tmpfile();

    fwrite(p_data, sizeof(uint8_t), p_data_size, cfile);

    fseek(cfile, 0, SEEK_SET);

    return CPP_Scene_read(p_this, cfile);
}
