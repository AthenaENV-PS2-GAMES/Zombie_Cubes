#ifndef ZC_GAME_OVER_H
#define ZC_GAME_OVER_H
/* Scene2D sequence from GameScreen.doGameOver. Cosmetic render clock. */
typedef struct {float time;int active;} ZCGameOver;
void zc_game_over_reset(ZCGameOver *state);
int zc_game_over_step(ZCGameOver *state,int dead,float delta);
float zc_game_over_banner_alpha(const ZCGameOver *state);
float zc_game_over_overlay_alpha(const ZCGameOver *state);
#endif
