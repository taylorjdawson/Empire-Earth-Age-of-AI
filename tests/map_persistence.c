// Real record serialization, parsing, byte packing and config gates. The world and UI are synthetic.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define internal static
#define __cdecl
#define __thiscall
#define EE_MOD_NATIVE
#include "api/gen/types.h"
#include "declarations.inc"
#include "base/simsort.h"

static FILE *g_log;
static struct { int big_selection, terrain_palette, aoc_data_order; } g_set;
static int calls;
#include "palette.inc"
#include "engine/map_file.c"

// Exercise both load paths with synthetic mesh storage. The first two
// sets share a color. The last index must never truncate to slot 12.
static float colors[TP_SLOTS][3];
static tp_slot slots[3];
static int reserve;
static void *g_fx_map;
static void render_new_map(void) {}
static void tp_register(void *mesh) { assert(mesh == colors); }
static void tp_list_sync(void) {}
static void *game_map(void) { return colors; }
static void *tp_mesh(void) { return colors; }
static void terrain_refresh(void) {
    assert(!map_file_loading());
    ++calls;
}
static void reset_colors(void *mesh, void *input) {
    assert(mesh == colors && !input);
    memset(colors, 0, sizeof colors);
    colors[12][0] = 0.5f;
    slots[0] = 2;
    slots[1] = 3;
    slots[2] = reserve ? 12 : (1UL << 32) + 12;
}
static uint8_t *mesh_color_sets(void *mesh, unsigned *n) {
    assert(mesh == colors);
    *n = 3;
    return (uint8_t *)slots;
}
static tp_slot *native_color_slots(uint8_t *sets, unsigned i, unsigned *n) {
    assert(sets == (uint8_t *)slots && i < 3);
    *n = 1;
    return &slots[i];
}
static float *mesh_color(void *mesh, unsigned i) {
    assert(mesh == colors && i < TP_SLOTS);
    return colors[i];
}
#include "palette_load.inc"

void build_palette(void) {
    assert(map_file_loading());
    g_tp_color_table = reset_colors;
    hook_tp_color_table(colors, NULL);
    assert(g_tp_shared == 1 && slots[1] == 2 && g_tp_to[3] == 2);
    assert(g_tp_free[12] == !reserve);
}
void reserve_slot(int held) { reserve = held; }
float red(void) { return colors[12][0]; }

static int aoc;
static int native_economy_aoc(void) { return aoc; }
#include "engine/data_order.c"
#define local_player() NULL
#define player_get_selected_group(pl) NULL
#define group_count(grp) 0u
#define REPLY(...) snprintf(out, 256, __VA_ARGS__)
#include "engine/select.c"

void configure(int enabled) {
    g_set.big_selection = g_set.terrain_palette = enabled;
    g_tp_on = 1;
    g_tp_free[12] = 1;
    map_file_install();
    select_install();
}
void color(int value) {
    g_tp_own[12] = value != 0;
    g_tp_rgb[12][0] = (uint8_t)value;
}
int current_color(void) { return g_tp_own[12] ? g_tp_rgb[12][0] : 0; }
int record_color(void) {
    uint32_t n;
    const uint8_t *p = mf_record("TPAL", &n);
    return p && n == 8 ? p[4] : 0;
}
int loading(void) { return map_file_loading(); }
int count_loads(void) { return calls; }
unsigned quiet(void) { return g_sel_quieted; }
void order(void) {
    g_log = tmpfile();
    assert(g_log);
    for (aoc = 0; aoc < 2; ++aoc)
        for (int i = 0; i < 2; ++i) {
            g_set.aoc_data_order = i;
            data_order_install();
            assert((ftell(g_log) > 0) == (aoc && i));
        }
    fclose(g_log);
    g_log = NULL;
}
