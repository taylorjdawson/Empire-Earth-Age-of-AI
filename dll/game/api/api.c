// THE GAME'S API: everything the mod knows of Empire Earth's code and objects, one module - eeaimod.c includes this
// file only, the order inside is the module's own. One file per object of the game (unit.c, player.c, attack.c ...):
// what the rest of the code uses of it - its fields, the game's functions on it (by their first argument, the C++
// object of a thiscall), its hooks; game.c the game's global state and its getters (game_map(), game_players() ...),
// hooks.c the patches of the game's code that are about no object. types.h names the objects' types (one place: they
// point at each other). editor_layout.h is the scenario editor's layout sites (generated from the two exes' diff by
// scripts/build/gen_editor_layout.py, no part of the spec) - nothing of it is used outside game/api/, and game/api/
// uses only base/ (scripts/build/layers.py). gen/ is the spec's C (spec/game/, made by scripts/build/gen_api.py, never
// edited): every object's fields, functions and hooks in plain declarations - unit_get_speed, unit_max_speed,
// patch_aim - and their values set per build by spec_select. exe.c finds the running build (game_build, build_is) and selects its values; api_log tells the
// start's log what is missing.
//
// FIELDS: kind_get_x(obj) reads a field, kind_set_x(obj, v) writes one, kind_x_at(obj) its address - gen/'s, from the
// spec's classes (spec/game/); a hand-written accessor here where a field is read otherwise (an index, two fields
// gathered), with the generated offset (FIELD(u, of_unit_queue + 0x4, int *)).
// FUNCTIONS: the game's functions as plain C functions over types.h's objects - gen/'s from the spec (its wrappers
// keep the names the C side gave them: unit_distance, explored_by's game function), hand-written here where a call
// does more than pass its arguments on (explored_by(site, pl): the site's visibility record first).
// HOOKS: for each hooked function the type of its hook and the installer. A hook stands in for the game's function at
// its calls (patch_call: the call instruction redirected, only while it still calls that function) or in its class's
// vtable (patch_vtable: only while the slot still holds it); it calls the original through the function's wrapper
// when it wants the game's own work done. The hook types are the game's real arguments - a hook declared with other
// parameters doesn't build (a hook of a method is __thiscall too: this in ECX, as the game calls it). An installer returns how many
// places it patched; of (may be NULL) gets the number there are. Kinds not typed yet are void *. Assembler stubs (they
// read registers) are void (*)(void).
//
// OPENEE64 (EE_MOD_NATIVE, the mod as an OpenEE64 mod: openee64/, docs/openee64.md): the same names, made of
// OpenEE64's source instead of retail's addresses. This file is then openee64/api/gen/game_api.h, which
// scripts/build/gen_openee64.py makes of the files below: each function a declaration, which the C++ side defines,
// but the plain C over the API's names (scripts/build/openee64/keep.txt), which keeps its body.
#ifdef EE_MOD_NATIVE
#include "api/gen/game_api.h"
#include "api/effect_lifetime.h"
#include "api/chat.h"
int native_chat_name(native_chat_lookup lookup);
#include "game/api/native_scenario.h"
int native_trace_orders(void (*gather)(ee_resource_mgr *, ee_unit *, ee_unit *), void (*production)(ee_unit_mgr *, ee_unit *));
int native_trace_targets(uintptr_t out);
void native_balance_production(ee_unit_mgr *m, ee_unit *unit);
ee_unit *native_test_hunt(ee_resource_mgr *m, unsigned i, unsigned *count);
int native_test_select(ee_ui_control *control, unsigned line);
int native_test_center(int x, int y);
int native_test_path_area(int x, int y, unsigned ids[5]);
ee_unit *native_test_drop(const ee_zone *zone);
int native_test_computer(ee_player *player);
int native_test_save(const char *file, const char *directory);
void native_test_stop(int slot);
ee_msg *native_test_unit(int type, const float xy[2], int player);
void native_server_send(ee_server *net, server_send_fn hook, server_send_fn *previous);
void native_ui_pane_clip(ee_ui_control *control, float left, float top, float right, float bottom);
#include "api/visible.h"
void native_read_frame(void *info, native_frame *out);
void native_write_fighting(void *info, float value);
int native_visible_begin(void *context, native_visible *out);
void native_visible_row(void *context, unsigned long row, long *y, long *first, long *last);
void native_visible_end(void *context, const native_visible *state);
uint8_t *native_slot(int tree, uint32_t index);
int native_tile_sight(const ee_tile *tile, const ee_player *player, int seen);
unsigned long native_memories(ee_tile *tile);
ee_doppelganger *native_memory(ee_tile *tile, unsigned long index);
uint32_t native_morale(ee_unit *cu);
int native_listed(ee_unit *u);
int native_first_unit(void *units, ee_unit *u, int dry);
int native_first_memory(void *memories, ee_doppelganger *d);
int native_bar_id(uint32_t id);
int native_circle_mode(void);
int native_show_labels(void);
void native_hover_record(void *record, ee_player *owner);
int native_fighting(ee_unit *cu);
int native_gate_side(ee_unit *cu);
int native_marker_place(ee_unit *target, int x, int y, float *out);
void native_reserve_picker(void);
int patch_media_load(int (*prepare)(ee_rasterizer *, ee_model *));
void native_wall_catalog(const int *types, unsigned count, unsigned part_mask);
int patch_frame_passes(int (*during)(void));
int patch_effect_passes(int (*enter)(void), void (*leave)(void),
                        int (*blend)(void *, float, float *, int, const float *),
                        float (*progress)(void *, float, float, int));
