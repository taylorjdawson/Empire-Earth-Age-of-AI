// Compile the production C policy separately from the C++ host fixtures.
#include <stdint.h>
#include <stdio.h>
#define EE_MOD_NATIVE
#define internal static
#define __thiscall
#include "api/gen/types.h"
#include "declarations.inc"
static FILE *g_log;
static struct { int herd_area, multiplayer, skirmish_civ_powers; } g_set;
#define log_line(...) ((void)0)
#define log_locked(...) ((void)0)
#include "engine/herd_area.c"
void configure_herd(int enabled) { g_set.herd_area = enabled; herd_area_install(); }

#define UI_ACTION_SLOTS 4
static int notices;
#define error_box_text(text) (++notices)
#include "engine/mp_block.c"
#include "engine/playername.c"
void configure_menu(int allow) { g_set.multiplayer = allow; mp_block_install(); player_name_install(); }
int notice_count(void) { return notices; }

static ee_player *player;
static int switched;
static int playas_switched(void) { return switched; }
static ee_player *local_player(void) { return player; }
static unsigned game_player_count(void) { return 1; }
static ee_player **game_players(void) { return &player; }
static unsigned g_god_discards, g_god_asked, g_god_told;
static int g_cp_hooked = 1, g_cp_off;
#include "policy.inc"
void configure_player(ee_player *local, int active, int mode, int loading, int powers) {
    player = local;
    switched = active;
    int of = 0;
    patch_order_discard(hook_order_discard, &of);
    patch_cp_is_human(hook_cp_is_human);
    g_set.skirmish_civ_powers = powers;
    civ_powers_new_game(mode, loading);
    civ_powers_step();
}
