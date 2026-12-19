// HERDS KEEP THEIR YOUNG ([patches] herd_area; the player 2026-12-08: "over time gigantic herd are forming, usualy on
// the map edges"). A herd (EEHerd) keeps an area - the map's area number of the tile an animal stands on
// (EEAIContinentManager.unit_area) - and its join test takes an animal only in it, a newborn too: one is born where
// its parent stands and joins through that test. The game sets the area to each joiner's and, at a load, to the first
// member's - never as the herd walks. A herd whose area is not where its animals stand (one joined it on another
// area's tile) refuses all its young: each birth makes a herd of its own, which breeds up to its own size, while the
// old herd stays short and has the next one at its birth timer. Measured on an Age of AI map like the player's
// (Lakeland, large, 8 players, seed 2): the deer herd at 110,203 by the map's edge, its area 1 and its animals' 2,
// took 0 of its young - 9 deer herds there with 37 animals after 50 minutes, 16 with 82 after 120 (elsewhere at most
// 15 in 3 herds of a kind); another such herd inland gathered 19 in 4. Here: before each herd's update its area is the
// one most of its animals stand in (the first's of those on a tie) - the load's rule, kept while it plays.
internal int g_herd_area_moved;   // herds whose area was set again (for the log)

#ifdef EE_MOD_NATIVE
extern unsigned native_herd_members(ee_herd *, ee_unit **, unsigned);
extern void native_herd_before(void (*before)(ee_herd *, unsigned long));
#endif
internal void herd_before(ee_herd *h, unsigned long now) {
#ifdef EE_MOD_NATIVE
    ee_unit *b[32];
    int n = (int)native_herd_members(h, b, 32);
#else
    ee_unit **b = herd_get_members_begin(h), **e = herd_get_members_end(h);
    int n = b && e > b ? (int)(e - b) : 0;
    if (n > 32) n = 32;   // (a herd is 1 - 8 here: the first 32 decide)
#endif
    unsigned area[32], best = 0;
    int most = 0;
    for (int i = 0; i < n; i++) area[i] = unit_area(b[i]);
    for (int i = 0; i < n; i++) {
        if (!area[i]) continue;   // off the map (aboard, dying)
        int c = 0;
        for (int j = 0; j < n; j++) c += area[j] == area[i];
        if (c > most) { most = c; best = area[i]; }
    }
    if (best && best != herd_get_area(h)) {
        if (g_log && b[0] && g_herd_area_moved < 20)
            log_locked("# herd area: at %.1f min a herd of %d (type %d) in area %u, most of its animals in %u - set to %u\n",
                       now / 60000.0, n, unit_type_id(b[0]), herd_get_area(h), best, best);
        g_herd_area_moved++;
        herd_set_area(h, (uint16_t)best);
    }
}
#ifndef EE_MOD_NATIVE
internal void __thiscall hook_herd_update(ee_herd *h, uint32_t now) {
    herd_before(h, now);
    herd_update(h, now);
}
#endif

internal void herd_area_install(void) {
    if (!g_set.herd_area) { if (g_log) fprintf(g_log, "# herd area: off (the game's own)\n"); return; }
#ifdef EE_MOD_NATIVE
    native_herd_before(herd_before);
    if (g_log) fprintf(g_log, "# herd area: native majority before herd update\n");
#else
    int ok = patch_herd_update(hook_herd_update);
    if (g_log) fprintf(g_log, "# herd area: a herd's area set to its animals' before each of its turns - %s\n", ok ? "patched" : "NOT patched (the code differs)");
#endif
}
