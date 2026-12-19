// The real sight and memory policy, with synthetic accessors supplied by visibility.cpp.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define internal static
#define EE_MOD_NATIVE 1
typedef struct ee_player ee_player;
typedef struct ee_unit ee_unit;
typedef struct ee_unit_vis ee_unit_vis;
typedef struct ee_unit_type ee_unit_type;
typedef struct ee_intel_file ee_intel_file;
typedef struct { int x, y; } ivec2;
static ee_player *g_players[16], *vanilla;
static uint16_t g_vis_floor[16][16];
static int g_honest_map, g_honest_vision;
static FILE *g_log;
static struct { int honest_map, honest_vision; } g_set_ai[2];
#define patch_cp_explore_all(h) 0
#define is_vanilla(p) ((p) == vanilla)
#define class_is_structure(c) ((c) == 9)
int player_get_index(ee_player *);
int player_get_stance(ee_player *, int);
ee_unit *player_get_units(ee_player *);
ee_player *unit_get_owner(ee_unit *);
ee_unit_vis *unit_get_vis(ee_unit *);
uint16_t *unit_vis_get_seen(ee_unit_vis *);
ee_unit_type *unit_get_type_data(ee_unit *);
int unit_type_get_class_id(ee_unit_type *);
ee_unit *unit_get_physics(ee_unit *);
int unit_get_foundation(ee_unit *);
int unit_get_serial(ee_unit *);
int unit_get_x(ee_unit *);
int unit_get_y(ee_unit *);
void *game_map(void);
ee_player *intel_file_get_player(ee_intel_file *);
void intel_file_set_area_left(ee_intel_file *, int);
void intel_file_set_area_right(ee_intel_file *, int);
void intel_file_set_area_top(ee_intel_file *, int);
void intel_file_set_area_bottom(ee_intel_file *, int);
#include "policy.inc"

void install_vision(int on) {
    g_set_ai[1].honest_vision = on;
    intel_install();
    assert(g_hif_installed == on);
}
void observe(ee_player *p, int target, int floor) {
    int i = player_get_index(p);
    g_players[i] = p;
    g_vis_floor[i][target] = floor;
}
void set_vanilla(ee_player *p) { vanilla = p; }
void remember(int viewer, int serial) { g_hif_mem[viewer][intel_hash(serial) & (HIF_MEM - 1)] = serial; }
void check_counts(int viewer, int owner, unsigned known, unsigned all) {
    assert(g_hif_n[viewer][owner].known == known && g_hif_n[viewer][owner].all == all);
}
