#ifndef ZC_MAP_RUNTIME_H
#define ZC_MAP_RUNTIME_H
#include <stdint.h>

enum {
    ZC_MAP_HOUSE = 0,
    ZC_MAP_LAB = 1,
    ZC_MAP_PLANE = 2,
    ZC_MAP_CASINO = 3,
    ZC_MAP_COUNT = 4
};

int zc_map_select(int map_id);
void zc_map_unload(void);
int zc_map_id(void);
const char *zc_map_name(int map_id);
const char *zc_map_atlas_path(int map_id);
void zc_map_spawn(int map_id, float *x, float *y);

int zc_map_width(void);
int zc_map_height(void);
int zc_map_solid(int tx, int ty);
int zc_map_bullet_solid(int tx, int ty);
int zc_map_climbable(int tx, int ty);
int zc_map_cracked(int tx, int ty);
void zc_map_clear_cell(int tx, int ty);
int zc_map_blast_cracked(float x, float y);
unsigned zc_map_tile_render(int layer, int tx, int ty);
int zc_map_layer_visible(int layer);
float zc_map_layer_opacity(int layer);

#endif
