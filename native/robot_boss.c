#include "robot_boss.h"
#include <math.h>
#include <string.h>

void zc_robot_spawn(ZCRobotBoss *r, float x, float y, int hp, float speed) {
    if (!r) return;
    memset(r, 0, sizeof *r);
    r->active = 1;
    r->x = x; r->y = y;
    r->hp = (float)hp; r->max_hp = (float)hp;
    r->speed = speed > 0 ? speed : 1.5f;
    r->dir = 5;
}

int zc_robot_step(ZCRobotBoss *r, float dt, float px, float py, int frozen) {
    if (!r || !r->active) return 0;
    r->boot_sound_trigger = 0;
    r->laser_sound_trigger = 0;
    if (r->dead) {
        r->dead_timer += dt;
        if (r->dead_timer > 1.2f) r->active = 0;
        return 0;
    }
    if (r->hit_timer > 0) { r->hit_timer -= dt; if (r->hit_timer < 0) r->hit_timer = 0; }
    if (frozen) return 0;

    float dx = px - r->x, dy = py - r->y;
    if (fabsf(dx) > fabsf(dy)) {
        r->dir = dx >= 0 ? 3 : 7;
        r->rotation = dx >= 0 ? 90.f : 270.f;
    } else {
        r->dir = dy >= 0 ? 1 : 5;
        r->rotation = dy >= 0 ? 180.f : 0.f;
    }

    r->state_timer += dt;
    int hit_player = 0;
    if (r->state == 0) {
        float len = sqrtf(dx * dx + dy * dy);
        if (len > 4.f) {
            r->x += (dx / len) * r->speed;
            r->y += (dy / len) * r->speed;
        }
        if (r->state_timer >= 3.5f) {
            r->state = 1;
            r->state_timer = 0.f;
            r->boot_sound_trigger = 1;
        }
    } else if (r->state == 1) {
        /* Charging laser for 1.0s */
        if (r->state_timer >= 1.0f) {
            r->state = 2;
            r->state_timer = 0.f;
            r->laser_len = 12;
            r->laser_sound_trigger = 1;
        }
    } else if (r->state == 2) {
        /* Firing laser for 1.5s */
        float lx = r->x, ly = r->y, lw = 32.f, lh = 32.f;
        if (r->dir == 3) { lx = r->x + 32.f; lw = r->laser_len * 32.f; }
        else if (r->dir == 7) { lx = r->x - r->laser_len * 32.f; lw = r->laser_len * 32.f; }
        else if (r->dir == 1) { ly = r->y + 32.f; lh = r->laser_len * 32.f; }
        else { ly = r->y - r->laser_len * 32.f; lh = r->laser_len * 32.f; }
        if (px < lx + lw && px + 32.f > lx && py < ly + lh && py + 32.f > ly) hit_player = 1;
        if (r->state_timer >= 1.5f) {
            r->state = 0;
            r->state_timer = 0.f;
            r->laser_len = 0;
        }
    }
    /* Contact damage */
    if (px < r->x + 32.f && px + 32.f > r->x && py < r->y + 32.f && py + 32.f > r->y) hit_player = 1;
    return hit_player;
}

int zc_robot_hit(ZCRobotBoss *r, float dmg) {
    if (!r || !r->active || r->dead || dmg <= 0) return 0;
    r->hp -= dmg;
    r->hit_timer = 0.18f;
    if (r->hp <= 0) {
        r->hp = 0;
        r->dead = 1;
        r->dead_timer = 0.f;
        r->laser_len = 0;
        return 500;
    }
    return 10;
}
