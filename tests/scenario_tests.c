// Exercise the production pipe parser without a running world or an open pipe.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "api/gen/types.h"
#include "game/api/native_scenario.h"
#include "prototypes.inc"
#define EE_MOD_NATIVE 1
#define internal static
#define os_stricmp strcasecmp
#define REPLY(...) snprintf(out + strlen(out), 8192 - strlen(out), __VA_ARGS__)
struct grid_it { ee_unit *u; };
static struct grid_it grid_it_all(int all) { return (struct grid_it){ NULL }; }
static int grid_it_next(struct grid_it *it) { return 0; }
#include "test/scen.c"

const char *command(const char *args) {
    static char out[8192];
    out[0] = 0;
    cmd_trig(out, args);
    return out;
}
