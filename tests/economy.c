// Real C callbacks with synthetic players, sight, territory and budget queries.
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define EE_MOD_NATIVE 1
#define internal static
#define __thiscall
#define __cdecl
#define TER_NONE 99
typedef struct ee_town ee_town;
typedef struct ee_unit_mgr ee_unit_mgr;
typedef struct ee_tech ee_tech;
typedef struct ee_tech_data ee_tech_data;
typedef struct ee_tech_tree ee_tech_tree;
typedef struct ee_unit { int serial, x, y, visible; } ee_unit;
typedef struct ee_player { int id; ee_unit *head; } ee_player;
typedef struct ee_intel_file { ee_player *player; int left, right, top, bottom; } ee_intel_file;
static ee_player cp = {1}, *g_players[16] = {NULL, &cp};
static int g_honest_vision = 1, enemy = 1, room = 1;
static FILE *g_log;
#define tech_get_data(n) ((ee_tech_data *)(n))
#define tech_get_tree(n) ((ee_tech_tree *)(n))
#define tech_data_get_id(d) 17
#define tech_tree_get_player_index(o) 3
#define game_map() (&cp)
#define unit_get_type_data(u) (u)
#define game_time() 60000
#define player_of_unit_mgr(u) (&cp)
#define queue_room(...) room
#define ter_ready() 1
#define unit_get_x(u) ((u)->x)
#define unit_get_y(u) ((u)->y)
#define ter_near(x,y) ((unsigned)(x))
#define player_get_index(p) ((p)->id)
#define player_get_units(p) ((p)->head)
#define unit_get_serial(u) ((u)->serial)
#define is_vanilla(p) 0
#define is_enemy(a,b) enemy
#define seen_by(u,p) ((u)->visible)
#define intel_file_get_player(f) ((f)->player)
#define intel_file_set_area_left(f,v) ((f)->left = (v))
#define intel_file_set_area_right(f,v) ((f)->right = (v))
#define intel_file_set_area_top(f,v) ((f)->top = (v))
#define intel_file_set_area_bottom(f,v) ((f)->bottom = (v))

int tech_grant(ee_tech *);
int tech_get_researched(ee_tech *);
int patch_tech_grant(int (*)(ee_tech *));
ee_town *unit_town(ee_unit *);
ee_town *native_training_town(void);
void town_set_id(ee_town *, int);
int patch_train_town(ee_town *(*)(ee_unit *));
uintptr_t unit_mgr_train(ee_unit_mgr *, int *, uintptr_t);
static uintptr_t hook_train_units(ee_unit_mgr *um, int *req, uintptr_t made) {
    assert(req[2] < 0 && !req[3]);
    return unit_mgr_train(um, req, made);
}
#include "policy.inc"

void install_hooks(void) {
    g_ta_town = native_training_town();
    town_set_id(g_ta_town, TA_ZONE);
    g_ta_hooked = patch_train_town(hook_train_town);
    assert(g_ta_hooked && patch_tech_grant(hook_tech_grant));
    g_log = tmpfile();
    assert(g_log);
}
ee_town *ordinary(ee_unit *unit) { return hook_train_town(unit); }
int pinned(ee_unit_mgr *um, int type, unsigned ter, ee_unit *producer, int capacity) {
    int req[] = {type, 3, 23, 47};
    room = capacity;
    int result = train_at(um, req, ter, producer);
    assert(!g_ta.on && req[2] == 23 && req[3] == 47);
    return result;
}
void check_log(void) {
    char line[128];
    rewind(g_log);
    assert(fgets(line, sizeof line, g_log));
    assert(!strcmp(line, "# research: tech 17 player 3 at 1.00 min, node became researched\n"));
    assert(!fgets(line, sizeof line, g_log));
    fclose(g_log);
}
void check_intel(void) {
    ee_unit hidden = {1, 19, 25, 0}, seen = {2, 7, 9, 1}, recalled = {3, 30, 40, 0};
    ee_player other = {2, &hidden};
    ee_intel_file file = {&other, 19, 19, 25, 25};
    assert(!hif_filter(&cp, &file, &hidden, 1, 1));
    assert(!file.left && !file.top && !file.right && !file.bottom);
    assert(!hif_filter(&cp, &file, &seen, 0, 1));
    assert(hif_filter(&cp, &file, &seen, 1, 1));
    assert(file.left == 7 && file.right == 7 && file.top == 9 && file.bottom == 9);
    g_hif_mem[1][intel_hash(3) & (HIF_MEM - 1)] = 3;
    assert(hif_filter(&cp, &file, &recalled, 1, 0));
    assert(g_hif_n[1][2].all == 3 && g_hif_n[1][2].known == 2 && g_hif_n[1][2].walks == 1);
    enemy = 0;
    assert(hif_filter(&cp, &file, &hidden, 1, 1) && file.left == 7);
    enemy = 1;
    g_honest_vision = 0;
    assert(hif_filter(&cp, &file, &hidden, 1, 1) && file.left == 7);
}
