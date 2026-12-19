# A2 camera input and display

Local OpenEE64 #7 work on `codex/a2-camera-input`.

| Repository | Base | Source and tests |
| --- | --- | --- |
| OpenEE64 | `31e2e5335192d37a7c8eb4b7253018d4d0cf4d8f` | `ccc742528967568463ae5991a600311a67e8b8b0` |
| AI | `432c2a15e7af6bb746416c2ff7d3a5db80df0ddf` | `78efcf4f47eee18eeef02ea1758bffa8bd9a0f9f` |

## Evidence

The prior camera/audio group had one missing name and 19 left-out installer
names. In scoped arm64 IR, the direct callers in `camera.c`, `display.c` and
`quake_shake.c` now have zero names in either generated list. Three installers
have new native bodies. The other sixteen uses of retail installers and the
DX7 DLL patch are replaced by the native paths below. The generator can still
emit unused retail bodies. The combined inventory and strict gate belong to
the coordinator. No global checks or baseline expectations were changed.

With the project virtual environment's Python as `PY`, from the engine branch
run the following. The stock comparison requires the base commit in history.

```sh
"$PY" -IB tools/override_entry.py check
"$PY" -IB tests/mods/camera_input.py
"$PY" -IB tests/mods/camera_range.py
```

All passed. Seven isolated units expose ten new arm64 presentation entries.
The checks compare the original UI bodies, preserve the order of the quake's
random draw, flag, camera move and saved location, and check the graphics
thread's pause and writer-yield paths. The previous seven entries still pass.

From the AI branch set `OPENEE64` to a paired engine checkout with its
existing arm64 build. The final run used the combined 623-entry host at
`36a08d9356874b41229991b3c5505897cd3238fb`.

```sh
export OPENEE64_TARGET=macos-arm64
for t in layers style spec_check settings_check gen_openee64
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB tests/camera_input.py
"$PY" -IB tests/camera_range.py
"$PY" -IB tests/camera_audio.py --check-target
"$PY" -IB tests/mixer.py
```

All passed. The camera check requires matching names, signatures, presentation
kind, exports and next slots for thirteen new chains and the seven existing
ones. The sanitizer fixture runs the selected host's actual GX allocation
and lock, minimap scale and extracted C/C++ policies on synthetic objects.
An earlier form adapter failed the existing `window_set_width` live-call
check. The final version runs the existing menu policy through typed form
continuations. Across all engine files in this AI checkout the focused
camera/audio test still reports 97 direct missing names and 73 direct
left-out installers outside the three assigned files.

## Ownership and follow-up

* `patch_camera_lift_z` serves scroll and go-to targets through
  `EECameraGroundZ`. The host checks the hill sight line at its own ten-tile
  distance independently of lift reach. The editor agent owns eye floor and
  free-camera range. `patch_cursor_ground_z` checks only a failed pick's
  tile centre. A valid tile retains the next implementation's double result.
  An out-of-map or nonfinite point gets water level without sampling the mesh.
* `camera_follow_ends` handles both clears together when the host asks about
  a followed unit. A lock with no followed unit does not raise this event.
  `camera_pitch` composes the epic curve with the incoming pitch. The same
  event makes the host's minimap outline use the live pitch. The host owns
  picture and hit mapping through GetMapScale and keeps its own CopyData,
  captured drag, flare mode and posted action. There is no global mouse
  hook or borrowed minimap pointer in the native input path.
* The three existing edge marks are `EEAScroll::Update`, `Virtual4` and
  `EEScrollEdges`. The base or AoC handler decides accepted edges, including
  full-screen, mouse freeze and Option grab exclusions. The default forwards
  to that chain. Selecting the other game's curve uses a timestamp and mask
  for at most 100 ms and either elapsed frame time or whole 10 ms polls.
  The expansion is an active mod, so the native branch uses
  `native_economy_aoc` instead of the fixed retail column. Wheel and grab
  dispatch retain the host event owners. A mapped edit box uses its design
  coordinates for outside-click release after the keyboard update.
* Push, SwapForm, PopTo and Pop run the menu policy once per outer change.
  The native manager redraws after success when enabled. The editor resize
  chain bypasses `patch_other_resolution` while it owns the switch. Other
  resizes use the original UI and flags. Overwide dimensions stay native.
  The separate Windows menu render target is unavailable on macOS.
* `EEApplyQuakeCamera` accepts a computed origin and target. ShakeCamera
  retains the simulation state, including AoC's shared call. The offset and
  120 ms fade are tested with a synthetic consumer. The Mac host draws the
  view itself, so the live path takes the stock camera move. An offset-only
  Mac effect would need a presentation transform consumer that cannot
  feed back into camera control, picking or saved state.
* `RTSFrameIdleDelay` controls only the ordinary sleep. Auto yields for a
  draw within 100 ms and preserves the host delay before the first draw or
  when idle. The input lock, mouse refresh, pause handling, paced-frame
  writer yield and render walk remain host-owned. GX already returns its
  CPU array from Lock. `vertex_sysmem` cannot choose a video-only buffer
  on this backend. The fixture checks the writable allocation, with no GPU.

No game, installation, package, device, Windows, performance or LAN run was
performed. Test active AoC selection, Option drag, mapped clicks and live
frame pacing under a separate game reservation after integration.
