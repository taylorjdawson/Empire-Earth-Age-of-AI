// THE GAME'S TYPE DATA SET RIGHT (AoC): what its data has wrong, put right once the types are loaded - they are one
// table for every player and game, so once a run.
//
// THE ROBOTIC FARM ON A HILL (the player 2026-12-06: "the ai building space farms on hills looks very wrong, digging
// deep into the ground to 0 or flatening whole hills"): the Space Age's Robotic Farm has the Farm's flag that spares it
// the placement's slope rule (unit_type.no_slope_rule), but unlike the Farm, whose field follows the ground, it levels
// its footprint to the lowest of its corners as it is laid. With the flag, the per-tile test - the player's preview,
// the granary's farms (EEMReplantFarms: up to 8 round a granary, each where the test passes) and the AI's own laying
// (can_place) - let it onto any hill: Highlands seed 303, one laid on a slope moved its 9 corners from 1.12 .. 2.00
// down to 1.12, another 0.45 .. 0.94 to 0.45. The AI was not let off a check the player gets - the player's granary
// on that hill laid the same farms. Without the flag it has the slope rule every building that levels has (a tile's
// corners within 0.7 x the height step): of 5 hillside spots the game's test let it onto 1 then, the gentlest.
internal int g_tf_done;   // all set

internal void type_fixes_step(void) {
    if (g_tf_done) return;
#ifdef EE_MOD_NATIVE
    if (!native_economy_aoc()) return;   // the expansion is an active mod of the same executable
#else
    if (!build_is("aoc")) return;
#endif
    ee_unit_type *td = ut_has(UT(B_ROBOTIC_FARM)) ? type_data(UT(B_ROBOTIC_FARM)) : NULL;
    if (!td) return;   // not loaded yet
    if (unit_type_get_no_slope_rule(td)) {
        unit_type_set_no_slope_rule(td, 0);
        log_line("# type data: the Robotic Farm gets the placement's slope rule (it levels its ground)\n");
    }
    g_tf_done = 1;
}
