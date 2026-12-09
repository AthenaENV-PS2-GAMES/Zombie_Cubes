#ifndef ZC_RELOAD_HUD_H
#define ZC_RELOAD_HUD_H
#include "game.h"
typedef struct {float x,y,fill;int visible;} ZCReloadHud;
ZCReloadHud zc_reload_hud(const ZCGame *game);
#endif