int patch_model_transforms(int (*smooth)(void), void (*blend)(const float *, const float *, float, float *));
int patch_farm_pass2(long (*hook)(ee_farm_fx *));
int patch_farm_step(long (*hook)(ee_farm_fx *));
long native_farm_draw(ee_farm_fx *farm);
long native_farm_step(ee_farm_fx *farm);
ee_vertices *native_hull_vertices(ee_model *m, int frame, const uint16_t **indices);
int native_farm_table(float *values);
int native_read_vertex(ee_vertices *va, uint32_t index, float *xyz);
void native_write_vertex(ee_vertices *va, uint32_t index, float x, float y);
int patch_scene_effects(void (*cleanup)(void));
int native_create_queues(uint8_t **pending, uint8_t **retired);
uint8_t *native_live_queues(void);
void native_rotate_queues(uint8_t *pending, uint8_t *retired);
void native_empty_queues(uint8_t *handle, int release);
void native_destroy_queues(uint8_t *pending, int release);
void native_visit_queues(uint8_t *handle, int (*visit)(void *, int, uintptr_t, void *), void *context);
int native_queue_effect(void *object, uint8_t *pending);
int patch_render_pools(uint32_t minimum);
int patch_ghost_record(int (*policy)(void));
int patch_visible_walk(int (*hook)(void *, void *));
int native_picker_counts(unsigned long *entries, unsigned long *unique);
int native_draw_digest(unsigned long *units, unsigned long *trees, uint32_t *hash);
uint32_t native_collect_live(void *owner, void *context);
int native_turn_counts(const ee_unit *cu, uint32_t *a, uint32_t *b);
int native_copy_turn(const ee_unit *cu, int wheel, uint32_t i, uint32_t *bits, ee_model **model);
void native_resize_parts(void *record, uint32_t turrets, uint32_t orbitals, uint32_t wheels);
void native_write_part(void *record, int kind, uint32_t i, uint32_t bits, ee_model *model);
float *native_part_angles(void *record, int kind, uint32_t required);
ee_model *native_copy_pose(const ee_unit *cu, float *pose);
uint32_t native_turret_count(const ee_unit *cu, const ee_dmg_model *graphics);
int native_model_visible(const float *pose, ee_model *model, uint32_t frame, float scale);
void *native_render_map(int index);
void native_insert_unit(void *map, void *texture, void *record);
void native_insert_tree(void *map, void *texture, void *record);
size_t native_render_size(int index);
int native_render_matches(int index, size_t at, uintptr_t key, const void *record);
void native_select_unit_record(void *rec);
void native_select_tree_record(void *rec);
uint8_t *native_tree_list(uint32_t count);
void native_tree_delete(uint8_t *list);
uint8_t *native_tree_at(uint8_t *list, uint32_t i, int reset);
void native_draw_bars(void *rec, float own, const uint32_t *cargo, uint32_t count);
void native_clear_draw_bars(void *rec);
uintptr_t native_shadow_key(const ee_dmg_model *g);
#define draw_shadow_key native_shadow_key
#define draw_anim_key(g, anim) ((uintptr_t)graphics_anim_texture((g), (anim)))
ee_ui_control *native_editor_rgb(unsigned id, const float rect[4], ee_ui_form *form, int *index, int (*submit)(const char *));
int native_editor_shift(void);
int native_editor_control(void);
int native_queue_base_text(ee_status_button *button);
int native_editor_reload(const char *path, int (*read)(void *, int, int, uint8_t));
void native_editor_order(int kind, int from, unsigned target, int queued, float x, float y, float facing, int attack);
void native_editor_turn(ee_camera *cam, float *angles, float (*lift)(ee_camera *), float limit);
int native_card_folding(void);
int native_card_kinds(ee_icon_bar *bar, int *kinds, int capacity);
int native_card_counts(ee_icon_bar *bar, int *counts, int capacity);
int native_card_base_text(ee_icon_bar *bar, int custom);
int native_editor_brush(int brush);
int native_editor_elevation(void (*made)(ee_se_elevation *, int *, ee_ui_form *), void (*closed)(ee_se_elevation *));
void native_editor_cliffs(ee_se_terrain *panel, const char *rock1, const char *rock2);
int native_editor_units(void (*made)(ee_se_unit *, int *, ee_ui_form *), void (*closed)(ee_se_unit *),
                        void (*update)(ee_se_unit *), int (*listed)(int));
