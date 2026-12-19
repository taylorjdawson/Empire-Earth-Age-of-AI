# Native render maps, opacity and placement for #7

AI base `7242c5786d64aaf659a7261651f79d94beae67f3`, engine
`e8ed25ed311cd0720500e5a4fe81b6bafb102d8b`. Apply these AI commits in order.

* `6f5df3e44277d4f1d223e769fb5afd555e2b375b` routes the collector, remembered
  units, trees and remains to typed lists. It also converts the six map
  counters in the diagnostic print.
* `6a2cbbf901664c8715aaf20d713b7c21b798e060` binds stock opacity, viewport,
  transforms, visibility inputs and the ambient analyzer.
* `8d32157852d1cc320f5356a941c9da4230d356d7` replaces copied physical-model
  bytes with a pose and a model borrow. It also checks tower part counts
  against available turret angles and bounds near-fade radius reads.

No engine change, marks, defaults or collector installation changes were
needed. The native custom walk still cannot be installed. No game ran.

## Ownership and caller evidence

`EERenderObject::FillRenderLists` clears the six lists and selects units
0/1 or shadows 0/1 by the opacity decision. The fills also insert into
units 2 and shadows 2 for ground shadows. `collect_maps.c` borrows those
named members of `EERenderLists::sInstance` through `render_maps.cpp`.
A caller-supplied list, including a mirror list, receives its own entries.
The native path never manufactures a base address for pointer arithmetic.

The native host already retains the vectors and stably sorts by texture
on first iteration. Its own frame and scene cleanup remains responsible
for clearing. Retail clear installers exist to recycle MSVC tree nodes
and remain retail-only. Native direct insertion is the default. Batch
mode appends from scratch in arrival order, preserving other producers.
Comparison mode independently sorts full-width keys and checks each
record and the total. Only the walk's scratch is freed by the mod.

`ro_units_opacity` invokes `EERenderObject::GetUnitOpacity`, retaining its
event and separate return decision. A rotting unit can fade without
switching lists. The optional copied walk uses the viewport inverse,
clipping distances and host constants. The matrix adapters stage the
16 floats in live `GETransformation` objects, including when input and
output alias. Point and vector application differ by translation.
The multiplication callback uses host composition order and bottom row.

`cp_obj` captures the location and identifies the physical model's slot.
The ordinary walk relies on the existing world read lock and copy freshness
check. During a step `uc_view_cu` resolves the current graphics slot, falls
back to frame zero for a shorter animation and skips a missing model.
Native view calls use the same `GEPhysicalModel::Intersects` as the host.
The world or graphics table must keep the model alive for the call.
`RenderBorrow` detaches it before destruction to avoid racing reference
increments and decrements with the simulation. The retail remembered-unit
scratch constructor moved into the view test and still runs before use.

## Reproduction and evidence

Set `OPENEE64` to a paired engine with arm64 build metadata, and `PY` to
the project Python. From the AI root run

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
for t in render_maps draw_records camera_audio damage_display; do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed with the shared host at
`7ee717cf400790379cf1dce95612cdbe3c537742` after it advanced. Regenerated
and repeated render_maps and draw_records using the original e8ed25ed
sources, headers and tools with read-only shared build metadata. No full
host build. Generation reported 6,406 names, 797 by hand, 219 installers
left out. Existing generator warnings about hand implementations remained.

The fixture checks pre-optimization arm64 IR for ageofai.c, render_maps.cpp
and engine_display.cpp. No ABI conflicts or unknown non-runtime C++ calls
in that subset. ASan and UBSan passed with actual host lists, collector
map logic, matrix methods, base GetUnitOpacity, placement destructor,
GetViewSphere and the overlapping walk decision. Cases include reuse,
equal low pointer bits, null textures, scratch growth failure, unexpected
entries, hidden units, cloak, observer, rot, near fade, event changes,
aliasing, missing graphics slots and borrowed reference lifetime.
Synthetic owners and a synthetic viewport boundary surround those methods.
This does not establish real frustum, AoC override, concurrent lifetime,
retail binary parity or frame output.

## Expected integration delta

Intersecting direct C IR call names with generated missing and left-out
markers on the two revisions gave **460 to 425** called placeholder bodies
and **168 to 166** called failed installers. No newly called missing names.
This is a scoped estimate for integration, not a full strict check.
The removed targets were

```text
engine_display_ambient_sounds_at engine_display_sort_maps_at game_delete
opacity_consts_now opacity_view_inverse opacity_viewport physical_model_frame
physical_model_lend_model physical_model_model physical_model_new
physical_model_set_frame physical_model_set_scale physical_model_size
player_stance_to ro_units_opacity sort_map_clear sort_map_clear_trees
sort_map_insert transform_apply transform_apply_vector transform_assign
transform_identity transform_mul_export transform_scale transform_set_position
tree_has_ambient tree_shift unit_dead unit_graphics unit_holds_food unit_moved
unit_rotting units_view_call viewport_far viewport_near
patch_units_maps_clear patch_units_trees_clear
```

The eight new private callees are `native_render_map`, `native_insert_unit`,
`native_insert_tree`, `native_render_size`, `native_render_matches`,
`native_copy_pose`, `native_turret_count` and `native_model_visible`.
The fixture checks their definitions. The other resolved names use the
existing C interface.

## Remaining work

1. Supply a real typed host walk boundary for `units_walk_of` and the
   picker lock. The present code expects retail stack locals and a
   patched instruction. Main pool slots, unsigned-long counters and
   `EERenderFrameInfo` must remain host-owned. Replace the dry byte copies
   with live typed records before binding the object and doppelganger fills.
2. Replace the remaining part-vector consumers and orbital/wheel capture
   together. Some paths still carry model pointers in 32-bit words or read
   retail offsets. Neither the bounded turret count nor the matrix adapters
   make those paths safe. The diagnostic print also still hashes retail
   record bytes outside the new map counts.
3. The host sway clock is translation-unit local. A future typed accessor
   or host fill is needed for `tree_consts_now`. The matrix callback alone
   does not install `patch_prepare_transforms`. Keep the custom walk and
   overlap modes off pending the combined strict check and lifetime tests.
