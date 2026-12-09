#include "bookshelf_minigame.h"
#include <string.h>

void zc_bookshelf_minigame_start(ZCBookshelfMinigame *m) {
    if (!m) return;
    memset(m, 0, sizeof *m);
    m->active = 1;
    m->y = 166.0f;
}

int zc_bookshelf_minigame_step(ZCBookshelfMinigame *m, float game_time, float px, float py, int hold_cross, int back_pressed) {
    if (!m || !m->active) return 0;
    m->click_sound = 0;
    if (m->state == 0 && back_pressed) {
        m->active = 0;
        return -1;
    }
    if (m->state == 0) {
        if (hold_cross) {
            int in_book = (px >= 581.0f && px <= 581.0f + 32.0f && py >= m->y && py <= m->y + 64.0f);
            if (in_book || m->dragging) {
                m->dragging = 1;
                m->y = py - 32.0f;
                if (m->y > 166.0f) m->y = 166.0f;
                if (m->y <= 150.0f) {
                    m->y = 150.0f;
                    m->state = 1;
                    m->end_timer = game_time;
                    m->click_sound = 1;
                }
            }
        } else {
            m->dragging = 0;
        }
    } else if (m->state == 1) {
        if (game_time - m->end_timer > 1.5f) {
            m->active = 0;
            return 1;
        }
    }
    return 0;
}
