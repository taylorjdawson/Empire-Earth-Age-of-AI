# A2 neutral diplomacy and simulation, fork issue 7

AI commits `d33f5296` and `ffd032d4` build on `22c001be`. The engine
branch starts at `976a9e18` and ends at `d4595e3`. Use its full history
for the matching entries and tests. The engine commits are `75b7a00`
for typed entries, `d303f4f` for the synchronized marker cap, `ebdf7bc`
for the lobby display, `0cd2e15` for comparisons scoped to the two lobby
consumers and `d4595e3` for path sectors on wider maps. The final AI
generation and scoped arm64 checks used the combined host at `b155781`.

## Call paths

* Neutral diplomacy uses the existing C policy and nine typed entries.
  The original team vector and gate object stay in C++. A scoped view
  restores the stance table after team rebuilding, team refitting, gate
  scans and healing work. Passability checks the gate owner's stance
  toward the mover. Heal search checks the patient's stance toward the
  healer. The C policy refuses flips outside the simulation thread and
  changes the table only at the outermost nesting level. Mutual sight
  queries check both directions without flipping the table.
* Both editions call the same marked reload timer at two attack goals and
  two firing sites. A matching edition or the game setting follows the
  existing chain. Fixed reload in AoC stores the full duration without a
  draw. Forced AoC reload in the base game uses the retail mod's float
  range, single physics draw and truncation. Stock AoC retains its table
  values and engine rounding. The new shot and homing-missile boundaries
  leave unrelated drop-location calculations alone. Nested callbacks
  restore the outer continuation and copy coordinates by value.
* The native unit-limit list uses the host's `unit_limit_step` event.
  Both lobby displays use the preceding entry when a saved limit falls
  between modded steps. Exact option lookup and the stored value remain
  unchanged. The `command_marker` event controls per-unit filtering and
  the unload cap is lifted only after registration succeeds. The host
  classifies both as simulation decisions because every peer creates the
  effects.
* The mod registers square sizes of 300, 400 and 500 through
  `mAddMapSize`. The host assigns indices, handles saved options, editor
  and lobby lists, and selects Gigantic scripts. With extended sizes
  active, the path-sector decision passes a side of 220 for wider maps.
  This selects 21-tile sectors and region size 18. The unmodified host
  uses seven-tile sectors and region size 14 above 220. The existing
  C generator scales script values. A real temporary `EEGameOptions`
  answers the editor's dimension query. Keep `Strings/0409.txt` in the
  module, as the native build's data copy does. The text override resolves
  each registered key through `mFindString` at use time, so reassigned IDs
  after script reload work. Unrelated strings and missing translations
  follow the host chain. Native cliff rows already use localized labels.

## Offline evidence

Run these in the engine checkout with the base revision available.

```sh
"$PY" -IB tests/mods/neutral_state.py
"$PY" -IB tools/override_entry.py check
git diff --check 976a9e18..HEAD
```

Then run these from the AI tree with `OPENEE64` pointing to the built
paired host and `PY` set to the workspace Python interpreter.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/neutral_state.py --check-target
"$PY" -IB tests/simulation_state.py --check-target
for check in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
for test in diplomacy combat map_list map_persistence; do
    "$PY" -IB "tests/$test.py" || exit 1
done
git diff --check 22c001be..HEAD
```

All passed. Host comparisons check both editions' shot and reload bodies
and the shared boundaries against stock. The lobby test exercises exact
fallback, custom steps, endpoints, missing choices and out-of-range
values. ASan and UBSan fixtures combine the production C policies and
native adapter bodies with synthetic state, including one-way and mutual
neutrality, nested gate and team checks, war attribution and proposals,
wide timers, rejected registration, map index ordering and text reload.
The C limit callback ran against the host's list and display functions at
each offered value and in each gap. The sector fixture ran the host's
size-class branches with and without the mod's extended sizes.
The scoped compiler pass checks 15 override chains, C signatures,
external C++ symbols and caller changes. Generation reported 6,398
generated names, 1,101 hand definitions and 147 omitted installers
across this branch, with the existing plain-C name advisories.

The prior inventory's three missing calls were `heal_goal_work`,
`player_allied_both` and `patch_reload_stores`. Its 15 omitted installers
were the eight neutral installers and the seven for aim, missile aim,
limit steps, map scales, order markers, reload wait and resource text.
The scoped pass accounts for all 18 through typed continuations, host
events and registrations. The combined strict inventory belongs to the
coordinator.

## Remaining evidence

No full build, game, profile, save, network or LAN run here. Confirm the
runtime override order with AoC active, including the four reload sites
and their random draw counts. Check editor and lobby labels after a
language change, old off-step saves, larger maps and repeated games with
identical peers. The temporary neutral stance view still relies on the
existing simulation thread and lock discipline. The fixture changes the
thread identity deterministically and does not exercise concurrent game
threads. Map registration stops on a host refusal and logs the accepted
prefix. No rollback API is used.
