// Real formation layout and native callbacks with synthetic units. No pathfinding or live orders.
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define internal static
#define EE_MOD_NATIVE 1
#define __thiscall
#include "base/vec.h"
typedef struct ee_unit ee_unit;
typedef struct ee_goal ee_goal;
typedef struct ee_active_group ee_active_group;
typedef struct ee_unit_type ee_unit_type;
enum { FORMATION_LOOSE_STAGGERED_LINE = 3, FORMATION_DEEP_WEDGE, FORMATION_SHALLOW_WEDGE,
       FORMATION_INWARD_CIRCLE, FORMATION_OUTWARD_CIRCLE };
#include "layout.inc"

int patch_formation_slots(void (*hook)(void *, void *, void *));
void formation_slots(void *, void *, void *);
void *formation_slot(void *, int);
int formation_slot_count(const void *);
int formation_get_kind(const void *);
vec3 formation_get_center(const void *);
vec3 fslot_get_pos(const void *);
uint32_t fslot_get_facing(const void *);
ee_unit *fslot_get_unit(const void *);
void fslot_set_pos(void *, vec3);
void fslot_set_facing(void *, uint32_t);
vec3 unit_get_pos(const ee_unit *);
float unit_get_size(const ee_unit *);
int unit_get_serial(const ee_unit *);

static FILE *g_log;
static struct { int formation_kind, formation_keep_facing, formation_wide_routes, formation_march; } g_set = {-1};
static int fo_rank(ee_unit *u) { return 1; }
static void fo_unmarch(ee_unit *u) {}
static void fo_march(ee_active_group *g) { ++g_fo_marches; }
static int unit_orders(ee_unit *u) { return 0; }
static ee_unit_type *unit_get_type_data(ee_unit *u) { return NULL; }
#define unit_order_at(...) NULL
#define goal_is_location(...) 0
#define goal_target(...) v3(0, 0, 0)
#define model_kind(...) 0
enum { MODEL_SHIPS = 1, MODEL_SUBS, FF_GROUPS = 3, FF_LOOK };
static int g_ff_on, g_ff_first, g_ff_count;
static const char *g_ff_no_march = "";
struct ff_group { uint32_t leader; ee_goal *goal; vec2 goal_at; uint32_t goal_yaw; int kind; vec2 fwd; };
static struct ff_group g_ff[FF_GROUPS];
struct ff_pend { int g; ee_goal *goal; vec2 goal_at; uint32_t goal_yaw; };
static struct ff_pend pending;
static struct ff_unit { int id; } member;
static struct ff_unit *ff_find(uint32_t id, int create) { return id == 1 ? &member : NULL; }
static struct ff_pend *ff_pend_last(struct ff_unit *u) { return &pending; }
#define ff_same_group(...) (-1)
#define ff_wheels(...) 0
#define sr_first_leg(...) 0
#define ff_arc_layout(...) (-1)
#define ff_start(...) assert(0)
#define ff_in_place(...) assert(0)
#include "dispatch.inc"

void install(int both) {
    g_fo_on = 1;
    assert(patch_formation_slots(hook_formation_slots));
    if (both) assert(patch_formation_goals(fo_goal_target, fo_goal_ready));
}
void track_leader(void) {
    g_ff_first = pending.g = FF_GROUPS - 1;
    g_ff_count = 1;
    g_ff[g_ff_first].leader = 1;
    g_set.formation_march = 1;
}
void check_leader(ee_goal *goal, float x, float y, uint32_t yaw) {
    struct ff_group *leader = &g_ff[g_ff_first];
    assert(leader->goal == goal && pending.goal == goal && goal);
    assert(leader->goal_at.x == x && leader->goal_at.y == y && leader->goal_yaw == yaw);
    assert(pending.goal_at.x == x && pending.goal_at.y == y && pending.goal_yaw == yaw);
    assert(g_fo_marches == 1);
}
