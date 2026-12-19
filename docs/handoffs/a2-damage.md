# Native damage display

Issue #7, AI base `c9274230`, engine base `7ee247d5`.
Pair this change with engine `c3dc8e24c4f6868ed595b41261aefd89b5c9a879`
or its integrated equivalent.

## Binding

The engine adds one presentation entry in `EEGraphicObject.cpp`.
`EEGetDamageTagPoints(EEGraphicObject*, unsigned long, long)` returns a
borrowed `EETagPointList*`. Its arm64 symbol is
`_Z20EEGetDamageTagPointsP15EEGraphicObjectml` with LLVM type
`ptr (ptr, i64, i64)`. The AI definition and next reference are in
`api/engine_display.cpp`. Both damage steps use this entry for the current
animation and the off-map part-zero branch. Other effects and unit logic
still call the ordinary lookup.

The engine treats absent maps, missing models and invalid part indices as
no list. The last media release skips null maps and null lists. Each Step
reads the count immediately, using its existing one-effect fallback.
The loaded graphic owns the list throughout. No addresses are cached or
converted to integers.

With the guard installed, malformed parts or null inner maps stop before
the next handler and can produce one log warning per module load. Ordinary
absent kinds and valid media continue to the next handler. The native
installer uses its callback only for the warning. Retail retains its own
x86 hook. The two legacy calls `dmg_model_damage_points` and
`dmg_model_map_at` are confined to retail. They have no native container
or pointer-width equivalent in the C API.

## Checks

Run from the AI checkout with the paired source and the project Python.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB "$OPENEE64/tests/mods/damage_points.py"
"$PY" -IB tests/damage_display.py
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed. The engine check compiles the three complete translation units
to IR, verifies the presentation mark and two direct calls per Step, then
runs the extracted production bodies with synthetic media. The AI fixture
installs the native adapter into the rewritten engine slot in one test
executable. ASan and UBSan covered registration, forwarding, pointer
identity, high tag bits, invalid indices, a null inner map, notification
bounds, multipart units, AoC cloaking and finish, and media cleanup. The
adapter also compiled separately against the real engine graphics headers.

After integration, rebuild the paired host and regenerate bindings per
[the integration guide](a2-integration.md). Run
`"$PY" -IB tests/damage_display.py --check-target` and the strict check.
Expect one additional matched override, two fewer called missing bodies
and one fewer failed installer (`patch_damage_points`) from this patch.
These combined checks belong to integration and have not run here.

No full build, game, retail binary check, dynamic module load or LAN run
was performed. Verify visual damage scaling, cloak and reload with live
assets. The guard assumes normal engine media lifetime and intact map
storage. It cannot repair dangling objects or concurrent unloading.
