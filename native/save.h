#ifndef ZC_SAVE_H
#define ZC_SAVE_H
#include "game.h"
#include "world.h"
int zc_save_prepare_dir(void);
int zc_forget_session(void);
int zc_save_session(const ZCGame *game,const ZCWorld *world);
int zc_load_session(ZCGame *game,ZCWorld *world);
int zc_save(const ZCGame *g);
int zc_load(ZCGame *g);
#endif
