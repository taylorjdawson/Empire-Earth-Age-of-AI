# Visible render walk and collector copies for #7

## Integration order

* Engine `7ee717cf` plus `a172b5b4cc53f4f8d740362aa9909a6bcfd30b63`.
  Rebuild the host and its entry manifest before AI generation.
* AI `93115941` plus `0aeb6aee0f8d29b4abad7ecd865a7e9a73cefbb0` and
  `e49b9c097badcd09406eba93c072ba3cea436473`, in order. Merge the one
  `patch_visible_walk` row in marks.tsv and `visible_walk` in next.tsv.
* Focused AI verification used the shared macOS arm64 build with the
  presentation entry integrated at `e534608a`. The checkout advanced to
  `9f2700f0` before final regeneration and tests.

## Host and mod behavior

`FillRenderLists` acquires the picker lock, resets the picker, calls
`EERenderObject::WalkVisibleTiles(EEVisibleWalk&)`, fills shadow casters,
leaves the lock and fills ghosts. The new presentation entry has one
caller and signature `void (ptr, ptr)`. The host owns both sets, the
picked reference, frame, fighting denominator and lock. The extracted
stock traversal matches the previous source after dedenting.

With no hook, disabled collection, nested collection or a conflicting
mode, the override calls the host next entry once. On the existing
`picture collect own` route, where that control is available, only the
synchronous live traversal is installed. It visits used tiles and linked
parts in order, delegates admission and opacity to the host, calls
`FillUnit` through the existing hook chain and uses host object and
memory fills. The host updates its pools and releases media as before.
The frame copy lives only for this call. No retained tile pointer, second
picker reset, growth or unlock is needed. `picture collect game` restores
delegation. The fixture drives the gate directly and does not establish
availability of the control pipe.

The separate C copied walk remains uninstalled. Its adapters now take
typed frame values, use checked pool indices, carry the clock and keep
host unsigned-long counters separate from the C counters. Only the
fighting sum and counts are committed back by the projection. Native
copying uses tile sight methods, memory indices, cargo accessors and
the first matching morale effect. Orbital and wheel angles and model
borrows are stored separately from the 32-bit word arena. A changed
corpse graphic invalidates held parts. The diagnostic digest covers
opacity, health bars and turns without labels, addresses or layout bytes.
The legacy installation flag stays clear. No smoothing, overlap, private
tree rendering, ghost override or dry byte comparison was enabled.

## Reproduction

Use the workspace virtual environment for `PY`. Run the first command
from the paired engine checkout and the rest from the AI checkout with
`OPENEE64` pointing to the built integration host.

```sh
"$PY" -IB tests/mods/render_walk.py 7ee717cf
```

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
for t in render_walk draw_records render_maps camera_audio damage_display
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
git diff 93115941 --check
```

All passed. The engine test compiled just the marked owner. The AI test
compiled the production C and both C++ units to arm64 IR. ASan and UBSan
fixtures compared the actual stock loop and six stock part vectors with
the mod, using host list types and synthetic tile, picker, model and fill
implementations. Cases included duplicate parts and memories, wrong
player, foundation, free camera, hidden tiles, exhaustion, nested
fallback, mode refusal, full-width handles and counters, failed copies,
slot reuse and a changed diagnostic digest.

## Expected integration delta

For each AI revision after generation, intersect the direct call names
from `openee64_check.inspect_ir` for `ageofai.c` and `api/hooks_render.cpp`
(as compiled by tests/draw_records.py) with the generated missing.h
markers and left_out.cpp installer definitions. The scoped result was
374 to 345 called missing names and 155 to 155 called omitted installers,
with no additions. The 29 removed calls include retail operations
superseded by typed traversal or host ownership. They are not 29 new
general-purpose wrappers.

```
doppelganger_set_find
doppelganger_set_insert
draw_count_at
draw_record_list_a_4_at
draw_record_list_a_c_at
draw_record_list_b_4_at
draw_record_list_b_c_at
draw_record_part_models_at
draw_record_part_values_at
draw_records
draw_small_count_at
draw_small_records
engine_display_picker_lock_at
engine_display_units_walk_at
engine_display_units_walk_end_at
game_cos_fpu
pick_list_grow
ro_units_drawn
ro_units_fill_doppelganger
ro_units_fill_doppelganger_object
ro_units_fill_object
tile_get_doppelgangers
tile_get_doppelgangers_end
tile_has_tree
tree_consts_now
unit_get_goals_end
unit_get_goals_first
units_walk_of
vector_resize
```

## Remaining work

* The original host passes a one-past slot at full capacity to
  `FillDoppelgangerObject`. It writes `mLocation` before checking
  `ioCount < inMaximum`. The live mod checks capacity first. The stock
  extraction intentionally preserves default behavior. The full-pool
  fixture checks the outer loop with guarded synthetic fills. Integrated
  host [31e2e53](https://github.com/taylorjdawson/OpenEE64/commit/31e2e5335192d37a7c8eb4b7253018d4d0cf4d8f)
  now checks capacity before any write. Run `"$PY" -IB tests/mods/shadow_capacity.py`
  in the host checkout to compare with the preceding implementation.
* Resolve `gate_class_of`, `group_contains`, `marker_place`, `map_tile_lit`,
  `fill_consts_now`, picker insertion and selection/hover ownership before
  connecting the copied walk. Verify its wall post-fill, media release,
  model lifetime, shadow and ghost handling on real frames. Its dry retail
  comparisons and overlapping simulation copies cannot be used as gates.
* The scoped checks do not establish whole-module linking, host loading,
  image parity, timing, game compatibility or LAN. No game or full build
  was run. Next run the combined strict check and test host dispatch with
  the other overrides before considering any additional modes.
