#ifndef ZC_CUTSCENE_H
#define ZC_CUTSCENE_H
#include <stdint.h>

typedef struct {
    float start_t, end_t;
    float x, y;
    int bubble_type; /* 0=speechBubble, 1=robotSpeechBubble, 2=speakingAnim, 3=exclamation */
    const char *line1;
    const char *line2;
} ZCCutsceneBeat;

typedef struct {
    int active;
    int map_id;
    int scene_id;
    uint32_t watched_mask;
    float time;
    float duration;
    float bar_progress; /* 0..1 */
    float cam_x, cam_y;
    int use_cam;
    float shake_amp;
    /* Ambient non-blocking dialog bubble (e.g. cracked wall) */
    const char *hint_line1;
    const char *hint_line2;
    float hint_timer;
    uint32_t hint_shown_mask;
} ZCCutsceneState;

void zc_cutscene_reset(ZCCutsceneState *cs, int map_id);
/* Returns 1 if a cutscene just started */
int zc_cutscene_check_triggers(ZCCutsceneState *cs, int map_id, float px, float py, int floor);
void zc_cutscene_step(ZCCutsceneState *cs, float dt, int skip_pressed);
/* Returns active beat (or NULL if none at current time) */
const ZCCutsceneBeat *zc_cutscene_current_beat(const ZCCutsceneState *cs);

#endif
