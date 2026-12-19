# Native AI integration for Apple silicon

[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Exact pair and host setup](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)

This checkpoint combines the four branches based on AI `bf16aced` with
engine `7ee247d53f4ea62ec5ba29399f912d00447056f4`. The module cannot link
yet. The pinned classic build remains separate.

## Reproduce

Use the paired guide to prepare the existing arm64 engine build, Python
environment, historical reader and comparison inventory. Keep the engine
object directory with its entry IR. From this AI checkout run the following.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB "$OPENEE64/tests/mods/gather_credit.py" --check-target
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/test_openee64.py -v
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
fifteen offline fixtures and four repository checks passed. The last command
exited 1 before link. A compiler error or a missing control is a different failure.

| arm64 check | Previous | Combined |
| --- | ---: | ---: |
| Matching override references | 117/117 | 122/122 |
| ABI conflicts | 0 | 0 |
| Marked targets without a definition | 0 | 0 |
| Unbound UI adapters | 1 | 1 |
| Called functions with generated placeholder bodies | 560 | 547 |
| Called installers that report failure | 180 | 174 |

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

The binding control prints `AI <name> <- <file>:<caller>` and distinct
counts by directory. Shared names can appear in more than one directory.
Direct AI callers went from 13 to three placeholder functions and from
nine to four failed installers. These seven are **part of** the global
totals. Keep the generated inventory and strict gate intact.

| Work area | Remaining calls from AI files | Next engine work |
| --- | --- | --- |
| [Diplomacy](a2-diplomacy.md) | `patch_exit_confirm`, `patch_kill_stat` | Expose a confirmed exit and the actual kill credit in both editions. Test cancellation and single credit. |
| [Intelligence](a2-economy.md) | `patch_intel_file_hp` | Add a visibility decision to the player-file iteration. The offline policy passes but unseen units are still counted without the filter. |
| [Combat](a2-combat.md) | `patch_range_sort` | Expose the attacker sort and verify equal angles and stable ordering on both peers. |
| [Damage display](a2-combat.md) | `dmg_model_damage_points`, `dmg_model_map_at`, `patch_damage_points` | Provide a typed tag lookup that handles missing inner maps and preserves object lifetime. |

Transports and carriers have no remaining direct placeholders in these
two categories. Keep their live verification open. Separately address
[typed pane clipping](a2-ui-adapters.md) for `ui_control_vtable_copy`.
The engine directory has 341 called placeholders and 145 unavailable
installers. The test directory has 179 and 11. Neither set can be assumed
unreachable. No game, module load, live save/reload or LAN trial ran.
