"""Pre-link checks for the Mac layer. Compile source to IR only, without executing a module."""
from collections import defaultdict
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import re
import subprocess


def compile_ir(plat, folder, jobs):
    import native_mod
    import ee

    def emit(src):
        # Same view, flags and pre-optimization stage as native_mod.compile_units.
        # Keep C line tables for the caller audit, without full C++ debug data.
        cmd = plat.head(src, 'exe', ())
        debug = '-gline-tables-only' if src.suffix == '.c' else '-g0'
        text = subprocess.check_output([*cmd, debug, '-S', '-emit-llvm', '-Xclang', '-disable-llvm-passes',
                                        '-o', '-', src], text=True, cwd=ee.ROOT)
        return src.relative_to(folder).as_posix(), text

    with ThreadPoolExecutor(jobs) as pool:
        return dict(pool.map(emit, native_mod.native_units(folder)[1]))


def inspect_ir(texts, plat):
    import override_entry
    overrides = set(override_entry.module_scan(texts, plat.marked, plat.exported))
    signatures = defaultdict(set)
    definitions, declarations, labels = set(), set(), set()
    calls = defaultdict(set)
    for text in texts.values():
        for line in text.splitlines():
            if line.startswith('define '):
                fn = override_entry.Definition(line)
                caller = fn.name
                definitions.add(caller)
                signatures[caller].add(fn.signature())
            elif line.startswith('declare '):
                # Use the engine's return/parameter lowering for both sides of C linkage.
                proto = re.sub(r'^declare (?:!dbg !\d+ )?', 'define ', line)
                fn = override_entry.Definition(proto + ' {')
                declarations.add(fn.name)
                signatures[fn.name].add(fn.signature())
            elif line.startswith('@') and '$next' in line:
                label = re.match(r'^@"\\01_(_Z[^"]+)\$next" = external global ptr', line)
                if not label:
                    raise SystemExit('invalid Mach-O $next declaration: ' + line[:160])
                labels.add(label[1])
            elif '@' in line and ('call ' in line or 'invoke ' in line):
                match = re.search(r'\b(?:call|invoke)\b.*?@([\w.$]+)\(', line)
                if match:
                    calls[match[1]].add(caller)
    conflicts = {n: sorted(signatures[n]) for n in declarations & definitions if len(signatures[n]) != 1}
    return overrides, labels, conflicts, calls, declarations - definitions - plat.exported


def manual_fallbacks(calls, targets, demangle):
    """Check native call paths that have no generated missing-body marker."""
    failed = set()
    bridge = 'native_launch_attack_group'
    mission = {demangle(name) for name, callers in calls.items() if bridge in callers}
    if ('ag_launch' not in calls.get(bridge, ()) or
            not {'EECPAGTask::SetUnit', 'EECPCombatStrategy::Reset', 'EECPCombatManager::IsValidTask',
                 'EECPAttackCommander::CreateGroupFromStrategy'} <= mission):
        failed.add('ag_launch')
    # Both overrides must check the paired installation before using callbacks.
    guarded = {demangle(caller) for caller in calls.get('_ZL18formationInstalledv', ())}
    if (not {'EEFormation::Arrange', 'EEActiveGroup::MakeSlotGoal'} <= targets & guarded or
            any('groupmove_install' not in calls.get(name, ())
                for name in ('patch_formation_slots', 'patch_formation_goals')) or
            'fo_goal_ready' not in calls.get('fo_track_goal', ())):
        failed.add('patch_formation_slots')
    return failed


SUBGROUP_POP = '_ZN20EECPPersonnelRequest16PopSurvivingUnitEv'
PANE_SETTER = '_ZN9UIControl11SetPaneClipERK10UIPaneClip'
RETAIL_DRAW = {'ui_control_vtable_copy', 'ui_vt_draw_polygons', 'ui_vt_draw_text'}


