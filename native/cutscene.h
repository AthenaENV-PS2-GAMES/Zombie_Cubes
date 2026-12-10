#ifndef ZC_CUTSCENE_H
#define ZC_CUTSCENE_H
#include <stdint.h>

enum {
    ZC_CS_SPEAKER_PLAYER = 0,
    ZC_CS_SPEAKER_BOB    = 1,
    ZC_CS_SPEAKER_ROBOT  = 2,
    ZC_CS_SPEAKER_ZOMBIE = 3
};

/* One-shot event flags returned by zc_cutscene_step() */
enum {
    ZC_CS_EV_CLEAR_ENEMIES    = 1u << 0,
    ZC_CS_EV_LOCK_HOUSE_BOSS  = 1u << 1,
    ZC_CS_EV_SPAWN_HOUSE_BOSS = 1u << 2,
    ZC_CS_EV_HIDE_BOB_TILE    = 1u << 3,
    ZC_CS_EV_SPAWN_BOB_ZOMBIE = 1u << 4,
    ZC_CS_EV_SPAWN_LAB_BOSS   = 1u << 5,
    ZC_CS_EV_SPAWN_CASINO_BOSS= 1u << 6,
    ZC_CS_EV_DOOR_CLOSE_SFX   = 1u << 7,
    ZC_CS_EV_ZOMBIE_MOAN_SFX  = 1u << 8,
    ZC_CS_EV_ROBOT_BOOT_SFX   = 1u << 9
};

typedef struct {
    float start_t, end_t;
    float x, y;
    int bubble_type; /* 0=speechBubble, 1=robotSpeechBubble, 2=speakingAnim, 3=exclamation */
    int speaker;     /* ZC_CS_SPEAKER_* */
    const char *line1;
    const char *line2;
} ZCCutsceneBeat;

typedef struct {
    int active;
    int map_id;
    int scene_id;
    uint32_t watched_mask;
    uint32_t fired_events;
    float time;
    float duration;
    float bar_progress; /* 0..1 */
    float cam_x, cam_y;
    int use_cam;
    float shake_amp;
    /* Scripted player & actor positions matching Cutscenes.java */
    int move_player;
    float player_x, player_y;
    int bob_transforming;
    int bob_tile_removed;
    int show_small_zombie;
    float small_zombie_x, small_zombie_y;
    int show_big_boss_actor;
    float big_boss_x, big_boss_y;
    int show_robot_actor;
    int robot_actor_on;
    float robot_actor_x, robot_actor_y;
    /* Ambient non-blocking dialog bubble (e.g. cracked wall) */
    const char *hint_line1;
    const char *hint_line2;
    float hint_timer;
    uint32_t hint_shown_mask;
} ZCCutsceneState;

void zc_cutscene_reset(ZCCutsceneState *cs, int map_id);
/* Returns 1 if a cutscene just started */
int zc_cutscene_check_triggers(ZCCutsceneState *cs, int map_id, float px, float py, int floor);
/* Steps cutscene and returns bitmask of ZC_CS_EV_* events triggered this frame */
uint32_t zc_cutscene_step(ZCCutsceneState *cs, float dt, int skip_pressed);
/* Returns active beat (or NULL if none at current time) */
const ZCCutsceneBeat *zc_cutscene_current_beat(const ZCCutsceneState *cs);

#endif
