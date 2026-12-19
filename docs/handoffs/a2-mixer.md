# A2 sound and map capture

Local OpenEE64 #7 work on `codex/a2-mixer`.

| Tree | Base | Change |
| --- | --- | --- |
| Engine | `7ee717cf400790379cf1dce95612cdbe3c537742` | `9c544dc30873a4ffa536f5015db27dd002a9fe62` |
| AI | `9311594191e3ce06accf5634a78d09d3c6b60c52` | `ad23affd071c6595814f7433135542a2b5ec995c` |

## Reproduce offline

Use the project's Python environment as `PY`. In the engine checkout run

```sh
"$PY" -IB tools/override_entry.py check
"$PY" -IB tests/mods/mixer.py
```

Both passed. The second needs the base commit in history. It compiles four
macOS arm64 units, checks eight presentation signatures, compares their
fallback bodies to the base and checks the graphics vtable and the manager's
nested play call. The first attempt to check RenderTo as a direct call failed.
It is virtual, and the test now checks the actual vtable and source caller.

In the AI checkout point `OPENEE64` at an already built engine with the
entries. Generation against the old metadata stopped on the missing RenderTo
mark. Generation and all three scoped tests below passed against the rebuilt
`48f352ef9b5641a2b5ed659d641876a24de28ce1` and again using the combined
568-entry build at `e534608a204aa8df147c42b38c2665bf58c9f3c8`. The latter
checkout subsequently advanced to `6a946a0` with only the AoC data assembly
script and its test changed. The four source checks also passed.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/camera_audio.py --check-target
"$PY" -IB tests/camera_range.py
"$PY" -IB tests/mixer.py
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

The focused IR check found all eight overrides and matching `$next` labels,
host and base exports, no ABI conflicts and no unresolved non-runtime C++
imports in the three inspected units. It still counted 184 distinct missing
calls and 126 left-out installer names called directly from engine code
across the AI checkout. The coordinator owns the combined strict inventory.

## Native behavior and limits

* The graphics entry is `EEGraphics::RenderTo`. The UI retains its actual
  request, full-width mutable width, surface and event. SaveScreenShot still
  saves and signals once. The module scopes the zoom-one eye and rear to
  the current thread during orthographic map drawing. It suppresses the
  ordinary FOV refresh during the temporary camera ride. The normal view sees
  the published zoom when the engine restores projection before its final
  update. No render walk, thread creation, surface release or signal changed.
* `SESoundManager::Play` calls `PlayAndReturnReferencedNode` and releases
  its own reference. A thread-local scope suppresses duplicate observations
  on that manager. Direct callers still get their own referenced node.
  `SetMaxChannels` uses the live mixer maximum only with clamping enabled.
  `SEConductor::SetMusicFolder` routes both base and AoC through the existing
  policy and calls the next implementation for each attempt. Stock always
  returns success here, so a real failed folder search remains unverified.
* `SEMixer::SetChannelSample`, `PlayChannel` and `SetSampleVolume` dispatch
  through the same plugin methods as stock. Events stay off until logging is
  enabled and the manager and log exist. The module copies scalar results
  into two fixed batches, retains no host objects, and logs from the tick.
  Contention and overflow can lose diagnostics. The tick reports those losses.
  Disabling observation clears the pending batch. The plugin table is never
  patched. The loader owns all eight chains for the module's lifetime.
* The sanitizer fixture executes the selected host's Play, SPIMPlayChannel,
  SPIMIsChannelBusyPlaying and SPIMSetSampleVolume bodies against synthetic
  objects. It exercises direct and nested references, wide IDs and counts,
  existing errors including no sample, two producers, overflow, disable,
  disabled defaults, music forwarding, nested captures and camera restoration.
  It verifies the save and restore ordering against source.

The prior camera/audio inventory listed seven missing calls and 24 failed
installer names. Six missing names leave the native call graph
(`ee_graphics_screenshot`, `mix_channels`, `mix_max_channels`, `mix_rate`,
`mix_set_rate`, `mixer_fn_at`). Four retail installer calls are superseded
(`patch_graphics_screenshot`, `patch_snd_play`, `patch_snd_playref`,
`patch_snd_set_max_channels`). `patch_set_music_folder` now has a real body.
These changes account for six and five names respectively, with eight new
marked targets. The unrelated `tnl_vb_sysmem` and 19 other installer names
remain outside this slice. Generated retail placeholders can still exist
without native callers.

The native mixer uses the host's Sound Channels configuration and reports
its actual device rate and SPIM status. The Miles-only maximum rewrite,
sample-rate setter and drop-reason imports have no native equivalent here.
A requested rate override is logged as unsupported. Enabling a selectable
rate needs host device configuration before activation and coordinated music
and movie resampling. Do not claim rate selection from the absence of a
Miles call. No game, device, screenshot file, package, LAN or Windows run
was performed. Check pre-existing orthographic mode and host Max Zoom above
zero with a permitted future game test. The host applies its own zoom scale
after range lookup, and the fixture only covers restoration to perspective.
