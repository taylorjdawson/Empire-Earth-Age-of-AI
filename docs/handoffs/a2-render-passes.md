# A2 frame passes, picker and mesh ownership

Local #7 pair for macos-arm64. Engine `976a9e18` plus `eabe8e03` and
`0ae15bba`. AI `22c001be` plus `bbb06c28` and `08bf6382`. Final scoped AI
checks used the combined host checkout at `9bd6dc03` with both engine
commits integrated. Regenerate with a linked arm64 host including the 12
new presentation entries.

## Frame and effect ownership

* Only the three calls from `FillRenderLists` use the new terrain,
  rectangular and mouse-pick decisions. Editor selection, other terrain
  calls and the caller's release of the referenced mouse hit remain stock.
  Neither the world read lock nor picker lock moves. The guard still
  requires the unavailable copied producer before overlap can be selected.
* The picker owns its membership set. Both walks use `EEUnitPicker::Contains`.
  With draw-many enabled the outer walk reserves the empty host index
  between reset and insertion, under the picker lock. No second pointer
  cache survives a frame. The engine now checks capacity before forming
  a slot reference. The existing draw-count diagnostic uses a nonblocking
  picker lock to check membership and reports counts after dropping it.
* The five weather and disease passes, two particle draws and splash
  preserve native long results. Disease and virus use pass 5, the other
  six use pass 6. The disabled path calls next without a collector lock.
  With synthetic queue overlap the callbacks take the same recursive
  lock as queue construction. Temporary particle and splash values
  restore before unlocking, including exceptional returns.
* `GEModel::PrepareTransforms` chains to stock unless interpolation is
  requested. It copies frame values, accounts for held poses and loops,
  and uses the existing quaternion blend and engine matrix multiplication.
  No source matrices are overwritten. The copied producer, alternate fill,
  during-step and wall installation remain off.

## Acquisition and meshes

`EEGraphicObject::LoadMedia` owns counting and waiting. The first fast
path already increments a repeat user before constructing the maps.
`EEDatabase.h` defines a separate static lock per includer. Exporting a
second copy would protect nothing in the actual loader. A failed first
shadow load returns 9 with a counted user and clears the loading flag.
A subsequent acquisition may return 0 without loading again. A post-return
callback cannot infer first ownership or exclude waiters.

Retain the unresolved `graphics_lock` and `patch_acquire` entries. Before
enabling skirts, design a typed first-user operation in the loader after
successful assembly and before clearing `mIsLoading`. Loading a tower
there could wait on other media or itself. Obtain dependencies without
a load cycle and prove exclusive access to models shared by filename
across graphics objects. Verify the renderer and cached readers have
released old pointers. Keep the existing fast count and wait paths.

The two wall builders now check frame aliases against `mSharedFrames`,
LOD ownership, per-material indices and writable replacement storage.
The transfer follows `GEModel::~GEModel` ownership. Failure discards
the private allocations once and retains all old slots. Success swaps in
a matching alias pattern and deletes displaced arrays once. These
helpers require exclusive access and fresh rasterizer allocations.
The fixture tests ownership in isolation. It does not establish that a
live loader has that exclusivity.

## Reproduction

Use the workspace Python as `PY`, the paired engine source as `HOST`
and the linked combined host as `OPENEE64`. From the AI checkout run

```sh
export OPENEE64 OPENEE64_TARGET=macos-arm64
(cd "$HOST" && "$PY" -IB tests/mods/render_passes.py 976a9e18 &&
    "$PY" -IB tests/mods/picker_capacity.py 976a9e18 &&
    "$PY" -IB tests/mods/render_fill.py 31e2e53 &&
    "$PY" -IB tests/mods/render_walk.py)
"$PY" -IB scripts/build/gen_openee64.py
for t in render_passes render_fill wall_buffers render_walk draw_records render_maps camera_audio damage_display
do
    "$PY" -IB "tests/$t.py" || exit 1
done
"$PY" -IB tests/simulation_state.py --check-target
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed. Generation reported 6399 names, 1095 hand bindings and 152
omitted installers across the tree. The host checks reconstructed stock
frame calls and the picker guard move against the base, compiled the
marked owners and confirmed the eight vtables and four direct calls.
The picker production unit also compiled separately. The AI tests
checked the 12 override and next pairs, actual C policy and C++ dispatch
with ASan/UBSan, stock matrix arithmetic, picker reference counts,
index growth, simulated load interleavings, allocation rollback and
shared-frame destruction. Initial fixture failures exposed a missing vector
header and the retirement of the retail picker's entry reads. The final
fixture uses the real vector type and verifies locked entry inspection
through the draw-count diagnostic. Existing checks remain in force.

Of the previous draw-records direct calls, one missing helper remains
and omitted installers fell from 20 to 7. The 13 resolved names cover the
12 presentation calls and `patch_pick_listed`. The scoped IR assertions
in `render_passes.py` and `render_walk.py` identify these replacements.
No full strict or packaging run, actual threaded loader stress, game,
visual parity, sound, performance or LAN trial was performed.

The six remaining wreck calls besides acquisition are in
`EEPMAirplane::Step2` and `EEPMHelicopter::Step2` (placed splash and
unit death effect each), `EEUnit::Kill` (death effect) and
`EEPhysics::Tick` (effect manager update). The retail policy temporarily
borrows simulation matrices through that update. Prove lifetime and
restoration across effect removal and unit destruction before porting
those sites. Preserve the separate expansion airplane chain.
