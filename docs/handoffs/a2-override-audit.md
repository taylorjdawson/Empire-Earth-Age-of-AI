# Four native override chains for OpenEE64 #7

AI base `3196562597a44fb2e116d8d1e6b65935f9bcf810`, implementation
`587b752486c5b607716f0774f9d99c713250b6ab`, tested through
`779b7d8ce8efaac4f868b0fc00072279722d9324`. Engine and existing macOS
arm64 game build at `7ee247d53f4ea62ec5ba29399f912d00447056f4`.
The strict pre-link check still exits 1. No host rebuild, link, install or game run.

## Reproduce offline

Set `OPENEE64` to the matching built engine checkout, including its game
object directory with entry IR. Set `PY` to the project's Python interpreter.
Run from the AI root. Keep generated files private.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/override_callers.py
"$PY" -IB tests/override_audit.py
"$PY" -IB tests/space_terrain.py
"$PY" -IB tests/treaty_income.py
for t in layers style spec_check settings_check; do
    "$PY" -IB scripts/build/"$t".py || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

Generation, the four fixtures and four repository checks passed. The two
new tests check direct calls in actual C and host entry IR, then exercise
the native adapters, C citizen hook and host queue, unlink and free methods
on synthetic objects under ASan and UBSan. Damage, AI update, class actions,
other mod layers and the minimap are stand-ins. The tests check nested and
disabled paths, argument widths, absent state, queue and link effects,
thread isolation and rejection of conflicting registrations. Retail x86
thunks identify registration requests only. Native code never executes them.

| Strict check | Paired base per engine PAIRING.md | Tested AI branch |
|---|---:|---:|
| IR units | 55 | 55 |
| Matched overrides and matching $next labels | 109/109 | 114/114 |
| ABI conflicts | 0 | 0 |
| Missing marked targets | 6 | 2 |
| Unbound UI adapters | 6 | 6 |
| Called zero bodies | 578 | 576 |
| Called failed installers | 186 | 183 |
| Called manual fallbacks | 2 | 2 |

Four missing definitions plus one additional marked dependency account
for the five new pairs. One generated hook became a scoped hand override.
No checker or shared test changes. The two remaining missing definitions
are `EECPPersonnel::UnloadTransport` and `EECPResourceManager::FerryGatherers`.
The two manual fallbacks are `ag_launch` and `patch_formation_slots`.

## Chain evidence

The compiled C entry `install` calls each owner below. Host source references
are relative to the pinned engine's `src` directory.

* **Citizen demand.** `cz_install` in `dll/ai/citizens.c` registers
  `hook_cit_wanted` through `patch_citizens_wanted`. The spec marks a single
  call in `spec/game/ai_managers.cs:424`. In `Empire Earth/AI Thread`,
  `EECPCivilizationManager.cpp:1261,1269` first asks for opening costs and
  then calls the unit manager's Update. Its body in `EECPUnitManager.cpp:1047`
  requests wanted citizens minus workers. The hook applies only in that
  manager's active Update. It calls through once, keeps the original for
  vanilla or absent players and returns the current worker count otherwise.
  Direct AI queries such as `cz_targets` and `army_plan_tick` still take the
  original via `unit_mgr_citizens_wanted`. Nested updates restore the prior manager.
* **Goals.** `landing_install` in `dll/ai/landing.c` counts two Evaluate sites
  through `patch_goalset_ask` before registering `patch_goalset_read`. The
  latter owns SetGoal. `unit_goal`, `econ_fields` and `bd_send` call
  `unit_assign_goal` in `openee64/api/unit.cpp`. The host entry IR contains
  116 direct calls or invokes of this SetGoal in 22 units, including four
  in `EECPResourceManager::FerryGatherers` (lines 1361–1374). In
  `Empire Earth/Units/EEComplexUnit.cpp:3702` only keeping a nonempty valid
  queue reads the current command. If missing, start Idle first. If
  `StartAction` still finds no action (see `EEUnitClass.cpp:3029`), this
  adapter deliberately asks the engine to replace the old goal and take
  the new one. That exceptional policy needs gameplay review.
* **Tile links.** `attack_install` in `dll/ai/attack.c` counts two retail
  deletion sites through `patch_unit_node_free` and one independent
  `patch_unit_release` guard on LastDereference. EEComplexUnit destruction
  and last release call its FreeNode, then EEUnit::FreeNode, which directly
  calls RTSUnit::FreeNode. EEUnit also uses FreeNode on destruction and
  last release. Linked nodes go through RTSUnit::Unlink before one call
  to the next layer for deletion, clearing and the freed flag. See
  `RTS Engine/Units/RTSUnit.cpp:61,208`. The standalone RTSUnit destructor
  directly deletes its node and is outside this hook. Native unlinking
  omits the retail diagnostic log counter.
* **Own-hit alerts.** `aim_install` in `dll/engine/aim.c` registers
  `patch_attack_alert`. Ping takes a point alone. Both the classic body
  (`Empire Earth/Units/EEUnit.cpp:824`) and the expansion body
  (`Art of Conquest/Empire Earth/Units/EEUnit.cpp:182`) call it inside
  TakeHit. The host object references Ping, and the AoC module defines
  TakeHit and imports Ping. The extra TakeHit row captures the attacking
  player for the synchronous call, scopes it per thread and restores it
  after nested hits. Damage always chains once. Only the local player's
  own alert is suppressed. Other calls pass through. Verify the AI layer
  wraps AoC's TakeHit during activation. If another layer consumes damage
  above this one, its alerts lack that context.

The caller test preserves separate land and ship installer rows and calls
for Accelerate and TurnToward. This guards against collapsing installers
by target name. It does not measure movement behavior. The next steps are
to integrate transport work and rerun the unchanged strict check. After
the binding gaps close, verify activation order and actual game behavior
before drawing conclusions about save/reload or paired LAN.
