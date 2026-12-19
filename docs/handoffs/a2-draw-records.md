# Draw records on arm64, OpenEE64 #7

AI base `8b9f2ddfc7c91838667f65b62b6bdc2fdb490402` on `codex/a2-draw-records`.
Apply `859eba1dd80db9a2c6625410386a2a281abf5b18` followed by
`d0157accf98f77557906a4a747d52edf2ced5b07`. No host edits or new marks.

## Ownership and lifetime

* `EERenderObject.cpp` fills host-owned `EERenderUnit` and `EERenderShadow`.
  `EERenderLists.h` grows their pools independently between frames. The C
  room getters report constructed slots, the count getters report usage,
  and values above the C range saturate. Borrowed opacity addresses and
  selected pointers expire at growth. Only the host clears its selected lists.
* `uc_bars` fills a real float vector, keeping own health first and using the
  copied cargo fractions only when friendly. Reuse shrinks the vector and
  rebuilding after a clear starts with the owner's bar. The typed fields
  include both colours, tree position, material colour and the waypoint
  model tint rule from `EEROUnits.cpp`. Path points use the unit class type.
* Animation slots use the two arrays in `EEGraphicObject.h`. Boxes use the
  per-frame allocation in `GEModel.cpp`. Invalid indices return null.
  Texture identity survives sorting and collection at pointer width.
  `graphics_acquire` and `graphics_release` now dispatch virtual media calls,
  so their retail vtable logic no longer belongs in native `keep.txt`.
* The private tree list holds one media reference per distinct graphic until
  `tl_clear`. Its C++ array survives walks, slots reset by assignment and scene
  release frees the allocation after returning media. The chunk cache records
  drawn fields without sway. Retail still compares the original bytes with
  sway reset. The custom tree renderer remains Windows-only.

## Reproduce offline

Select the prebuilt host with `OPENEE64` and set `PY` to the project Python.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/draw_records.py
for t in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

The read-only host started at `a15081308a142f1abcd308e1e9b656cc068763d8`
and moved to `06aca7e7cab8dc91f6a7d1a2a1034fd5c398dbef` during the work.
Generation and all five checks passed at the latter revision. I repeated
the fixture with the original revision's archived headers and tools against
the available build. The draw declarations were unchanged. No host rebuild.

The test checks pre-optimization IR for `ageofai.c` and `hooks_render.cpp`
together. No ABI conflicts or unexported non-runtime C++ dependencies in
that pair. ASan and UBSan passed on the actual pool and record declarations,
generated tree getters, adapter bodies and selected C callers. The fixture
substitutes resource owners, unrelated transformation/string members and
drawing sinks. It checks stable ordering of equal keys and distinct high
bits, reuse after clear, scene storage disposal, virtual media counts and
cache invalidation. A C control compares the retail snapshot with the old
copy and generated sway setter. No live graphics, game, LAN, full module
link or global inventory was run here.

Against the base, the C IR called 22 fewer distinct generated zero bodies,
with no added missing calls. This is the intersection of direct call names
with the generated missing markers, before optimization, using the same
scan as `openee64_check.inspect_ir`. The removed calls were

```text
dmg_model_get_shadow_key draw_count draw_record_hp_bars_at draw_record_opacity
draw_room draw_small_count draw_small_record_opacity draw_small_room drawn_room
drawn_small_room engine_display_bar_records_at engine_display_tree_bar_records_at
graphics_anim_key graphics_anim_model graphics_anim_texture model_box producing_none
show_hidden_mode type_is_path_point vector_clear vector_push vector_push_small
```

New private calls are `native_draw_bars`, `native_clear_draw_bars`,
`native_select_unit_record`, `native_select_tree_record`, `native_shadow_key`,
`native_tree_list`, `native_tree_at` and `native_tree_delete`. The fixture
checks their definitions together with both media calls. Windows-only
bindings and dormant code do not count toward the measured reduction.

## Next blockers

1. Convert the main walk to acquire and advance typed slots on the host
   render thread. `draw_count_at` and `draw_small_count_at` request 32-bit
   pointers to wider host counters. `draw_records` and `draw_small_records`
   still have callers stepping by retail byte sizes. Convert the dry
   comparisons and `collect_print` to semantic snapshots at the same time.
2. `collect_maps.c` walks retail tree nodes. The host uses a stable sorted
   vector per `EERenderList`. Replace map selection by byte offsets and
   insert/clear with named list operations before enabling the walk.
3. `uc_fill` and its copy producer still carry part model pointers in 32-bit
   words. Move turret, orbital and wheel pairs together to typed storage.
   `uc_fill_ghosts` also needs a live `EERenderUnitRecord`, typed tile and
   grid access and balanced media ownership in both dry and committed modes.
   Returning host vectors through the remaining retail accessors is unsafe.
