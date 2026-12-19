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

static void tp_load(const uint8_t *p, uint32_t n) {
    assert(!map_file_loading());
    ++calls;
    tp_parse(p, n);
}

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
