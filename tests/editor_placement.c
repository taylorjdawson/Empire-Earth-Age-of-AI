#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define internal static
#define EE_MOD_NATIVE
typedef struct { int size; } ee_unit_type;
typedef struct { int x, y, anim, frame, base, allowed; float pose[16]; ee_unit_type *type; } ee_ghost_unit;
typedef struct { int size; } ee_map;
typedef struct { int id, refs; } ee_unit;

static ee_map map = { 8 };
static ee_map *game_map(void) { return &map; }
static void *map_mesh_at(ee_map *m) { return m; }
static float mesh_z(void *m, float x, float y) { assert(m == &map); return x - y; }
static int ep_on_map(int x, int y) { return x >= 0 && y >= 0 && x < map.size && y < map.size; }
static ee_ghost_unit *ep_ghost(void *v, unsigned i) { return (ee_ghost_unit *)v + i; }
static unsigned vector_size(void *v) { assert(v); return 6; }
static ee_unit_type *ghost_unit_get_type_data(ee_ghost_unit *g) { return g->type; }
static int unit_type_get_size(ee_unit_type *t) { return t->size; }
static float *ghost_unit_transform_at(ee_ghost_unit *g) { return g->pose; }
#define FIELD(name, member) \
    static int ghost_unit_get_##name(ee_ghost_unit *g) { return g->member; } \
    static void ghost_unit_set_##name(ee_ghost_unit *g, int value) { g->member = value; }
FIELD(tile_x, x)
FIELD(tile_y, y)
FIELD(anim, anim)
FIELD(frame, frame)
FIELD(stands_on, base)
static void ghost_unit_check(ee_ghost_unit *g) { g->allowed = 1; }
static void ghost_unit_set_can_place(ee_ghost_unit *g, int v) { g->allowed = v; }
static int unit_get_serial(ee_unit *u) { assert(u->refs == 1); return u->id; }
static void native_editor_release(ee_unit *u) { assert(--u->refs == 0); }
#include "logic.inc"

int main(void) {
    // 2 x 3 around the stock anchor, with two positions past the right edge.
    ee_unit_type type = { 2 };
    ee_ghost_unit ghosts[6] = {{ .x = 6, .y = 3, .type = &type, .anim = 12, .frame = 2, .base = 8,
                                 .pose = {[0] = 1, [3] = 6, [7] = 3, [15] = 1} }};
    ep_block_grid(ghosts, 2, 3);
    int xy[6][2] = {{6,3}, {4,3}, {8,3}, {4,5}, {6,5}, {8,5}};
    for (int i = 1; i < 6; ++i) {
        ee_ghost_unit *g = &ghosts[i];
        assert(g->x == xy[i][0] && g->y == xy[i][1] && g->pose[3] == g->x && g->pose[7] == g->y);
        assert(g->allowed == (g->x < 8) && g->pose[15] == 1 && g->anim == 12 && g->frame == 2 && g->base == 8);
        if (g->allowed) assert(g->pose[11] == fmaxf(0, g->x - g->y));
    }

    g_eu_was = calloc(2, sizeof *g_eu_was);
    g_eu_was_n = 2;
    g_eu_was[0].id = 4;
    g_eu_was[1].id = 8;
    struct eu_unit now[] = {{.id = 8, .x = 9}, {.id = 12}};
    struct eu_step *step = g_eu_steps;
    eu_diff_units(step, now, 2);
    g_eu_n = 1;
    assert(step->ngone == 1 && step->nmade == 1 && step->nmoved == 1);
    assert(step->gone[0].id == 4 && step->made[0].id == 12 && step->moved[0].now.x == 9);
    ee_unit recreated = { 18, 1 };
    g_eu_late_n = 1;
    g_eu_late = malloc(sizeof *g_eu_late);
    *g_eu_late = (struct eu_late){8, &recreated};
    eu_settle();
    assert(!recreated.refs && step->moved[0].was.id == 18 && step->moved[0].now.id == 18);
    recreated.refs = 1;
    g_eu_late_n = 1;
    g_eu_late = malloc(sizeof *g_eu_late);
    *g_eu_late = (struct eu_late){18, &recreated};
    eu_clear();
    assert(!recreated.refs && !g_eu_n && !g_eu_late && !step->made);
}
