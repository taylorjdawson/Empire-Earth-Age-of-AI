# A2 transport checks for OpenEE64 #7

Local branch `codex/a2-transport` from AI `3196562597a44fb2e116d8d1e6b65935f9bcf810`.
Tested native filters in `d934601e` and subgroup corrections and extended fixtures in
`45bfa5c3` against the existing macOS arm64 engine
`7ee247d53f4ea62ec5ba29399f912d00447056f4`. Results cover this branch alone.

## Why these two methods

* Retail asks for a continent inside the idle unload. The native
  `EECPPersonnel::UnloadTransport` filter leaves an outpost ferry or an active
  landing's ship alone. It checks pointer and serial and excludes vanilla
  players from the landing check. Ordinary units go through the original
  method once, including its cargo and active goal checks, selection of air,
  sea or space destinations, random draws, action change and detachment.
* Of the eight unload constructor callers in `spec/game/goal.cs`, only the
  resource manager's crossing (index 2 in each edition) can be refused at
  construction. Native `EECPResourceManager::FerryGatherers` can decline
  before allocation. Check outpost first, then economic ownership, then
  active landing. Economic ownership alone allows idle unloading.
  `RequestFerry` already detached the ship. A refused crossing returns true
  like a failed original allocation, advancing the expansion timer. A false
  result would return the ship to combat. Other cases use the host method
  with the original worker vector, ship and resource.
* Both filters install under the existing landing setting. Retail retains
  its call sites. Native has no equivalent of the retail per-address trace
  for other constructor callers. Subgroup orders still go through
  `GiveGoal`. The existing `TransportIdle` retry checks the destination at
  queue time. The AI's own `unit_goal` calls `SetGoal`, starts the action and
  notifies the unit class. Retry uses `QueueGoal` instead.
* The attack spec and host source agree on sea transport update (AoC
  0x44e9bb), sea update (0x44f70e), air update (0x45019d) and air give
  (0x442220). Some retail update bodies shared addresses with space
  classes. The four landing entries in `names.tsv` now match their actual
  marked classes. The generated attack unit changed only in its includes.
  The working hand and generated overrides already targeted those classes.

## Reproduce offline

Select the built engine with `OPENEE64` and use the paired Python environment
on PATH. From the AI checkout run the following commands.

```sh
export OPENEE64_TARGET=macos-arm64
python -IB scripts/build/gen_openee64.py
python -IB tests/transport.py
python -IB tests/space_terrain.py
python -IB tests/treaty_income.py
for t in layers style spec_check settings_check; do
    python -IB "scripts/build/$t.py" || exit 1
done
python -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

Generation, the three sanitizer fixtures and four source checks passed.
The transport fixture uses the actual ferry body with synthetic units and
goals. It checks capacity, order and refusal, invalid destinations, reused
addresses, vanilla handling, idle delegation, detached retry decisions,
shore count and all 16 two-by-two space dock masks. It observes calls to the
idle original without simulating pathfinding. No game, LAN, retail build,
module load or host rebuild was attempted.

The last command correctly exited 1 on both the base and candidate. Both
compiled 55 IR units with zero ABI conflicts. Overrides and matching next
labels went from 109/109 to 111/111. Missing marked definitions went from
six to four. Direct zero-body calls went from 578 to 576 (retail
`unload_from_rm` and `unload_site`), failed installer calls from 186 to
184 (retail `patch_shore_to_unload` and `patch_unload_ctor`). The generated
retail fallbacks remain visible. Six unbound UI adapters and two manual
fallbacks remain. No gate exemptions were added.

Next verify the combined branch's `EEComplexUnit::SetGoal` and
`patch_goalset_read` handling when a goal set disappears during transport
orders. This branch also lacks `EECPUnitManager::Update`, `RTSMiniMap::Ping`
and `RTSUnit::FreeNode`. The retail diagnostic helper `unload_site_at` still
appears in the static call inventory. Keep the strict gate closed.
