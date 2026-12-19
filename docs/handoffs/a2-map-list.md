# Native random map registration

[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) on
`codex/a2-map-list`, AI base `7242c5786d64aaf659a7261651f79d94beae67f3`.

- Engine `affb0c04f2fb10722f4663ca4bc19026d6981b3d` adds a simulation
  mark to `EERandomMap::Initialize(const FSFileSpec&)`. The unchanged
  startup caller invokes it before setting game option defaults.
- AI `b52fe0c9656b664f40204f3abbd36ac0cebb0318` chains one directory
  load through `$next`. On success, the C callback appends the localized
  entry after the sorted script list. Every rebuild resets ownership.
  Empty or failed loads add nothing. A script named “Age of AI” in any
  letter case keeps its place and its own generator. Lobby and creation
  dispatch read both native names as `UWideString` via `wstring_text`.
- AI `962d379cadf54f2ee6bd060d31cf5547a79018b3` registers the native
  message class during startup even when the log cannot open. The host
  accepts registration only during module startup. A logless cold-start
  fixture failed before this change and passed afterward. Retail keeps
  its existing installation path.

`enabled=0` and `vanilla_compatible=1` leave both registrations out.
The expected inventory change is one additional matching override and
`$next` pair, one fewer failed installer (`patch_random_map_types_load`),
and no new missing bodies. `mapgen_install` registers the callback.
`hook_random_map_types_load` calls `random_map_types_load` and then
`mapgen_types_add`. The direct loader now uses the next handler instead
of calling the newly marked entry recursively.

## Reproduce

Use the [integration environment](a2-integration.md#reproduce) with a
built engine containing the new mark. Source-only trees lack the arm64
table required for generation. Run from this AI checkout.

```sh
export OPENEE64_TARGET=macos-arm64
(cd "$OPENEE64" && "$PY" -IB tools/override_entry.py check && "$PY" -IB tests/mods/map_list.py --check-target)
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/map_list.py --check-target
"$PY" -IB tests/simulation.py --check-target
"$PY" -IB tests/space_terrain.py
"$PY" -IB tests/transport.py
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

Source parity against engine `e8ed25ed` and mark coverage passed.
The coordinator's arm64 host first passed the new export and caller
check at `3117c0b3`. Paired generation, sanitizer fixtures, scoped IR
and project checks passed against `b06c037c641ee882d3ca85b284651a6ec21c3442`.
The AI fixture uses a synthetic script list, message registry and lobby
with the real C callbacks and C++ adapters. It verifies the stock prefix,
index stability, cold and late installation, repeated initialization,
conflicting names, load errors, creation dispatch and host option handling.
The marked engine returns zero. The integration fixture caught truncation
of a wider error returned by a chained handler. The C callback passes an
opaque, stack-local request and checks success. The native entry returns
the full status. The fixture covers errors with and without low bits set.

Combined strict inventory, linking, real script discovery, setup and
editor selection, generation from a shared seed and two-peer map parity
remain integration work. No game ran.
