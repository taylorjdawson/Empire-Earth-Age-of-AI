# Native combat, healing and defense

Issue #7, AI base `bf16aced`, engine `7ee247d5`, macOS arm64.
Use the [integration setup](a2-integration.md) and an existing engine build.

## Scope and binding control

| Commit | Changes |
| --- | --- |
| `a9334532` | Removed called zero bodies for `unit_after_cast`, `unit_cast_done`, `unit_rest`, `patch_move_goal` and the failed installer for `patch_cast_done`. |
| `a42314ef` | Removed the failed installer for `patch_repair_goal`. |
| `c348501d` | Tested the remaining angle sort and damage lookup boundaries offline. |

All three new overrides and their next references live in `api/unit.cpp`.
They target `EEComplexUnit::FleeAfterCalamity`, `EEUnitClass::ActionChanged`
and `EECPCivilizationManager::RepairBuildings`. The repair hook also uses
the existing `EEComplexUnit::SetGoal` override. The shared inventory test
and checker remain with integration.

- The common post-cast case passes zero. The C hook rests mod-controlled
  casters through idle and virtual action dispatch. Other players go through
  the edition's next handler. Other actions and nonzero long arguments pass
  through unchanged. Hero recovery still reads the current command.
- A missing prepare-to-move goal follows the exhausted-path transition,
  including heal effect release and the replacement goal's timer. The
  installer now runs even without a log, including on retail.
- Both editions assign one kind of order inside the repair loop. A
  thread-local scope checks the manager, worker and goal owner, build kind,
  keep flag and queue zero. Refusal deletes through the virtual goal
  destructor. Acceptance suspends interception during re-entry. The engine
  keeps target choice, action notification and repair list updates. Recheck
  if another mod issues matching orders inside this scope.

## Reproduce

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
for t in combat override_audit override_callers hero_goals
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

All four fixtures and four repository checks passed. Combat and override
audit use ASan and UBSan. The caller check verifies the host's marked
repair call and the C installer and ownership paths in IR. The strict
check exited 1 before link with 55 IR units, matching overrides and next
labels up from 117 to 120, zero ABI conflicts, called zero bodies down
from 560 to 556 and failed installers down from 180 to 178. The unbound
adapter remains `ui_control_vtable_copy`.

## Four unresolved calls

- `patch_range_sort` targets the attacker sort in `EEGetEscapePoint`.
  The generated `unit_distance` calls `EEGetUnitAngle`. The pinned
  `EEUUAngleLess` rounds only its first argument to float. The fixture
  reproduces a self-comparison returning true and checks the C hook's
  stable order on 17 synthetic attackers. It avoids running the unsafe
  partition. Neither the sort nor its caller has a marked entry. Expose
  a typed sort at that site and review the fallback above 1024 entries,
  which currently repeats the asymmetric comparison.
- `dmg_model_map_at`, `dmg_model_damage_points` and `patch_damage_points`
  concern `EEEDamagedEffect::Step`. The retail hook reads MSVC tree offsets
  and returns an integer. Native `EEGraphicObject::GetTagPoints` returns
  an `EETagPointList*` through nested maps. The fixture checks a valid
  pointer and missing keys. A null inner map would be dereferenced. Guard
  or expose the typed lookup in the engine first. The marked outer effect
  step also manages edition-specific visibility and lifetime.

No game, engine rebuild or module load was attempted. Check AoC loading
before Age of AI, human and AI casts, heal effects, repair refusals and
save/reload behavior in both editions when the complete module links.
