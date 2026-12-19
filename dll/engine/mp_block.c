// MULTIPLAYER BLOCKED ([general] multiplayer; the player 2026-11-19, before the first release: "i would block
// multyplayer, but it should show a dialog or something that if player want to try the setting must match and it will
// probably have issues anyways"). The mod changes the simulation - the AI, damage, movement, routes - and nothing yet
// checks that every PC plays the same version and settings (a PC without the mod, or other settings, parts ways with
// the others' game). The main menu's Multiplayer button (EEUIEMSEMultiPlayer.execute: the multiplayer menu, or a
// lobby's launch) queues the game's own error box instead (word multiplayer_blocked: why, and multiplayer=1 for those
// who try anyway) and the menu stays. The box is made by an action of the mod's own, run from the game's main loop as
// the game's own boxes come from its actions, not from inside the UI's event handling. The test runs' multiplayer (test/netgame.c) starts its games by the join action, not by the button.
internal void *g_mp_box_vt[UI_ACTION_SLOTS];
internal void __thiscall mp_box_exec(void *action) {
    (void)action;
    error_box_text(word("multiplayer_blocked"));
}
#ifdef EE_MOD_NATIVE
extern int native_main_multiplayer(int (*allowed)(void));
#endif
internal int mp_allowed(void) {
    if (g_set.multiplayer) return 1;
    ui_action_queue_own(g_mp_box_vt, (void *)mp_box_exec);
    if (g_log) log_line("# multiplayer: the main menu's button - blocked ([general] multiplayer=0), the box queued\n");
    return 0;
}
#ifndef EE_MOD_NATIVE
internal uint32_t __thiscall hook_mp_button(eeuiemse_multi_player *ev, ee_ui_form *form, uint32_t arg) {
    return mp_allowed() ? eeuiemse_multi_player_execute(ev, form, arg) : 0;
}
#endif
internal void mp_block_install(void) {
#ifdef EE_MOD_NATIVE
    int ok = native_main_multiplayer(mp_allowed);
#else
    int ok = patch_main_multiplayer(hook_mp_button);
#endif
    if (g_log) fprintf(g_log, "# multiplayer: %s\n", g_set.multiplayer ? "allowed ([general] multiplayer=1)"
                       : ok ? "the main menu's button blocked with a box ([general] multiplayer=0)" : "NOT blocked: the button's slot differs");
}
