# Carrier arrivals and unload diagnostics for OpenEE64 #7

AI `codex/a2-carriers` at `bb26510ceb0158158870ddcefe39c3d1d351a2c8` from
`bf16aced64ba232ec0e208f15e37e97c0ef56da6`. Tested with the existing macOS
arm64 engine `7ee247d53f4ea62ec5ba29399f912d00447056f4`.

## Decisions

The retail computer player's goal completion hook temporarily clears the
held flag for a fleet carrier. In this engine `EEComputerPlayer::UnitGoalDone`
has no override entry. Its only call in both editions is the idle case of
`EEUnitClass::ActionChanged`. Naval and space buildings go through
`EEUCBuilding::ActionChanged` and `HandleActionChanged` to that marked method.
The new `patch_carrier_idle` installer registers the shared carrier predicate.
The override calls the next action handler once, keeping expansion behavior
and the original goal completion, transport, citizen and group work.

Only a held computer-owned carrier with at most one goal, the carrier
setting active and no vanilla or landing exclusion gets the temporary
change. With another order queued, the host already skips handback. The
native change lasts through the whole idle handler. The retail hook covers
only the player's call. Check reentrant goal cleanup and expansion load
order in a later integrated run. If another handler must see the held flag
during cleanup, the engine needs a narrower mark on `UnitGoalDone`.

`unload_site_at` only formats retail constructor addresses. The native
implementation records actual subgroup and `TransportIdle` retry dispatches
before the goal can be refused or deleted. These are dispatch labels.
They cannot identify every retail constructor site or observe an order
discarded before dispatch. The retail address diagnostic remains intact.

## Offline reproduction

Use the paired Python and built engine with `PY` and `OPENEE64` set.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
for t in carriers transport override_audit override_callers space_terrain
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

Generation, all five fixtures and four source checks passed. The carrier
fixture compares the retail wrapper with the native override using both
editions' idle tails, real host goal completion and synthetic managers.
The transport fixture checks labels, disabled logging, non-unload exclusion
and three refused retries alongside the existing behavior checks.

The strict command exited 1 before link on both revisions. Across 55 IR
units, matching overrides and next labels increased from 117/117 to
118/118 with zero ABI conflicts. Called zero bodies decreased from 560 to
558 (`ee_computer_player_goal_done`, `unload_site_at`). Called failed
installers decreased from 180 to 179 (`patch_cp_goal_done`). No new gaps.
The generated retail fallbacks still exist. `ui_control_vtable_copy` remains
unbound. The coordinator owns the combined control update. No host rebuild,
game, retail binary, module load or LAN test was attempted.
