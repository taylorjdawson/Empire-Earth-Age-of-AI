# A2 render records and scene ownership

Local #7 slice on macos-arm64. Host base `31e2e53`, changes `b6d2dc96` then
`5c3479bc`. AI base `432c2a15`, changes `d3791351`, `648037c8`, `562eece9`.
The AI checks used combined host `976a9e18`. Keep both host commits before
generating the AI side.

## Ownership

* `FillRenderLists` unloads both record lists and clears dependent pointers
  before `PrepareRecordPools`, outside the picker lock. The next function
  keeps stock doubling. A configured limit above 512 requests minimum unit
  and shadow capacities, capped at 32768 and 98304 respectively. Neither pool
  shrinks. The installer saves a number and never borrows a slot. The native
  draw counter reports actual capacities.
* The host retains the changed flag, ghost lock, media acquisition,
  construction, insertion and destruction in `FillGhostRecords`. The new
  `FillGhostRecord` dispatch only writes placement fields. Uninstalled,
  disabled and incompatible modes chain to stock. The live policy requires
  own walk with all copy, alternate fill, opacity and overlap controls off.
  Hover outputs, highlight IDs, battle flags, gate sides, waypoint positions,
  picker lookup, water and terrain use named host fields or methods. The
  position is copied before the waypoint goes out of scope.
* `EEReleaseSceneEffects` runs inside the initialized scene's existing
  world read lock. Detach snapshots under the collector lock, drop that
  lock before releasing effects, then chain to the original live queue
  release. Each of five pending and retired queues uses the host map/deque
  type. Rotation swaps containers. Stale-map teardown discards nodes without
  dereferencing possibly dead objects. No extra world lock or simulation
  writer was installed. A stale map cannot prove balanced references.
* Existing presentation entries `EEE3DFarm::Step` and `DrawPass2` use
  full-width long results through the C callbacks and next functions.
  Normal disabled draw and step run stock. Headless step retains the
  existing sway suppression policy. Synthetic smooth draw borrows the crop
  copy for that pass, skips free-camera rebuilds, copies the circle table
  and restores changed tops through virtual point access. The ship hull
  reader checks the frame and material spans at host width and rejects
  unreadable meshes. DX7 polygon indices are borrowed. Wreck effects use
  the host effect database, sound loading and local attenuation.

## Offline checks

Set `PY` to the workspace virtual environment Python, `HOST` to the
paired host source, and `OPENEE64` to the linked combined checkout. From
the AI root run the following with a clean generated output directory.

```sh
export OPENEE64 OPENEE64_TARGET=macos-arm64
(cd "$HOST" && "$PY" -IB tests/mods/render_fill.py 31e2e53 &&
    "$PY" -IB tests/mods/render_walk.py)
"$PY" -IB scripts/build/gen_openee64.py
for t in render_fill render_walk draw_records render_maps camera_audio damage_display
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed. The host test reconstructs stock ghost placement and scene
release against the base and checks one caller for each of three new
presentation marks in compiled IR. Generation produced 6404 names in 26
files, 986 by hand and 188 omitted installers across the tree. The new AI
test checks the real C and three C++ units in IR. Its ASan/UBSan fixtures
execute extracted production functions with synthetic owners. They compare
ghost fields to stock, exercise growth and disabled modes, rotate duplicate
references, assert lock and release order, discard stale pointers, test farm
restoration and long results, reject invalid hull ranges and simulate sound
success and failure. An initial draw-record fixture extracted an unrelated
helper between its markers. Moving that helper outside the range restored
the unchanged test. A separate object check compared `nm -u` on the three
arm64 objects with `nm -gU` on the linked host. All game imports resolved
there except the expected five module-provided next slots.

For the scoped delta, intersect the call names from the two units in
`tests/draw_records.py` with the generated missing bodies in `missing.h`
and installers in `left_out.cpp`, once per revision. Across those units
missing names went from 278 to 240 and omitted installer names from 114
to 108, with no additions. Of the coordinator's draw-records set, 39 went
to 1 and 26 to 20. The six replaced installers are `patch_draw_list`,
`patch_draw_small`, `patch_fill_ghosts`, `patch_scene_release`,
`patch_farm_fx_draw` and `patch_farm_fx_update`. These counts measure direct
calls, including disabled paths. They do not establish runtime coverage.

## Remaining work

* `graphics_lock` has no shared equivalent. `EEDatabase.h` declares
  `sDatabaseLock` static per translation unit. Add a typed first-user
  decision in the actual `EEGraphicObject::LoadMedia` owner before porting
  `patch_acquire`, with wait, failure, invalidation and wall completion tests.
  `patch_pick_listed` also remains unresolved. The picker already maintains
  a host set, so a second retail list cache needs independent justification.
* The other 18 omitted installers cover five weather/disease draws, two
  particle draws, splash, transforms, six wreck step/removal/crash calls
  and three ground/pick passes. Keep the copied producer, custom fill and
  during-step rendering disabled. They still need verified producer lifetime,
  world handoff, complete effect references and synchronized pick state.
  Other renderer and wall consumers must independently validate their
  material and vertex ranges before relying on borrowed DX7 storage.
* No full module link, game, screen or sound output, concurrent stress,
  performance, retail build or parity trial was run here. The combined
  strict gate, packaging and live validation remain with integration.