int native_editor_terrain(void (*made)(ee_se_terrain *, int *, ee_ui_form *, void *), void (*closed)(ee_se_terrain *));
ee_ui_control *native_editor_search(unsigned id, const float rect[4], ee_ui_form *form, int *index,
                                    void (*changed)(ee_ui_control *));
void native_editor_delete(ee_ui_control *control);
unsigned long *native_color_slots(uint8_t *sets, unsigned i, unsigned *n);
ee_color_type *native_editor_color_type(unsigned i);
void native_editor_set_color(void *mesh, unsigned long x, unsigned long y, unsigned long set);
void native_editor_set_water(void *mesh, unsigned long x, unsigned long y);
void *native_editor_effects(void);
void native_editor_preview(float *loc, int block);
void native_editor_retain(ee_unit *unit);
void native_editor_release(ee_unit *unit);
ee_ui_control *native_diplomacy_edit(unsigned id, unsigned long chars, const float rect[4], ee_ui_form *form,
                                     int *index, long (*keyboard)(ee_ui_control *, int, long));
// Native training uses an actual EETown. The expansion is a mod of the same game.
ee_town *native_training_town(void);
int native_economy_aoc(void);
void native_summary_install(void);
int native_wall_buffers(ee_model *model);
int native_wall_vertices(ee_vertices *vertices, uint32_t count);
int native_wall_indices(ee_polygons *indices, uint32_t count);
int native_wall_finish(ee_model *model, ee_vertices **vertices, ee_polygons **indices, int commit);
#if defined(__APPLE__)
void native_startup_install(void (*observe)(int loading, int finished, long result));
void native_player_leaving(void (*forget)(ee_player *));
#endif
// Only the native engine labels gathered credits before ordinary stock accounting.
int patch_gathered_resource(int (*share)(ee_player *, int, int));
ee_attack_group *native_launch_attack_group(ee_player *pl, const int *serials, int n, ee_unit *target, int *ok, int *nsg);
void native_discard_repair_goal(ee_goal *goal);
// The scroll test constructs an EEAScroll in storage sized by the host.
size_t native_scroll_size(void);
void native_scroll_destroy(ee_scroll *obj);
#include "game/api/native_sound.h"
void native_camera_publish(void);
void native_camera_capture(float eye, float rear);
void native_resize_editor(int width, int height);
void native_resize_other(int w, int h, int force, int flag);
int native_camera_focus(void);
int native_camera_pitch(int epic);
void native_edge_scroll(void (*move)(float, int), uint32_t (*clock)(void));
void native_quake_camera(int (*offset)(float, float));
void native_edit_focus(int enabled);
void native_frame_wait(int mode);
void native_form_changes(int redraw, long (*policy)(int, void *, void *, ee_ui_form *));
long native_form_next(int op, void *manager, ee_ui_form *form);
// Native transports can decline the whole order before the game makes any goals.
int patch_idle_unload(int (*block)(ee_unit *));
int patch_ferry_gatherers(int (*block)(ee_unit *, int, int));
int patch_carrier_idle(int (*keep)(ee_player *, ee_unit *));
#else
#define draw_shadow_key dmg_model_get_shadow_key
#define draw_anim_key graphics_anim_key
#include "game/api/types.h"        // the game's objects typed: ee_player *, ee_unit * ...
#include "game/api/builds.h"       // the exe builds the mod knows: the spec's builds (ee, aoc)
#include "game/api/gen/values.c"   // the spec's values: offsets, addresses, slots (spec_select sets them)
#include "game/api/exe.c"          // which build runs: game_build
#include "game/api/editor_layout.h"   // the scenario editor's layout sites (generated, both builds)
#include "game/api/layout.h"       // FIELD: a read at a field's offset or a plain number
#include "game/api/patching.c"     // the installers' helpers: patch_calls, PATCH_LIST, site_index
#include "game/api/gen/enums.c"    // the game's enums (spec/game/scenario_lists.cs ...): the spec's C types fields by them
#include "game/api/scenario_lists.c"   // the scenario editor's lists: a player by number, the class filter by build
#include "game/api/gen/gen.c"      // the spec's C (spec/game/, scripts/build/gen_api.py)
#include "game/api/game.c"         // the game's globals, memory, strings, actions, simulation, run
#include "game/api/unit.c"
#include "game/api/unit_type.c"
#include "game/api/player.c"
#include "game/api/goal.c"
#include "game/api/tech.c"
#include "game/api/zone.c"
#include "game/api/ai_managers.c"
#include "game/api/attack.c"
#include "game/api/map.c"
#include "game/api/path.c"
#include "game/api/movement.c"
#include "game/api/formation.c"
#include "game/api/setup.c"
#include "game/api/random_map.c"   // the random map's types: the game's list, a type more
#include "game/api/messages.c"
#include "game/api/scenario.c"
#include "game/api/ui.c"
#include "game/api/engine_display.c"
#include "game/api/engine_sound.c"
#include "game/api/graph.c"
#include "game/api/hooks.c"        // the game's code patched where no object is concerned
#include "game/api/files.c"        // the data files' search (Low-Level Engine.dll's FSPath)
#endif

// Keep retail vector aliases outside the API declarations copied by gen_openee64.py.
#ifndef EE_MOD_NATIVE
#define sm_triggers scen_mgr_triggers_at
#define sm_conditions scen_mgr_conds_at
#define sm_effects_list scen_mgr_effects_at
#define sm_objects_list scen_mgr_objects_at
#define sm_areas_list scen_mgr_areas_at
#define sm_conditions_of trigger_conds_at
#define sm_effects_of trigger_effects_at
#define sm_chars(ws) FIELD((ws), 4, const char *)
#endif
