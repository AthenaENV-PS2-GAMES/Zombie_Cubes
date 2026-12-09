#ifndef ZC_BOOKSHELF_MINIGAME_H
#define ZC_BOOKSHELF_MINIGAME_H

typedef struct {
    int active;
    int state;   /* 0 = waiting/dragging, 1 = pulled down waiting 1.5s */
    int dragging;
    float y;
    float end_timer;
    int click_sound;
} ZCBookshelfMinigame;

void zc_bookshelf_minigame_start(ZCBookshelfMinigame *m);
/* Returns 0 while active, 1 on completion, -1 on cancel. */
int zc_bookshelf_minigame_step(ZCBookshelfMinigame *m, float game_time, float px, float py, int hold_cross, int back_pressed);

#endif
