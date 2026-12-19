# Native AI integration for Apple silicon

[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Exact pair and host setup](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)

This checkpoint combines the four branches based on AI `31965625` with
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
for t in population_timer hero_goals override_callers attack_group formation_slots \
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

The host accounting and export checks, eight binding tests without skips,
ten offline fixtures and four repository checks passed. The last command
exited 1 before link. A compiler error or a missing control is a different failure.

| arm64 check | Previous | Combined |
| --- | ---: | ---: |
| Matching override references | 109/109 | 117/117 |
| ABI conflicts | 0 | 0 |
| Marked targets without a definition | 6 | 0 |
| Unbound UI adapters | 6 | 1 |
| Called functions with generated placeholder bodies | 578 | 560 |
| Called installers that report failure | 186 | 180 |

The historical reader identifies two manual fallbacks by name even after
implementation. The production check now inspects the actual call paths
for attack task validation and creation, both formation guards, registration
and goal tracking. A negative test removes each connection in turn.
The compiled source spans 55 translation units. Direct calls include test
and optional code and do not measure what runs during a match.

## What changed

- [Transport](a2-transport.md) protects assigned ships and checks ferry
  requests before issuing goals. [Formation placement](a2-formations.md)
  uses the unit assigned after slot sorting.
- [Unit hooks](a2-override-audit.md) scope citizen requests, guard command
  and node state, and distinguish attacks on the minimap. When no idle
  command can be created, the native path replaces the previous goal.
  Check that case in play along with expansion hit-alert ordering.
- [UI](a2-ui-adapters.md) covers diplomacy layout, fonts and editing.
  Native construction and pane clipping remain open. Never copy Windows
  virtual table slots into native controls.
- [Hero goals](a2-hero-goals.md) copy destination height and distinguish
  healing. The population timer maps the mod's minute step to the engine's
  `mNextPopulationTime`. Check AI training after a real reload.
- The outdated-unit sortie uses native task and strategy objects. It
  distinguishes an invalid task from an accepted plan with no group.
  The fixture uses a synthetic commander. Live combat remains unverified.

## Next split

The direct calls from `dll/ai` account for 13 missing functions and nine
failed installers in the global totals. These are the names to trace first.
A name beginning with `patch_` can be in either generator category.

| Work area | Missing functions | Failed installers |
| --- | --- | --- |
| Diplomacy and screens | `diplomacy_row_civ`, `diplomacy_rows`, `patch_exit_confirm` | `patch_kill_stat` |
| Transports and carriers | `unload_site_at`, `ee_computer_player_goal_done` | `patch_cp_goal_done` |
| Economy and intelligence | `town_set_id`, `unit_town` | `patch_train_town`, `patch_tech_grant`, `patch_intel_file_hp` |
| Combat, healing and defense | `unit_after_cast`, `unit_cast_done`, `unit_rest`, `dmg_model_damage_points`, `dmg_model_map_at`, `patch_move_goal` | `patch_cast_done`, `patch_damage_points`, `patch_range_sort`, `patch_repair_goal` |

Coordinate edits to shared mapping tables and the binding control on #7.
Keep a separate inventory of engine, screen and test callers. Clearing the
AI rows alone cannot pass the full check. The remaining unbound adapter
is `ui_control_vtable_copy`. Replace its caller with typed native clipping
before retiring the binding. No module loading, gameplay, save/reload,
paired LAN or other platform tests were run for this checkpoint.
