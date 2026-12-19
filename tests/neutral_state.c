// Real C policies over a synthetic world, two players, world table and random-map data.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define EE_MOD_NATIVE
#define internal static
#define log_locked(...) ((void)0)
#define __thiscall
#define __cdecl
#include "api/gen/types.h"
#include "declarations.inc"

static FILE *g_log;
static struct { int reload, population_limit_max, map_sizes; } g_set;
static int aoc, draws;
static int native_economy_aoc(void) { return aoc; }
static struct ee_physics { int active; } physics;
static ee_physics *game_physics(void) { return physics.active ? &physics : NULL; }
static float physics_random_range(ee_physics *ph, float lo, float hi) {
    assert(ph == &physics && lo == .8f && hi == 1.2f);
    draws++;
    return 1.125f;
}
#include "engine/reload.c"
void configure_reload(int edition, int mode, int active) {
    aoc = edition;
    g_set.reload = mode;
    physics.active = active;
    reload_install();
}
int draw_count(void) { return draws; }

static struct ee_game_data { int first, max; } data = {50, 1200};
static ee_game_data *game_data(void) { return &data; }
static int game_data_get_unit_limit_max(const ee_game_data *d) { return d->max; }
static void game_data_set_unit_limit_max(ee_game_data *d, int max) { d->max = max; }
#include "engine/pop_limit.c"
void configure_limit(int max) {
    g_set.population_limit_max = max;
    pop_limit_install();
    pop_limit_frame();
}

static int translated;
static const char *word(const char *key) {
    if (translated && !strcmp(key, "map_size_enormous")) return "Enorm";
    return key;
}
#include "engine/game_strings.c"
struct ee_random_map { int side, values[8], resources[7]; };
static int random_map_get_side(const ee_random_map *m) { return m->side; }
#define FIELD(name, index) \
    static int random_map_get_##name(const ee_random_map *m) { return m->values[index]; } \
    static void random_map_set_##name(ee_random_map *m, int v) { m->values[index] = v; }
FIELD(water_border, 0)
FIELD(outer_push, 1)
FIELD(inner_push, 2)
FIELD(start_to_edge, 3)
FIELD(river_width, 4)
FIELD(inner_neutrals, 5)
FIELD(outer_neutrals, 6)
FIELD(clump_growth, 7)
static int random_map_get_neutral_resources(const ee_random_map *m, int i) { return m->resources[i]; }
static void random_map_set_neutral_resources(ee_random_map *m, int i, int v) { m->resources[i] = v; }
static int (*generate)(ee_random_map *);
static int patch_random_map_generate(int (*fn)(ee_random_map *)) { generate = fn; return !!fn; }
static int random_map_generate(ee_random_map *m) { return m->side; }
#include "engine/map_sizes.c"
void configure_sizes(int on) {
    g_set.map_sizes = on;
    map_sizes_install();
    assert(!!generate == on);
}
void translate(int on) { translated = on; }
int tiles(int scale) { return map_scale_tiles(scale); }
void check_scale(int side, int linear, int area) {
    struct ee_random_map map = {side, {10,10,10,10,10,10,10,-1}, {10,10,10,10,10,10,0}};
    assert(generate(&map) == side);
    for (int i = 0; i < 5; i++) assert(map.values[i] == linear);
    for (int i = 5; i < 7; i++) assert(map.values[i] == area);
    for (int i = 0; i < 6; i++) assert(map.resources[i] == area);
    assert(map.values[7] == -1 && !map.resources[6]);
}

static uint32_t tid = 1;
static uint32_t os_thread_id(void) { return tid; }
static uint32_t game_time(void) { return 73; }
static unsigned game_player_count(void) { return 3; }
ee_player *game_player(int);
ee_world *game_state(void);
int unit_owner_index(const ee_unit *);
#define REPLY(...) ((void)0)
#include "game/neutral.c"
void configure_neutral(void) {
    neutral_new_game();
    neutral_safe_point();
    neutral_install(NULL);
    assert(g_nt_ok);
}
void change_thread(uint32_t id) { tid = id; }
void set_relation(int rel, int both) {
    if (both) relation_pair(1, 2, rel);
    else relation_set(1, 2, rel);
}
int direction(int a, int b) { return relation_of(a, b); }
int depth(void) { return g_nt_depth; }
void mutual(void) { g_rel_two_sided = 1; }
int war(void) { return war_begun_by(1, 2); }
uint32_t proposal(void) { return g_neutral.asked[2][1]; }
