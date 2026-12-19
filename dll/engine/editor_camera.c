// THE EDITOR'S CAMERA IS THE GAME'S (the player, 2026-11-09: "can you make the editor use the actual game camera? in base
// game it has longer range for editing and is only isomentric, with our changes to camera its just worse as an independed
// cam"). The game gives the editor a camera of its own by the free camera byte (game.free_camera), read in the camera's
// code: 42 tiles back and a far depth of 58 instead of the normal view's, the look-at raised, the near plane fixed, the
// camera allowed under the ground's height - and the editor's start puts the view to 2, a fixed angle. Here those reads see
// a byte that stays 0, and the editor starts in view 0: [camera]'s distance, view distance and field of view, and the
// angle levelling out on the way in, are the editor's too. Everything else that reads the byte (no fog in the editor, its
// selection) goes on as it was. The wheel past the game's furthest: camera.c hook_wheel_zoom.
// The editor's free turn (the player 2026-11-25: "the scenario editor had a "free" cam feature, with our own camera thats
// completly lost"): the ` key held turns the camera by the mouse (EEUIERotateCamera), but only in view 2, whose zoom and
// scroll keep the turn - in view 0 they put the zoom's pitch back. So the key's press puts the editor's camera in view 2
// as it stands (hook_ec_turn_key: the turn of view 0 kept, the game's mouse frozen by the game's own event then), and
// Home, the game's way back to the editor's fixed start, goes back to view 0 instead (hook_ec_home): the turn, the
// pitch, the angle levelling out on the way in as before.
// Each poll's turn is a move of its own: the render thread draws the camera's ride ahead of the camera's step
// (render_frame.c rf_camera_frame), and the next turn's move starts from where the step had got to - the picture went
// back a little at every poll while the mouse turned it (the player 2026-11-25: "it stutters and jump back while moving,
// only a visual bug, in the end it moves as it should"). So a turn is there at once, as a notch of the wheel is
// (hook_ec_turn: snap; its steps as fine as the mouse's counts).
// The same in play ([camera] camera_free_turn; the player 2026-11-25: "yes, build it, on by default"): the game's form
// has the key's events too, but the turn asks for the editor's free camera byte - that one read points at g_ec_turn_ok
// (1), the press puts view 0 or 1 into 2 as in the editor (not view 3, a camera object's or a cinematic's; not in a
// cinematic). The way back is the game's perspective key (F2: 2 goes to 0); Home is the editor's only.
internal uint8_t g_ec_not_free;   // always 0
internal uint8_t g_ec_turn_ok = 1;

internal uint32_t __thiscall hook_ec_turn(eeuie_rotate_camera *self, ee_ui_form *form, uint32_t arg) {
    uint32_t r = eeuie_rotate_camera_execute(self, form, arg);
    ee_camera *cam = game_camera();
    if ((editor_is_on() || g_set.camera_free_turn) && cam && camera_get_view(cam) == 2) camera_set_snap(cam, 1);
    return r;
}

