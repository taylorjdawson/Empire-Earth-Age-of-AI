// Synthetic policy inputs for the real C repair hook and player walk.
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include "api/gen/types.h"
#define internal
#define __thiscall
#define EE_MOD_NATIVE
#define PLAYER_UNITS_MAX 65536
ee_player *unit_get_owner(const ee_unit *);
int goal_is_build(const ee_goal *);
ee_unit *goal_get_building(const ee_goal *);
int is_vanilla(ee_player *);
void native_discard_repair_goal(ee_goal *);
void unit_assign_goal(ee_unit *, ee_goal *, int8_t, int);

unsigned g_repair_refused[16], g_repair_walking[16];
int raided, held;
ee_goal *other_order;
static int walker;
static int player_get_index(const ee_player *p) { return 3; }
static ivec2 unit_get_tile(const ee_unit *u) { return (ivec2){1, 2}; }
static int raiders_known(ee_player *p, ivec2 site, int r) { assert(r == 8); return raided; }
static int build_held(ee_player *p, ivec2 site) { return held; }
static ee_unit *player_get_units(const ee_player *p) { return (ee_unit *)&walker; }
static ee_unit *unit_get_next(const ee_unit *u) { return NULL; }
static int unit_alive(const ee_unit *u) { return 1; }
static ee_goal *unit_get_goal(const ee_unit *u) { return other_order; }
#include "repair.inc"
