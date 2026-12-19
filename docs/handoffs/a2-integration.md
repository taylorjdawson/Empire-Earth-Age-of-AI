# Native AI integration for Apple silicon

[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Exact pair and host setup](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)

This checkpoint combines the four branches based on AI `c9274230` with
engine `a15081308a142f1abcd308e1e9b656cc068763d8`. The module cannot link
yet. The pinned classic build remains separate.

## Reproduce

Use the paired guide to prepare the existing arm64 engine build, Python
environment, historical reader and comparison inventory. Keep the engine
object directory with its entry IR. From this AI checkout run the following.

```sh
export OPENEE64_TARGET=macos-arm64
for t in gather_credit exit_credit escape_sort
do
    "$PY" -IB "$OPENEE64/tests/mods/$t.py" --check-target || exit 1
done
"$PY" -IB "$OPENEE64/tests/mods/ai_entries.py"
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/test_openee64.py -v
for t in visibility range_sort damage_display
do
    "$PY" -IB "tests/$t.py" --check-target || exit 1
done
"$PY" -IB tests/exit_credit.py --generated
for t in carriers combat diplomacy economy target_search \
         population_timer hero_goals override_callers attack_group formation_slots \
         override_audit transport ui_adapters space_terrain treaty_income
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

The host accounting and export checks, ten binding tests without skips,
nineteen offline fixtures and four repository checks passed. The last command
exited 1 before link. A compiler error or a missing control is a different failure.

| arm64 check | Previous | Combined |
| --- | ---: | ---: |
| Matching override references | 122/122 | 127/127 |
| ABI conflicts | 0 | 0 |
| Marked targets without a definition | 0 | 0 |
| Unbound UI adapters | 1 | 1 |
| Called functions with generated placeholder bodies | 547 | 544 |
| Called installers that report failure | 174 | 170 |

The historical reader groups both ResearchNode overloads together and flags
the name as ambiguous. The control checks the exact symbols, requires the
no-argument method and excludes the unit-taking slot. The generator also
has a synthetic Windows overload check. No Windows build ran.

The historical reader identifies two manual fallbacks by name even after
implementation. The production check now inspects the actual call paths
for attack task validation and creation, both formation guards, registration
and goal tracking. A negative test removes each connection in turn.
The compiled source spans 55 translation units. Direct calls include test
and optional code and do not measure what runs during a match.

## Seven direct AI calls

The paired build preserves the previous 517 host entries and 410 native
AoC overrides. Five new engine entries support four groups of changes.
The control checks the actual installers, definitions and next labels,
and fails if either class of direct AI gap returns.

| Area | Previous calls | Paired result |
| --- | --- | --- |
| [Visibility](a2-visibility.md) | `patch_intel_file_hp` | Filter counts and bounds by the observer's sight and memory. A hidden or dead list head cannot seed the bounds. Remembered units still contribute current positions and stats. |
| [Diplomacy](a2-exit-credit.md) | `patch_exit_confirm`, `patch_kill_stat` | Run after confirmation, respect session guards and observe the credited player and victim once per event in both editions. |
| [Escape order](a2-range.md) | `patch_range_sort` | Cache one float heading and retain input order on ties, tested through 4,097 units. |
| [Damage display](a2-damage.md) | `dmg_model_damage_points`, `dmg_model_map_at`, `patch_damage_points` | Replace the two raw map accesses with one typed hook. Check missing media and preserve the borrowed list lifetime. |

The first large-range sort introduced two additional allocation symbols
during the comparison. The integrated path sorts by heading and original
index. The control checks that the new LLVM trailing-zero intrinsic
occurs only in the attack adapter and lowers away on arm64.

## Combined behavior

The individual handoffs describe isolated branches. Use this page for
the combined counts and the shared action dispatch.

- [Diplomacy](a2-diplomacy.md) checks form identity, bounds and control
  type before labeling the civilization of a vassal.
- [Carrier handling](a2-carriers.md) and [combat](a2-combat.md) share
  **one** `EEUnitClass::ActionChanged` implementation in `api/unit.cpp`.
  Keep both installer rows and one `action_changed` next label. A missing
  movement goal can lead to idle in the same call. The carrier fixture
  exercises this transition with both editions' idle code. The carrier
  guard spans the idle handler. Check reentrant cleanup and module order
  in play. Unload logs describe native dispatch, not constructor addresses.
- Post-cast actions, missing movement goals and the AI repair path have
  separate tests. The move guard now installs independently of logging,
  including on retail. Check the original and expansion with log output off.
- [Economy](a2-economy.md) uses a native town for pinned training.
  A pin with no eligible producer declines production. The pinned path
  bypasses lower production overrides. Verify actual queue payments,
  expansion cargo capacity and activation order. Research transition
  logging covers classic only. A transition alone cannot prove payment.
- Automatic target selection uses the engine's original rejection first.
  `tests/target_search.py` exercises formation and surrender rules together.
  `tests/override_callers.py` verifies all four host calls use the marked entry.

## Next split

The inventory counts distinct direct targets by source directory. A shared
target can appear in multiple rows. No direct calls from `dll/ai` remain
to either generated placeholders or unavailable installers, down from
three and four. Indirect calls and runtime behavior still need validation.

1. Finish [typed pane clipping](a2-ui-adapters.md) for
   `ui_control_vtable_copy`, the last unbound adapter.
2. Split engine callers by feature and audit dependencies from gameplay.
   The engine directory has 341 placeholder targets and 145 failed installers.
3. Audit the test directory's 179 and 11. Keep optional code in the check
   until there is evidence for its treatment. Cover the remaining screen,
   game, voice and startup calls too.

No game, module load, live save/reload or LAN trial ran. Validate the first
AI scan, memory after reload and equal-angle ordering on two peers once
the strict check passes and the module loads.
