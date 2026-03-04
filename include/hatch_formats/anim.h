#ifndef LIBHATCHFMTS_ANIM_H
#define LIBHATCHFMTS_ANIM_H

typedef struct HatchAnimation {

} HatchAnimation;

int HatchAnimation_open(HatchAnimation *p_this, const char *p_path);
int HatchAnimation_load(HatchAnimation *p_this, const char *p_path);


#endif
