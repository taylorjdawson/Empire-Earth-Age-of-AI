// Exercise the real native config gates and callbacks. Supply the surrounding lobby and generator services.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define __cdecl
#define internal static
#define EE_MOD_NATIVE
#include "base/chars.h"
#include "api/gen/types.h"
#include "declarations.inc"

static struct { int enabled, vanilla_compatible; } g_set;
static FILE *g_log;
static const char *title;
static void *selected;
static int sent, game_type;
static const char *word(const char *key) { return title ? title : key; }
#define os_strcmp strcmp
#define os_strcmpi fold_icmp
#define os_fopen(path, mode) NULL
#define log_locked(...) ((void)0)
#define lobby_check() 1
#define setup_lobby_at() NULL
#define net_hosting() 1
#define game_type_var() (&game_type)
#define mg_humans(s) 2
#define mps_host_start(n) 1
#define setup_map_name_at(s) selected
#define mg_host_send() (++sent)
#define mapgen_make(setup, players, human, seed, map, start) 23
#define patch_lobby_check(hook) ((hook) == hook_lobby_check)
#define mod_msg_on(kind, fn) ((void)0)
#define mod_msg_install() 0
#define mapgen_button_install() ((void)0)
#include "hooks.inc"

void configure(int enabled, int vanilla, const char *label)
{
    title = label;
    g_set.enabled = enabled;
    g_set.vanilla_compatible = vanilla;
#include "gates.inc"
}

int should_send(void *name)
{
    selected = name;
    sent = 0;
    hook_lobby_check();
    return sent;
}
