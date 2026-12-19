# Simulation adapters and remaining host work

AI branch `codex/a2-simulation`, base `8b9f2ddfc7c91838667f65b62b6bdc2fdb490402`.
The engine was read-only. It started at `a15081308a142f1abcd308e1e9b656cc068763d8`
and reached `06aca7e7cab8dc91f6a7d1a2a1034fd5c398dbef` during the checks.
The intervening pane changes left the exercised engine methods unchanged.

- `710cb11acb580bab9895995824d366cad24e3f83` uses the shared engine
  `EEUGBuildRepair::Save`. It already writes an absent target as unsigned
  -1. The synthetic unit remains retail-only. The native condition and
  replacement hooks stay active. This removes calls to `build_goal_get_0x3c`,
  `build_goal_set_0x3c`, `build_goal_save` and the installer `patch_build_save`.
  The six new bodies are `map_types_add`, `setup_get_start_epoch`,
  `setup_get_variant`, `transform_orient`, `unit_set_yaw` and `unit_board`.
- `558f607822a663b211d05e3d66f9f4b4da6d257a` retains the C
  `building_level_ground` loop with typed `mesh_set_z`, `mesh_compute_normal`
  and `mesh_compute_shorelines`. A new helper `building_keeps_ground`
  compares the same four excluded IDs as both retail builds. The spec's
  camera marker matches the engine's volcano by ID. The actual camera
  object has a different ID. The map list now returns the vector element
  directly. `unit_type_get_no_slope_rule` and `unit_type_set_no_slope_rule`
  use `EEUnitClass::mBuildsOnElevation`, the placement flag in both games.
  The once-per-run Robotic Farm fix uses the existing `native_economy_aoc`
  active-mod check, since the native executable's build ID stays constant.

The expected change from the AI base is 15 fewer called placeholders and
one fewer called unavailable installer. No new marks or unresolved calls
are expected. Confirm the aggregate counts in integration.

## Reproduce

Use the [integration environment](a2-integration.md#reproduce) and a built arm64 engine.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/simulation.py --check-target
for t in transport space_terrain economy
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All passed. The generator reported the existing unbound pane adapter on
this AI base. The new ASan/UBSan fixture exercises the real host save,
cargo and orientation methods with synthetic dependencies. It covers
write failures, missing targets, cargo rejection and force, preservation
of position, map list ownership and registration once a list exists,
terrain edges, water, holes, exclusions, normal and shoreline update
order, and the expansion's slope rule. A fixture-only name shadowing bug
in the first registration test was fixed and retested. The target check
compiles three units to arm64 IR and verifies the affected calls and
definitions. No global inventory, link, game, save/reload or LAN trial ran.

## Remaining host work

- `game_asg_queue_pop` and `patch_asg_queue_pop` remain unresolved.
  `EECPAttackSubGroup::TakeRequestedUnits` and `EECPASGAir::TakeRequestedUnits`
  read the last unit, then call `EECPPersonnelRequest::PopSlot` before
  reading its sight or creating a member. The pop can release area group
  references and then the final reference, returning the unit to its pool.
  Neither loop nor the pop has a mark. A host helper needs to report
  whether a unit survives the pop, deciding after area release and before
  the final dereference. Both loops must skip a lost unit before reading
  it. Cover empty slots, last references, other owners and transported
  units. Testing validity alone would reject legitimate held units.
- `patch_random_map_types_load` remains unresolved. Native module startup
  precedes `EEInitializeGameObjects`, whose `EERandomMap::Initialize`
  clears, populates and sorts the list. An after-load simulation entry is
  needed there for `mapgen_types_add`. The marked `InitializeMapTypes`
  belongs to the default map generator, and `EEInitializePart1` is
  presentation-only. The list is simulation data per `EEModDataFiles.h`.
  Registration at startup alone cannot make the selection available.
- Adjacent AoC civilization powers still require an actual query path.
  The current `patch_civ_powers` only has an `ApplyUpgrade` override.
  `EECivPowersManager::HasPower` is in the expansion. Any future filtering
  should mutate `mCivilization.mPurchasedUpgrades` through a typed vector
  operation and retain element order. Exposing a retail pointer pair for
  `player_civ_attributes` cannot safely resize that vector.