# Verify the native setup paths before link. A lost call can otherwise
# reduce the placeholder count by silently disabling a feature.
REQUIRED_CALLS = {
    'patch_spaceship': {'collide_install', 'shiproute_install'},
    'layer_spaceship_collide': {'patch_spaceship'},
    'patch_air_crash_effect': {'collect_install'},
    'patch_air_crash_splash': {'collect_install'},
    'patch_heli_crash_effect': {'collect_install'},
    'patch_heli_crash_splash': {'collect_install'},
    'patch_effects_step': {'collect_install'},
    'patch_unit_remove_effect': {'collect_install'},
    'native_effect_pose': {'us_hook_effects_step'},
    'effect_mgr_step': {'us_hook_effects_step'},
    'patch_media_load': {'draw_many_install'},
    'native_wall_catalog': {'walls_new_game'},
    'patch_random_map_types_load': {'mapgen_install'},
    'random_map_types_load': {'hook_random_map_types_load'},
    'mapgen_types_add': {'hook_random_map_types_load'},
    'mod_msg_install': {'install'},
    'patch_diplomacy_button': {'diplomacy_screen_install'},
    'ui_form_new': {'ds_make'},
    'chat_pick_send': {'ds_send_text'},
    'chat_type_send': {'ds_send_text'},
    'native_insert_unit': {'uc_map_insert', 'um_build'},
    'native_insert_tree': {'uc_map_insert', 'um_build'},
    'native_render_map': {'um_map'},
    'native_render_size': {'um_compare'},
    'native_render_matches': {'um_compare'},
    'native_copy_pose': {'cp_obj'},
    'native_turret_count': {'cp_obj'},
    'native_model_visible': {'uc_dopp_view', 'uc_fill_corpse', 'uc_view_at', 'uc_view_cu'},
    'camera_shape_open': {'camera_shape_install'},
    'native_camera_publish': {'camera_far_write'},
    'native_camera_capture': {'camera_shape_install'},
    'native_resize_editor': {'hook_editor_resolution'},
    'patch_editor_form': {'display_install'},
    'patch_editor_resolution': {'display_install'},
    'ui_form_add_press_hotkey': {'ds_make', 'editor_camera_hotkeys'},
    'patch_grab_scroll_execute': {'camera_install'},
    'patch_hot_key_zoom_execute': {'camera_install'},
    'patch_key_scroll_execute': {'camera_install'},
    'patch_wheel_zoom_execute': {'camera_install'},
    'native_copy_turn': {'cp_turns'},
    'native_resize_parts': {'uc_fill', 'uc_fill_corpse'},
    'native_write_part': {'uc_fill', 'uc_fill_corpse', 'uc_corpse_saw'},
    'native_part_angles': {'uc_turns_between'},
    'native_sound_clamp': {'sound_install'},
    'patch_set_music_folder': {'sound_install'},
    'native_sound_watch': {'sound_tick'},
    'native_sound_take': {'sound_collect'},
    'native_sound_lock': {'cmd_sndstate', 'sound_tick'},
    'native_sound_unlock': {'cmd_sndstate', 'sound_tick'},
    'native_mixer_limit': {'cmd_sndstate', 'sound_tick'},
    'native_mixer_rate': {'cmd_sndstate', 'sound_tick'},
    'native_mixer_status': {'cmd_sndstate'},
    'native_mixer_channels': {'cmd_sndstate'},
    'native_map_records': {'map_file_install'},
    'patch_load_file': {'map_file_install'},
    'load_file': {'hook_mf_load_file'},
    'native_selection_install': {'select_install'},
    'native_selection_test': {'cmd_seltest'},
    'native_color_slots': {'hook_tp_color_table', 'tp_mesh'},
    'native_editor_set_water': {'hook_tf_paint'},
    'native_editor_set_color': {'hook_tf_paint'},
    'native_editor_color_type': {'tp_list_sync'},
    'native_editor_delete': {'ep_panel_delete', 'es_closed', 'tf_panel_delete'},
    'native_editor_effects': {'ground_effects_tell'},
    'native_editor_preview': {'hook_ep_preview'},
    'native_editor_release': {'eu_clear', 'eu_settle'},
    'native_editor_retain': {'eu_make'},
    'native_editor_search': {'es_made'},
    'native_editor_terrain': {'terrain_palette_install'},
    'native_editor_units': {'editor_search_install'},
    'patch_visible_walk': {'collect_install'},
    'native_collect_live': {'collect_at'},
    'native_read_frame': {'collect_fill', 'native_visible_begin'},
    'native_write_fighting': {'collect_fill', 'native_visible_end'},
    'native_first_unit': {'uc_drawn'},
    'native_slot': {'collect_walk', 'tl_dopp', 'uc_corpses_walk'},
    'native_visible_begin': {'collect_walk'},
    'native_visible_end': {'collect_walk'},
    'native_startup_install': {'install'},
    'native_player_leaving': {'players_install'},
    'patch_player_color': {'persona_install'},
    'autotest_clock': {'autotest_tick'},
    'ageofai_on_tick_end': {'patch_sim_loop', 'walls_install'},
    'native_bar_id': {'uc_in_bar_ids'},
    'native_camera_focus': {'camera_focus_install'},
    'native_camera_pitch': {'camera_shape_install'},
    'native_card_base_text': {'cards_draw_text'},
    'native_card_counts': {'cards_draw_text'},
    'native_card_folding': {'cards_install'},
    'native_card_kinds': {'cards_refresh'},
    'native_circle_mode': {'uc_fill'},
    'native_destroy_queues': {'fx_hook_scene_release'},
    'native_edge_scroll': {'camera_install'},
    'native_edit_focus': {'camera_install'},
    'native_editor_brush': {'hook_eu_se_paint_elevation', 'hook_eu_se_paint_terrain'},
    'native_editor_cliffs': {'tp_made'},
    'native_editor_control': {'hook_eo_up'},
    'native_editor_elevation': {'terrain_cliffs_install'},
    'native_editor_frame': {'walls_install'},
    'native_editor_order': {'eo_send'},
    'native_editor_reload': {'hook_eo_open'},
    'native_editor_shift': {'hook_eo_up'},
    'native_editor_turn': {'hook_ec_free_turn'},
    'native_empty_queues': {'native_destroy_queues'},
    'native_energy_links': {'energy_walls_install'},
    'native_fighting': {'cp_obj'},
    'native_form_changes': {'display_install'},
    'native_form_next': {'mv_form_op'},
    'native_frame_wait': {'frame_install'},
    'native_gate_side': {'cp_obj'},
    'native_herd_before': {'herd_area_install'},
    'native_herd_members': {'herd_before'},
    'native_hover_record': {'uc_fill'},
    'native_main_multiplayer': {'mp_block_install'},
    'native_marker_place': {'cp_obj'},
    'native_quake_camera': {'quake_shake_install'},
    'native_queue_base_text': {'cards_queue_text'},
    'native_remove_attributes': {'civ_powers_step'},
    'native_resize_other': {'hook_other_resolution'},
    'native_server_send': {'god_cmd', 'hook_server_send', 'sync_hook_server'},
    'native_show_labels': {'uc_show_labels'},
    'native_sp_buttons': {'player_name_install'},
    'native_wall_line': {'hook_wall_ghosts'},
    'native_wall_preview': {'cmd_wallghost'},
    'patch_camera_lift_z': {'camera_shape_install'},
    'patch_cursor_ground_z': {'camera_install'},
    'patch_ghost_record': {'collect_install'},
    'patch_order_discard': {'godmode_install'},
    'patch_render_pools': {'drawlist_install'},
    'patch_scene_effects': {'collect_install'},
    'patch_select_unit': {'godmode_install'},
    'native_editor_rgb': {'tf_rgb'},
    'native_wall_buffers': {'ws_model_ok'},
    'native_hull_vertices': {'us_hull_beam'},
    'native_read_vertex': {'fsw_read', 'us_hull_beam'},
    'native_write_vertex': {'fsw_write'},
    'native_farm_table': {'fsw_draw'},
    'patch_farm_step': {'collect_install'},
    'patch_farm_pass2': {'collect_install'},
    # The native renderer has no consumer for the folded extension table.
    # Only publish skirts prepared on an unpublished, exclusively held model.
    'polygons_get_indices': {'native_hull_vertices', 'ws_found_of', 'ws_skirt_make'},
    'ws_skirt_make': {'ws_prepare_media'},
    'dmg_model_acquire': {'ws_fit_piece'},
    'ws_fit_loaded': {'ws_fit_piece'},
    'dmg_model_release': {'ws_fit_piece'},
    'polygons_get_count': {'ws_skirt_make'},
    'rasterizer_create_polygon_array': {'ws_skirt_make'},
    'rasterizer_create_vertex_array': {'ws_skirt_make'},
    'gfx_kind': {'us_hook_effects_step'},
    'sound_play_at': {'us_hook_effects_step'},
    'native_summary_install': {'stat_graphs_install'},
    'space_buttons_apart': {'build_menu_step'},
    'se_random_map_new': {'cmd_edmap'},
    'setup_map_scales': {'cmd_edmap'},
    'native_neutral_scans': {'neutral_install'},
    'patch_set_stance': {'neutral_install'},
    'patch_allied_both': {'neutral_install'},
    'native_reload': {'reload_install'},
    'unit_aim': {'hook_aim', 'hook_missile_aim'},
    'patch_order_marks_all': {'groupmove_install'},
    'native_limit_steps': {'pop_limit_install'},
    'native_map_size': {'map_sizes_install'},
    'native_map_tiles': {'map_scale_tiles'},
    'native_game_strings': {'game_strings_install'},
    'native_chat_name': {'chat_install'},
    'patch_sim_wait': {'chat_install', 'ctl_start'},
    'patch_send_wait': {'chat_install', 'ctl_start'},
    'patch_model_transforms': {'collect_install'},
    'patch_frame_passes': {'collect_install'},
    'patch_effect_passes': {'fx_remake_install'},
    'native_reserve_picker': {'draw_many_install'},
    'native_wall_vertices': {'ws_skirt_make'},
    'native_wall_indices': {'ws_skirt_make'},
    'native_wall_finish': {'ws_skirt_make'},
    'native_computer_player': {'cmd_handover'},
    'native_add_influence': {'cmd_handover'},
    'patch_victory_check': {'takeover_install'},
    'native_observe_dialog': {'mp_start'},
    'native_pause_toggle': {'queue_pause_toggle'},
    'native_lobby_step': {'mp_thread'},
    'native_lobby_start': {'mp_lobby'},
    'setup_slot_set_flags': {'mp_local_seat', 'mp_lobby', 'randmap_rewrite'},
    'sm_triggers': {'sm_check', 'sm_list', 'sm_find_trigger'},
    'sm_conditions': {'sm_check', 'sm_list', 'sm_eval'},
    'sm_effects_list': {'cmd_trig', 'sm_check', 'sm_list', 'sm_effects'},
    'native_sm_queued_bytes': {'sm_check'},
    'native_sm_chat': {'sm_check'},
    'patch_phys_step': {'ctl_start', 'execute'},
    'patch_save_done_pop': {'ctl_start'},
    'patch_start_exec': {'start_hook'},
    'patch_skip_intro': {'skip_intro_movies'},
    'patch_srand': {'install_srand'},
    'native_trace_orders': {'trace_start'},
    'native_trace_targets': {'tr_targets'},
    'native_balance_production': {'tr_train_citizens'},
    'native_test_unit': {'cmd_spawn', 'cmd_spawnline'},
    'native_test_hunt': {'eco_food'},
    'native_test_center': {'cmd_camera'},
    'native_test_drop': {'cmd_foodcheck'},
    'native_test_path_area': {'cmd_continent'},
    'native_test_computer': {'cmd_aitoggle'},
    'native_test_save': {'cmd_save'},
    'native_test_stop': {'cmd_fmove'},
    'native_test_select': {'cmd_uifire'},
}


