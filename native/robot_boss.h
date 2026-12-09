#ifndef ZC_ROBOT_BOSS_H
#define ZC_ROBOT_BOSS_H

typedef struct {
    int active;
    int dead;
    float x, y;
    float hp, max_hp;
    float speed;
    int dir; /* 1=up, 3=right, 5=down, 7=left */
    float rotation;
    int state; /* 0=chase, 1=charging laser, 2=firing laser */
    float state_timer;
    float hit_timer;
    float dead_timer;
    int laser_len; /* tiles in dir */
    int boot_sound_trigger;
    int laser_sound_trigger;
} ZCRobotBoss;

void zc_robot_spawn(ZCRobotBoss *r, float x, float y, int hp, float speed);
/* Returns 1 if laser or contact damaged the player this tick. */
int zc_robot_step(ZCRobotBoss *r, float dt, float px, float py, int frozen);
/* Returns points awarded on hit/kill. */
int zc_robot_hit(ZCRobotBoss *r, float dmg);

#endif
