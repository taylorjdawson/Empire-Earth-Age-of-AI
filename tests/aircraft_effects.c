// Both branches of the C crash callbacks over the same ownership and settings.
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#define internal static
#define __thiscall
#include "api/gen/types.h"
#include "declarations.inc"

static int g_uc_own, g_uc_fill;
static struct { int remains_sink, remains_physics; } g_set;
static int unit_calls, placed_calls;
static int effect_mgr_add_on_unit(ee_effect_mgr *m, ee_unit *u, void *e, int *h, int keep, int tag, int goal) {
    ++unit_calls;
    return 0;
}
static int effect_mgr_add_at(ee_effect_mgr *m, float *p, void *e, int *h) {
    ++placed_calls;
    return 0;
}
#define us_effects_on retail_effects_on
#define us_hook_crash_effect retail_crash
#define us_hook_crash_splash retail_splash
#include "decisions.inc"
#undef us_effects_on
#undef us_hook_crash_effect
#undef us_hook_crash_splash

#define EE_MOD_NATIVE
#include "decisions.inc"
int install_aircraft(void) {
#include "install.inc"
}
int retail_forwards(int mask, int fill) {
    g_uc_own = mask & 1;
    g_set.remains_sink = mask & 2;
    g_set.remains_physics = mask & 4;
    g_uc_fill = fill;
    unit_calls = placed_calls = 0;
    retail_crash(NULL, NULL, NULL, NULL, 0, 0, 0);
    retail_splash(NULL, NULL, NULL, NULL);
    assert(unit_calls == placed_calls && unit_calls == !(mask == 7 && fill == 2));
    return unit_calls;
}
