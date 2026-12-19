# A2 camera, display and sound callers

Local AI branch `codex/a2-camera-audio`, base `8b9f2ddfc7c91838667f65b62b6bdc2fdb490402`.
Replay `9c4a7ae3` then `1a93639f`. The read-only engine began at
`a15081308a142f1abcd308e1e9b656cc068763d8`. It advanced during parallel
work. Final regeneration, compilation and tests ran with engine
`06aca7e7cab8dc91f6a7d1a2a1034fd5c398dbef` and its existing arm64
build. No engine edits, installer changes or new marks.

## Reproduce

Set `OPENEE64` to the engine checkout with its built game metadata and
`PY` to the project virtual environment's Python. From the AI root run

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/camera_audio.py --check-target
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed. The target test compiles the C translation unit and both
handwritten C++ files to pre-optimization LLVM IR. No lowering conflicts
or unexported non-runtime C++ imports in that slice. The ASan/UBSan
fixture runs the adapter bodies, scroll command, mixer guard and paused
count on synthetic objects. It includes the paired engine's tile checks,
floor helpers and GetMeshZ interpolation. It exercises valid terrain
samples only. GetMeshZ directly indexes point rows, so callers still
need valid coordinates. It also checks all eight combinations of wheel
readiness, cinematic and mode 3, exact form type, in-place focus Z,
window save and restore, native pointer stride, incomplete mixer hooks
and propagation of the conductor's result.

## Direct callers

Distinct generated missing names called directly from `dll/engine`
went from **341 to 305**. Distinct left-out installers stayed **145**.
The baseline and final scans used line-table ownership and direct
call/invoke edges. These are local counts, with no inference about
the combined strict inventory. The 36 removed names covered 108
previously missing call sites. Added missing names and installers were
both zero. The following rows group the removed names.

| Area | Resolved calls |
| --- | --- |
| Camera and form | `game_camera`, `camera_look_at`, `camera_pan`, `camera_yaw`, `editor_is_on`, `game_camera_fixed_at`, `game_cinematic_at`, `ui_form_is_game` |
| Input | `game_mouse`, `input_mouse`, `mouse_wheel_notches`, `wheel_zoom_free`, `scroll_speed`, `scroll_setting`, `scroll_action_init`, `scroll_get_key`, `scroll_set_key` |
| Window | `game_window`, `window_get_width`, `window_get_height`, `window_set_width`, `window_set_height`, `game_res_w`, `game_res_h` |
| Terrain | `mesh_has_tile`, `mesh_z`, `mesh_surface_z` |
| Audio | `sound_manager`, `sound_percent`, `snd_set_max_channels`, `set_music_folder`, `sound_mgr_get_slots`, `sound_mgr_get_cats_begin`, `sound_mgr_get_cats_end`, `sound_mgr_get_paused_begin`, `sound_mgr_get_paused_end` |

Three more typed adapters (`game_screen_ready_at`, `camera_fixed_view`,
`grab_setting`) have no direct engine caller in this target's scan.
The native scroll command adds `native_scroll_size` and
`native_scroll_destroy` around the real constructor. Retail keeps its
existing buffer. The four key indices follow `scroll_move` and
`EEAScroll::Update` in left, right, top, bottom order. The diagnostic's
existing down/up strings still set bits 2/3 respectively. No direction
change was folded into this port.

The generator flags several plain C candidates. The layer deliberately
uses the host wheel axis, zoom and orthographic state, and typed terrain
water bits. No generated files were edited. The collector's
`camera_yaw` now reads `gRenderEnvironment.mCameraYaw` in
`engine_display.cpp`. Keep this single definition when merging.
`scroll_speed` is the camera zoom. The two speed sliders are separate.
The editor reads the selected Game Settings resolution even when
windowed resizing has changed the live GEWindow dimensions.

## Still open

- The camera shape functions expect mutable distances and live changes
  to zoom and ground reach. EECameraControl uses constants, Max Zoom and
  a separate free view. EEModHost's startup `mSetCameraShape` covers
  field of view, normal view distance and fog. It cannot return those
  writable pointers. Design the dynamic behavior with the host before
  enabling shape, lift, screenshot or pitch hooks.
- Host UI events take `UIForm*` and `UIEntity*`. Several retail
  wrappers carry a 32-bit entity argument. Preserve the full pointer
  and the original event chain before binding zoom, scroll and editor
  rotation. The renderer also calls EEScrollEdges directly. Installing
  only the retail action hook would miss this path. Menu layout,
  frame hooks and UI clipping were outside this pass.
- The four remaining `mixer_fn_at` calls still reach the missing gate.
  Three duplicate lookups were removed by validating all slots before
  any write. The native mixer uses long and unsigned long callbacks and
  typed SESample pointers. The retail logger replaces int callbacks.
  Implement an ABI-correct notification path before enabling it. The
  Miles channel array, rate and maximum use plugin-specific storage or
  code absent on macOS. SetMusicFolder and SetMaxChannels now forward
  real calls. Their installers and both Play hooks are still unbound.
- No combined inventory, linked module, game, audio playback or LAN
  run here. Integration owns the strict gate and paired build.