// The turn stops where the eye would go into the ground, or the water with camera_above_water (the player 2026-11-30:
// "in ^ mode the water surface should block the camera swing to go below the surface", "the focus point should stay on
// the water surface, it get messy elswise"): the turn swings the eye round the look-at (0.4 over the water's surface
// or the ground), and the game lifts an eye that comes under its floor (0x51CC45, below) off its way round -
// turned on, the picture went up into the sky with the look-at sliding out of its middle. A turn that leaves the eye
// lifted further than before is taken back (the camera's fields as they were) and only its part about the vertical made.
#define EC_LIFT 0.02f   // tiles the look-at may lie off the line of sight before the eye counts as lifted
#define EC_CAM_BYTES 0x100   // the camera's fields up to its last known (+0xFE)
internal float rf_look_at_off(const float *m, const float *at);   // render_frame.c
internal float ec_lift(ee_camera *cam) {
    float m[16];
    camera_make_transformation(cam, m, 1.0f);   // where the turn's move goes
    return rf_look_at_off(m, camera_look_at(cam));
}
// The eye's floor (camera_eye_z: the game's height under the eye in the camera's transformation, 0x51CC45, the eye kept
// 0.4 over it - over the sea the seabed's; and over 0.4 above the level unless the camera is free or on a unit). By
// default under the water allowed (the player 2026-11-30: "id like ^^mode to be able to go under the water surface
// tough", "in unit follow mode, let the focus stay on the unit if its underwater"): in the free turn (view 2) the 0.4
// over the level left out too (its read of the free camera's byte: g_ec_floor_free), and focused on a unit the game's
// own - the eye swings round a submarine under the water, the submarine in the middle. [camera] camera_above_water
// ("keep the evrething stays above water mode as an option, could feel cleaner to some people"): the water's surface
// the floor - focused on a unit the game has no other over the sea, the eye went under the surface ("when focused on a
// unit it alredy work, the camera goes under the water"). In a cinematic the game's own either way: its camera may go
// under on purpose (render_water.c THE CAMERA UNDER THE WATER).
internal uint8_t g_ec_floor_free;   // 1 in the free turn with the water no floor
internal float __thiscall hook_ec_eye_z(const void *mesh, float x, float y) {
    ee_camera *cam = game_camera();
    int cine = *game_cinematic_at() || (cam && camera_get_view(cam) == 3);
    g_ec_floor_free = (uint8_t)(!cine && !g_set.camera_above_water && cam && camera_get_view(cam) == 2);
    return cine || !g_set.camera_above_water ? mesh_z(mesh, x, y) : mesh_surface_z(mesh, x, y);
}
internal void __thiscall hook_ec_free_turn(ee_camera *cam, float *d) {
#ifdef EE_MOD_NATIVE
    native_editor_turn(cam, d, ec_lift, EC_LIFT);
#else
    static uint8_t was[EC_CAM_BYTES];
    float before = ec_lift(cam);
    memcpy(was, cam, sizeof was);
    camera_turn(cam, d);
    float after = ec_lift(cam);
    if (!(before >= 0 && after > EC_LIFT && after > before + 1e-4f)) return;
    memcpy(cam, was, sizeof was);
    float about[3] = { d[0], 0, 0 };
    if (d[0] != 0) camera_turn(cam, about);
#endif
}

internal uint32_t __thiscall hook_ec_turn_key(eeuie_disable_mouse_move *self, ee_ui_form *form, uint32_t arg) {
    ee_camera *cam = game_camera();
    int v = cam ? camera_get_view(cam) : 2;
    if (v != 2 && (editor_is_on() || (g_set.camera_free_turn && v != 3 && !*game_cinematic_at() && game_map())))
        camera_view_to(cam, 2);
    return eeuie_disable_mouse_move_execute(self, form, arg);
}
internal uint32_t __thiscall hook_ec_home(eeuie_return_to_home_rotation *self, ee_ui_form *form, uint32_t arg) {
    ee_camera *cam = game_camera();
    if (editor_is_on() && cam) {
        camera_view_to(cam, 0);
        return 0;
    }
    return eeuie_return_to_home_rotation_execute(self, form, arg);
}

// The perspective key in the editor too (the player 2026-11-26: "yes add f2 to the editor"): the game's form has it
// (F2, 0x64C8B0), the editor's never had - the view went 0 to 2 by the turn's key and back by Home only. The game's own
// event, on the editor's form as it is built (display.c hook_editor_form).
#define DIK_F2 0x3C
internal void editor_camera_hotkeys(ee_editor_form *form) {
    void *ev = toggle_perspective_new();
    if (ev) ui_form_add_press_hotkey(form, DIK_F2, ev);
    if (g_log) log_locked("# editor: F2 the perspective %s\n", ev ? "on" : "FAILED");
}

internal void editor_camera_install(void) {
    int n = patch_editor_camera(&g_ec_not_free, &g_ec_floor_free),
        t = patch_disable_mouse_move_execute(hook_ec_turn_key) + patch_home_rotation_execute(hook_ec_home)
          + patch_rotate_camera_execute(hook_ec_turn);
    int p = g_set.camera_free_turn ? patch_rotate_free(&g_ec_turn_ok) : 0;
    int s = patch_free_turn(hook_ec_free_turn), z = patch_camera_eye_z(hook_ec_eye_z);
    if (g_log) fprintf(g_log, "# editor: the game's camera, patches %d/%d, the free turn's keys %d/3, in play %s, its stop at the eye's floor %s, the floor over the water %d/2\n", n, editor_camera_patches(), t,
                       !g_set.camera_free_turn ? "off" : p ? "on" : "FAILED", s ? "on" : "FAILED", z);
}
