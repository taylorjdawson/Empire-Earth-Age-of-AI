# A2 camera range, editor and input

Local `codex/a2-camera-range` work for OpenEE64 #7.

| Repository | Base | Tested change |
| --- | --- | --- |
| Engine | `e8ed25ed` | `b91d12d2490fe3026b5d217f19f3e7dacad73a6c` |
| AI | `7242c578` | `cb36272d60605cf000d3f4740c4b2028d657ab57` |

The read-only integration checkout advanced during the work. Final AI
generation and verification used its existing macOS arm64 build at
`7ee717cf400790379cf1dce95612cdbe3c537742`, which includes the host
change. An older build lacks the seven presentation entries.

## Reproduce

Use the project virtual environment's Python as `PY`. From the changed
engine checkout run the source check and five isolated unit compilations.

```sh
"$PY" -IB tools/override_entry.py check
"$PY" -IB tests/mods/camera_range.py
```

From the AI checkout set `OPENEE64` to the paired checkout containing the
existing arm64 build and run the following.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/camera_range.py
"$PY" -IB tests/camera_audio.py --check-target
for t in editor_input ui_adapters
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed. The new target fixture checks the three affected module
units, including the C translation unit, for lowered signature conflicts,
missing C++ imports, each entry and base export, matching next labels and
real callers. ASan and UBSan exercised the extracted C and C++ policies
with synthetic host objects. The host fixture checks stock defaults,
declared camera shapes, editor lifetime and calls in the arm64 entry IR.
No full rebuild, combined strict gate, module link, game, rendering,
input-device, sound or LAN test here. Integration owns those controls.
The baseline strict check still blocks linking.

## Caller changes

The [baseline split](a2-integration.md#next-split) counted 260 distinct
direct engine placeholders and 143 failed installers. The focused scan
of the new C IR using the same source ownership rules counted **245 and
137**. Camera/audio went from **19 to 7** placeholders and **30 to 24**
installers. Editor-owned hotkeys under clipping went from 94 to 91
placeholders. No new missing targets.

- Camera range resolves `camera_shape_open`, `camera_eye_far_at`,
  `camera_far_at`, `camera_lift_reach_set`. The new native startup
  caller also uses the bound `camera_fov_at`. `native_camera_publish`
  publishes the mod's working values to the host readers.
- Editor resolves `editor_form_init`, `apply_editor_layout`,
  `key_scroll_new`, `ui_form_add_hotkey` and the three editor-owned
  calls `toggle_perspective_new`, `ui_form_add_press_hotkey`,
  `ui_form_add_ctrl_hotkey`. `native_resize_editor` continues the
  editor-only resize chain. The native callback no longer calls the
  general `set_resolution` directly.
- Events resolve `eeuie_keyboard_scroll_execute`,
  `eeuie_hot_key_zoom_execute`, `eeuie_grab_scroll_execute`,
  `eeuie_wheel_zoom_execute`. The six installers are
  `patch_editor_form`, `patch_editor_resolution`,
  `patch_key_scroll_execute`, `patch_hot_key_zoom_execute`,
  `patch_wheel_zoom_execute` and `patch_grab_scroll_execute`.
  The last two still depend on the mod's own renderer at installation.
  The fixture installs them explicitly to exercise their chains.

## Ownership and remaining evidence

- `EEGetCameraRange` keeps the eye offset negative, rear and lift
  distances positive and FOV in radians. Host Max Zoom and aspect
  correction still apply. The ground lift and the ten-tile hill sight
  test remain separate. Startup registers the refresh callback without
  calling an uninitialized next slot. The loader populates those slots
  after EEModMain. Camera update refreshes the map and blend before rear
  clipping. The fixture checks a delayed rear change, a changed map,
  an invalid lift, and fallback FOV.
- `EECreateEditorForm` leaves construction in the engine and returns
  its single manager-owned form. Registration uses that result before
  the manager stores it. `EEResizeEditor` runs during the graphics pause
  with the retained form and resets the prior players even at the
  default size. Width and height remain unsigned long through the native
  chain when outside the C int range. The mapped form keeps its design
  and anchors. The mod sets its inclusive window rectangle and marks the
  controls dirty. Actual display scaling and hit tests need a live trial.
- The four ProcessEvent overrides keep UIForm and UIEntity pointers
  in a scoped per-thread context across nested callbacks. Retail words
  carry no addresses. Forwarded native long results survive the round
  trip. UIForm takes ownership of each hotkey event. Native arrow input
  continues through the host's edit capture and EEScrollHeldKeys logic.
- Remaining direct placeholders are `ee_graphics_screenshot`,
  `tnl_vb_sysmem`, `mixer_fn_at`, `mix_channels`, `mix_max_channels`,
  `mix_rate` and `mix_set_rate`. Next isolate the native
  `EEGraphics::RenderTo(EEScreenCapture*)` request with its long width,
  output surface and completion event. The retail int pointer cannot
  represent that ownership. The mixer still needs typed callback
  observation and native device capabilities. Camera sight, height,
  tilt, screenshot and scroll timer installers remain unresolved.
