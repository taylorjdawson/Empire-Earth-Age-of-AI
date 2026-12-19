# A2 simulation and state, fork issue 7

The paired engine change is `d0bed245` on `31e2e533`. The mod change is
`527151ff` on `432c2a15`. Use an engine build that includes those new
entries. The scoped arm64 run used the combined engine at `976a9e1`.

## What changed

* The engine adds 16 typed boundaries. The mod also binds three existing
  single-player transitions and chains the existing settlement builder.
  Selection messages run their original executors. Only an actual click can
  switch players. Both stale-order sites share a discard operation and both
  editions ask the same command-panel question. Other human checks stay
  unchanged. A gatherer's settlement check keeps the placement exclusion
  active while the existing C selection guard runs.
* Server and client local input use the host's original argument and result
  widths. Per-thread frames let nested input complete independently. An
  observer can forward once or consume the message. A consumed reference is
  released once. The single-player filter passes through network messages
  and multiplayer input. The diagnostic click sender refuses multiplayer.
* Herd updates read up to 32 members in order, ignore zero areas and break
  ties by first occurrence. The majority is set before the original update.
  Wall previews use native tile and layout vectors. The existing tick-end
  event runs the post-flush work, including the AI end step when configured.
  Editor work precedes the original background draw. AoC links retain the
  host height and use the neighbour's position. Diagonal suppression checks
  current adjacent tiles for live same-owner posts, so it can react sooner
  than the retail once-per-second grid. Effect restoration retains its
  game-time interval.
* Single-player transitions save changed nonempty names through game
  preferences. Blocked multiplayer entry posts a reference-counted notice
  for the UI loop. The allowed path passes through both event arguments
  and the original status. The AoC powers setting suppresses application
  and removes matching purchased upgrades in order at the end of the step.

## Offline checks

Run the first two commands at the paired engine root with its base commit
available for the mechanical comparison. Run the remainder in the mod tree
with `OPENEE64` pointing to the built paired engine and `PY` set to the
workspace Python interpreter.

```sh
"$PY" -IB tests/mods/simulation_state.py
"$PY" -IB tools/override_entry.py check
```

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/simulation_state.py --check-target
for check in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
for test in exit_credit map_persistence map_list; do
    "$PY" -IB "tests/$test.py" || exit 1
done
git diff --check
```

All passed. The engine test expands the default helpers and compares the
affected bodies against stock, including the two command panels and both
wall-link sites. The mod test runs C policies and production C++ adapter
bodies on synthetic objects under ASan and UBSan. It checks nested sends,
refusal, high-bit statuses, sequence wrap, stale selections, panel scope,
settlement chaining, powers gates and order, herd ties, wall vectors, link
masks and menu action lifetime. The arm64 pass matches override and next
symbols, checks the four generated selection executors and checks the scoped
callers in LLVM IR. Generation reported 6,402 names, 981 handwritten names
and 180 omitted installers across the tree. It still prints duplicate
plain-C name advisories. No generated files or gate changes are included.

## Integration and remaining work

The starting simulation inventory had 29 missing calls and 21 omitted
installer calls. The scoped changes account for 28 and 14 respectively,
including operations replaced by host events or typed APIs. The expected
remaining calls in this branch are `patch_reload_stores` and
`patch_reload_wait` in reload, `patch_aim` and `patch_missile_aim` in aim,
`patch_limit_steps` in population limits, `patch_map_scales` in map sizes,
`patch_order_marks_all` in group movement and `patch_resource_string` in
game strings. Check these against the combined inventory after integration.
Wall mesh index access through `polygons_get_indices` belongs to the
separate draw-record work.

AoC's private `EECivPowersManager::HasPower` still queries the purchased
list directly. A query before the first cleanup may see a power. Verify
this window with a typed expansion boundary before claiming full parity.
The inherited settlement guard compares counts and keeps at most 1,024
IDs. Live handovers, loaded games, wall rendering and menu persistence
still need game-backed checks. No complete build, game, LAN, profile or
save run was performed in this slice.
