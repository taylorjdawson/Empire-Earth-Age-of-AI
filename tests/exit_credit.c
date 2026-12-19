// Compile the real diplomacy callbacks as C. Model only the surrounding AI systems.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct ee_player ee_player;
typedef struct ee_unit ee_unit;
typedef struct ee_unit_type ee_unit_type;
int patch_kill_stat(void (*observe)(ee_player *, ee_unit *, int, int));
int patch_exit_confirm(void (*hook)(void));
void exit_confirm(void);
ee_player *unit_get_owner(ee_unit *unit);
int pidx(void *player);
void fleet_kill(int killer, ee_unit *dead, int series);
void rt_death(ee_unit *dead, int killer);

#define internal static
#define __cdecl
enum { K_ARMY, K_BUILDINGS, K_CIVIL, K_AIR, K_NAVY, K_N };
enum { KILLS_RING = 2, G_TYPES_N, CLS_NAVAL_CITIZEN };
static uint32_t g_kills[4][4][K_N], g_kills_min_t[KILLS_RING], g_nv_boat_kills[4][4];
static uint16_t g_kills_min[KILLS_RING][4][4][K_N], g_nv_lost_type[4][G_TYPES_N], g_nv_sunk_type[4][G_TYPES_N];
#define game_time() 0u
#define unit_get_type_data(unit) NULL
#define kill_kind(type) K_ARMY
#define unit_type_get_class_id(type) 0
#define unit_type_get_id(type) 0
#define kl_add(k,v,id,d) ((void)0)
#define contact_hit(k,v) ((void)0)
#define fleet_lost(v,u) ((void)0)
#define mass_death(u) ((void)0)
#define cover_death(u,k) ((void)0)
#define bd_fight_death(u,v) ((void)0)
#define sn_death(u) ((void)0)
#define fy_death(u) ((void)0)
#define eco_death(u,k,v) ((void)0)
#define mt_death(u) ((void)0)

static FILE *g_log;
int g_victory_off, claim, vassals, defeated, resignations;
#define own_player() 1
#define player_at(me) (&defeated)
#define is_out(pm) defeated
#define can_claim(me) claim
#define vassals_of(me) vassals
#define resign_send() (++resignations)
#include "diplo.inc"

void install(void)
{
    assert(patch_exit_confirm(hook_exit_confirm));
    assert(patch_kill_stat(record_kill_stat));
}

int recorded(int killer, int victim, int series)
{
    int kind = series == 2 ? K_BUILDINGS : K_ARMY;
    assert(g_kills[killer][victim][kind] == g_kills_min[1][killer][victim][kind]);
    return g_kills[killer][victim][kind];
}
