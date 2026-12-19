# A2 economy and intelligence for OpenEE64 #7

Tested AI `997b3eeb605702bbbf00839f0d977c1703c9d9e4` from
`bf16aced64ba232ec0e208f15e37e97c0ef56da6` against the existing engine
`7ee247d53f4ea62ec5ba29399f912d00447056f4` build. The [integration
checkpoint](a2-integration.md) describes the paired setup. Use the built
game's entry IR and set `PY` and `OPENEE64` as there.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
for t in economy override_audit treaty_income; do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

Generation, three offline fixtures and four repository checks passed.
The strict command **exits 1**. Across 55 IR units the matched overrides
and next labels rose from 117/117 to 118/118, with zero ABI conflicts or
missing marked targets. Called zero bodies fell from 560 to 558 and called
failed installers from 180 to 178. The remaining UI adapter is
`ui_control_vtable_copy`. No host rebuild, module link, installation or game run.

## Verified chains

- In the compiled C, `install` calls `econ_install`. It registers the budget
  hook and separately sets a real native town's ID with `town_set_id`, then
  installs `patch_train_town`. The host has four StartProduction calls in
  EECPUnitManager::Update and one in EECPCivilizationManager. Only the
  selection at EECPUnitManager.cpp:864 is relevant. FindNearestTown has
  no override slot and UnitLost calls it twice too. `unit_town` calls it
  normally. Ordinary production keeps its next layer.
- `train_at` checks capacity and temporarily sets the private town ID.
  After budget and substitution, `unit_mgr_train` selects built producers
  for that ID only. These orders bypass lower StartProduction overrides.
  The adapter mirrors the pinned engine's maker order, AoC cargo check,
  USort, QueueResearch and waiting counters. It declines an empty selection
  instead of training elsewhere. The existing `train_call` still reconciles
  payments afterward. Verify actual queue/payment effects and mod ordering
  in play. The ASan/UBSan fixture uses synthetic producers and a budget
  stand-in with the real C pin, callback, native adapter and host sort.
- Autotest `tech_log` enables `patch_tech_grant` only for classic. Native
  startup fixes the retail build column at zero, so check the active
  `unearthed.aoc` mod for both expansion decisions. The generated override
  targets EETechTreeNode::ResearchNode() at EETechTreeNode.cpp:521. The
  unit overload and epoch slots stay separate. ResearchAll and ResearchKind
  use that no-argument slot. The callback checks the flag before and after
  one next call. It reports a transition without stack reads or caller
  addresses. A transition alone cannot establish payment. Direct
  `cmd_lineup` calls to `tech_grant` take the original path. Synthetic
  results 9, 0 and 2 produced one log entry.

## Remaining engine dependency

`intel_install` requests `patch_intel_file_hp` when honest vision is on.
It still reports failure. In EECPIntelligence.cpp:185–249 the unmarked
player-file Update resets and seeds bounds, then reads hit points inline.
Combat forces updates, defense requests armies, and the unit selector and
UpdateFile also call this code. Wrapping one caller misses the others.

Add an engine filter at line 198 after saving the next link and before
AddUnitClass. Pass the observing computer player, file, unit and original
alive flag on **every** iteration, including a dead head. Preserve the
existing force and 30-second timer checks. The C policy resets bounds at
the head and seeds them from the first counted unit. The fixture exercises
hidden, dead, visible, remembered, allied and disabled cases in isolation.
The native host still aggregates unseen units. Keep this gap open until a
paired engine test verifies counts, bounds, armies and refresh timing.
