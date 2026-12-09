#include "map_runtime.h"
#define ZC_MAP_RENDER
#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int active_map = ZC_MAP_HOUSE;
static int dyn_w = MW, dyn_h = MH;
static uint8_t dyn_vis[5] = {1, 1, 1, 1, 0};
static float dyn_op[5] = {1, 1, 1, 1, 1};
static uint16_t *dyn_layers[5] = {0};
static uint8_t *dyn_solid = NULL, *dyn_bullet = NULL, *dyn_climb = NULL, *dyn_cracked = NULL;

void zc_map_unload(void) {
    for (int i = 0; i < 5; i++) { free(dyn_layers[i]); dyn_layers[i] = NULL; }
    free(dyn_solid); dyn_solid = NULL;
    free(dyn_bullet); dyn_bullet = NULL;
    free(dyn_climb); dyn_climb = NULL;
    free(dyn_cracked); dyn_cracked = NULL;
    active_map = ZC_MAP_HOUSE;
    dyn_w = MW; dyn_h = MH;
}

static const char *zcm_path(int id) {
    if (id == ZC_MAP_LAB) return "assets/maps/lab.zcm";
    if (id == ZC_MAP_PLANE) return "assets/maps/plane.zcm";
    if (id == ZC_MAP_CASINO) return "assets/maps/casino.zcm";
    return NULL;
}

int zc_map_select(int map_id) {
    zc_map_unload();
    if (map_id <= ZC_MAP_HOUSE || map_id >= ZC_MAP_COUNT) {
        active_map = ZC_MAP_HOUSE;
        return 1;
    }
    const char *path = zcm_path(map_id);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    uint8_t hdr[36];
    if (fread(hdr, 1, 36, f) != 36 || memcmp(hdr, "ZCM1", 4) != 0) { fclose(f); return 0; }
    uint16_t w = (uint16_t)(hdr[4] | (hdr[5] << 8));
    uint16_t h = (uint16_t)(hdr[6] | (hdr[7] << 8));
    if (w == 0 || h == 0 || (size_t)w * h > 40000) { fclose(f); return 0; }
    memcpy(dyn_vis, hdr + 9, 5);
    memcpy(dyn_op, hdr + 16, 20);
    size_t cells = (size_t)w * h;
    for (int i = 0; i < 5; i++) {
        dyn_layers[i] = malloc(cells * 2);
        if (!dyn_layers[i] || fread(dyn_layers[i], 2, cells, f) != cells) { fclose(f); zc_map_unload(); return 0; }
    }
    dyn_solid = malloc(cells);
    dyn_bullet = malloc(cells);
    dyn_climb = malloc(cells);
    dyn_cracked = malloc(cells);
    if (!dyn_solid || !dyn_bullet || !dyn_climb || !dyn_cracked ||
        fread(dyn_solid, 1, cells, f) != cells ||
        fread(dyn_bullet, 1, cells, f) != cells ||
        fread(dyn_climb, 1, cells, f) != cells ||
        fread(dyn_cracked, 1, cells, f) != cells) {
        fclose(f); zc_map_unload(); return 0;
    }
    fclose(f);
    dyn_w = w; dyn_h = h;
    active_map = map_id;
    return 1;
}

int zc_map_id(void) { return active_map; }
const char *zc_map_name(int map_id) {
    static const char *names[ZC_MAP_COUNT] = {"House", "Laboratory", "Plane", "Casino"};
    return (map_id >= 0 && map_id < ZC_MAP_COUNT) ? names[map_id] : "House";
}
const char *zc_map_atlas_path(int map_id) {
    (void)textures;
    static const char *paths[ZC_MAP_COUNT] = {"assets/map/0.png", "assets/maps/lab_0.png", "assets/maps/plane_0.png", "assets/maps/casino_0.png"};
    return (map_id >= 0 && map_id < ZC_MAP_COUNT) ? paths[map_id] : paths[0];
}
void zc_map_spawn(int map_id, float *x, float *y) {
    static const float sp[ZC_MAP_COUNT][2] = {{1056, 608}, {864, 1088}, {496, 864}, {448, 448}};
    if (map_id < 0 || map_id >= ZC_MAP_COUNT) map_id = 0;
    *x = sp[map_id][0]; *y = sp[map_id][1];
}

int zc_map_width(void) { return active_map == ZC_MAP_HOUSE ? MW : dyn_w; }
int zc_map_height(void) { return active_map == ZC_MAP_HOUSE ? MH : dyn_h; }

static int cell_index(int tx, int ty) {
    int w = zc_map_width(), h = zc_map_height();
    if (tx < 0 || ty < 0 || tx >= w || ty >= h) return -1;
    return (h - 1 - ty) * w + tx;
}

int zc_map_solid(int tx, int ty) {
    int idx = cell_index(tx, ty);
    if (idx < 0) return 1;
    return active_map == ZC_MAP_HOUSE ? solid[idx] : dyn_solid[idx];
}
int zc_map_bullet_solid(int tx, int ty) {
    int idx = cell_index(tx, ty);
    if (idx < 0) return 1;
    return active_map == ZC_MAP_HOUSE ? bullet_solid[idx] : dyn_bullet[idx];
}
int zc_map_climbable(int tx, int ty) {
    int idx = cell_index(tx, ty);
    if (idx < 0) return 0;
    return active_map == ZC_MAP_HOUSE ? climbable[idx] : dyn_climb[idx];
}
int zc_map_cracked(int tx, int ty) {
    int idx = cell_index(tx, ty);
    if (idx < 0) return 0;
    return active_map == ZC_MAP_HOUSE ? 0 : dyn_cracked[idx];
}
void zc_map_clear_cell(int tx, int ty) {
    if (active_map == ZC_MAP_HOUSE) return;
    int idx = cell_index(tx, ty);
    if (idx < 0) return;
    dyn_solid[idx] = 0;
    dyn_bullet[idx] = 0;
    dyn_cracked[idx] = 0;
    if (dyn_layers[2]) dyn_layers[2][idx] = 0;
}
int zc_map_blast_cracked(float x, float y) {
    if (active_map == ZC_MAP_HOUSE) return 0;
    static const int offsets[][2] = {{0,0},{-1,2},{0,2},{1,2},{-1,1},{0,1},{1,1},{-1,0},{1,0},{-1,-1},{0,-1},{1,-1}};
    int tx = (int)(x + 16) / 32, ty = (int)(y + 16) / 32;
    for (unsigned j = 0; j < sizeof offsets / sizeof offsets[0]; j++) {
        int cx = tx + offsets[j][0], cy = ty + offsets[j][1];
        if (zc_map_cracked(cx, cy)) { zc_map_clear_cell(cx, cy); return 1; }
    }
    return 0;
}
unsigned zc_map_tile_render(int layer, int tx, int ty) {
    int w = zc_map_width(), h = zc_map_height();
    if (layer < 0 || layer >= 5 || tx < 0 || ty < 0 || tx >= w || ty >= h) return 0;
    int idx = ty * w + tx;
    return active_map == ZC_MAP_HOUSE ? map[layer][idx] : dyn_layers[layer][idx];
}
int zc_map_layer_visible(int layer) {
    if (layer < 0 || layer >= 5) return 0;
    return active_map == ZC_MAP_HOUSE ? layer_visible[layer] : dyn_vis[layer];
}
float zc_map_layer_opacity(int layer) {
    if (layer < 0 || layer >= 5) return 0.f;
    return active_map == ZC_MAP_HOUSE ? layer_opacity[layer] : dyn_op[layer];
}
