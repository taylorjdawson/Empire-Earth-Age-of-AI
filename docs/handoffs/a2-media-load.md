# A2 media loading and first-user wall preparation

Pair AI production `14a5e181` and tests `0145043e` (base `f632aa9f`)
with engine `05bd3ae` (base `57d8967f`). The engine branch tip
`ac4de60` has the same tree as `05bd3ae`. It cancels an intermediate
experiment with storage for folded extensions. Only `05bd3ae` is needed.
The AI fixtures used the combined arm64 host at `8d58aaa`.

## Ownership

* The retail `hook_acquire` is the caller of `graphics_lock`, installed
  by `patch_acquire`. Both remain retail-only. Native repeat users already
  have a fast count path in `EEGraphicObject::LoadMedia`. Both wait paths
  and `UnloadMedia` test the loading flag under that translation unit's
  actual database lock, releasing it for sleep. The first user sets the
  flag and count under the lock, then drops the lock for loading. The flag
  stays set until the object has installed all of its media and parts.
* One new presentation entry, `EEGraphicObject::AcquireMediaModel`,
  covers root, shadow and the two named-part loads. The mod installer
  `patch_media_load` chains through `media_model`. The engine takes the
  caller reference under the model manager lock. An unnamed part keeps
  its own reference to the root. Disabled, foreign preparation, shadow,
  non-wall and unclassified requests pass directly to the next owner.
* At game start the simulation thread copies positive media indices
  from the seven resolved wall classes. It publishes a bounded snapshot
  of numbers only. No player walk or nested tower load runs on the loader.
  During a refresh the loader can take the stock path. Slots 3, 6, 9,
  10 and 11 qualify, including their root when a qualifying slot is
  unnamed. The synchronous callback rechecks the active rasterizer,
  unique model and materials, then invokes the existing skirt builder
  with the wall's own bottom texture row. No pointers escape into a
  loader-side table.
* For preparation the manager loads a fresh candidate with a copy of the
  frame map under its lock. It registers a successful model by a private
  key after buffer replacement and material updates. Removal uses identity.
  A declined candidate or failed private load releases private state and
  tries the ordinary filename path once. The original cached model is
  never modified. This can cost a second read and increases memory for
  repeated names. Existing boxes stay unchanged for the simulation fit.
* A missing shadow or named part can still return 9 with a counted user.
  Another acquire can return 0 without retrying. Retry after final release.
  Each native fit holds one user through both animation reads and releases
  it on every return, including failure. No new overlap mode is enabled.

## Offline checks

Run with the project Python in `PY`, a built paired host in `OPENEE64`
and the AI checkout as the working directory.

```sh
export OPENEE64_TARGET=macos-arm64
(cd "$OPENEE64" && "$PY" -IB tests/mods/media_load.py 57d8967f)
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/simulation_state.py --check-target
for t in media_load render_passes render_fill wall_buffers render_walk draw_records render_maps camera_audio damage_display
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed. The host test compiled both real owner units and found four
calls from LoadMedia to the one marked entry. It compared manager reuse
and release with the base revision, injected failures and verified retries,
cache separation, reference and footprint balance. The AI fixtures ran
the real selection, skirt, transfer, fit-lease and loader bodies against
synthetic owners under ASan and UBSan. A shared-frame triangle grew from
three to seven vertices and one to three triangles. Refused allocations
and invalid indices left the old arrays intact. Loader checks cover both
wait paths, unloading during a load, 15 root/alias releases, partial
failure and a new successful load.

Production IR requires `ws_skirt_make` and excludes `wx_make`, `wx_caps`
and the two retail acquisition calls. A separate compile probe checks the
dormant extension builder's buffer calls. This branch's shared checker
still expects folded callers. Use the coordinator's paired checker update
for the active caller and exclusion checks. No global gate was run here.

## Remaining evidence

Preloaded graphics and player-specific media outside the class snapshot
stay stock until a qualifying first load. Tower foundation matching and
folded extensions require separate dependency and renderer ownership.
No live game, visual comparison, loader stress, performance, LAN, full
build or package test was run. Exercise first load, concurrent repeat,
last release and reload across a scenario change on a combined build.
Compare disabled and enabled wall fits, clipping, memory and load latency.
The deterministic lock fixture does not prove arbitrary thread scheduling
or safe rasterizer replacement during a live draw.