def binding_gaps(calls, external):
    return {name for name, sites in REQUIRED_CALLS.items()
            if name in external or not sites.issubset(calls.get(name, ()))}


def pane_gaps(calls, exported):
    """Trace native placement through the host setter, including amount editor changes."""
    required = {
        'ds_cut_controls': {'ds_place_rows', 'ds_place_items', 'ds_tl_place', 'ds_amt_open', 'ds_amt_hide'},
        'ds_cut_in': {'ds_cut_controls'},
        'native_ui_pane_clip': {'ds_cut_in'},
        PANE_SETTER: {'native_ui_pane_clip'},
    }
    broken = {name for name, sites in required.items() if not sites.issubset(calls.get(name, ()))}
    if PANE_SETTER not in exported:
        broken.add(PANE_SETTER)
    return broken | RETAIL_DRAW.intersection(calls)


def check(texts, plat, folder):
    import override_texts
    override_texts.use_itanium()
    overrides, labels, conflicts, calls, external = inspect_ir(texts, plat)
    tables = Path(__file__).resolve().parent / 'openee64'
    generated = folder / 'api/gen'
    requested = {line.split('\t')[1] for line in (tables / 'marks.tsv').read_text().splitlines()
                 if line and not line.startswith('#')}
    pending = {line.split('\t')[0] for line in (tables / 'dropped.tsv').read_text().splitlines()
               if '\tunbound:' in line}
    missing = set(re.findall(r'openee64_missing\("(\w+)"', (generated / 'missing.h').read_text()))
    left = set(re.findall(r'extern "C" int (\w+)\(', (generated / 'left_out.cpp').read_text()))
    targets = {override_texts.demangled(n) for n in overrides}
    problems = {
        'missing exports': {entry['name'] + suffix for entry in plat.marked for suffix in ('', '$base')
                            if entry['name'] + suffix not in plat.exported},
        'external C++': {n for n in external if n.startswith('_Z') and not override_texts.is_runtime(n)},
        'unsupported C': external & {'player_stock_at', 'lstrcmpiA', 'rd_lean_end', 'Sleep', 'stock_add_gathered',
                                     'patch_gathered_resource', 'player_stock_add', 'player_get_tribute_fee',
                                     'patch_formation_goals', 'native_launch_attack_group', 'patch_idle_unload',
                                     'patch_ferry_gatherers', 'patch_carrier_idle', 'native_training_town',
                                     'native_economy_aoc', 'native_discard_repair_goal', 'native_ui_pane_clip',
                                     'native_diplomacy_edit', 'native_scroll_size', 'native_scroll_destroy',
                                     'native_draw_bars', 'native_clear_draw_bars', 'native_shadow_key',
                                     'native_select_unit_record', 'native_select_tree_record', 'native_tree_at',
                                     'native_tree_list', 'native_tree_delete'},
        'no marked definition': requested - targets,
        'unresolved $next': labels - overrides,
        'missing $next': overrides - labels,
        'ABI conflict': {f'{n}: {s}' for n, s in conflicts.items()},
        'unbound adapters': pending,
        'missing native subgroup lifetime guard': {SUBGROUP_POP} - set(plat.exported),
        'retail subgroup calls': {'game_asg_queue_pop', 'patch_asg_queue_pop'} & calls.keys(),
        'incomplete native bindings': binding_gaps(calls, external),
        'unsupported media paths': {'graphics_lock', 'patch_acquire', 'wx_caps', 'wx_make'} & calls.keys(),
        'incomplete pane clipping': pane_gaps(calls, plat.exported),
        'zero bodies called': missing & calls.keys(),
        'failed installers called': left & calls.keys(),
        'missing native paths': manual_fallbacks(calls, targets, override_texts.demangled),
    }
    if not overrides or not labels or not calls:
        raise SystemExit('empty override, label or call inventory')
    print(f'{len(texts)} IR units, {len(overrides)} matching overrides, '
          f'{len(overrides & labels)}/{len(labels)} matching $next labels, {len(conflicts)} ABI conflicts')
    for category, names in problems.items():
        if names:
            print(f'{category} ({len(names)}): ' + ', '.join(sorted(names)))
    return not any(problems.values())
