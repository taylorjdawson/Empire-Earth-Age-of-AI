# A2 formation placement · OpenEE64 #7

Offline on `macos-arm64` using AI `c721790a0ccfc7879e1eed471ab8710bd265a38e`
on `codex/a2-formations` from `31965625` and the existing engine build
at `7ee247d53f4ea62ec5ba29399f912d00447056f4`. No game ran.

## Dispatch and native ABI

Both versions of `EEActiveGroup::LayOutFormation` in the base and Art of
Conquest `Units/EEActiveGroup.cpp` call `EEFormation::Arrange`. They can
then assign a different unit to each slot by distance or order across
the move. Only the location branch calls `MakeSlotGoal`. The unload
branch has separate constructors and keeps its engine behavior after
placement. No unload override is part of this change.

The pinned host already marks both simulation entries. The second is
`_ZN13EEActiveGroup12MakeSlotGoalEP13EEComplexUnitP12EEUGLocationRK9GE3DPointf`
with lowering `ptr (ptr, ptr, ptr, ptr, float)`. The group, assigned unit,
order, const position reference and floating heading cross that boundary.
The mod resolves the complete signature in `next.tsv`. A standalone
Clang MSVC-target signature probe also matched the Microsoft label.
No Windows module was built.

The native installer keeps the engine behavior unless both callbacks
and the arrangement hook are present. The C layout associates a planned
point and heading with the original unit. The goal callback looks up
the assigned unit in that group's layout. The engine chain gets the
planned X/Y, original paired slot's Z, selected heading and original
order. Its returned goal identifies the queued move and leader. The
temporary slot vector stays local to the engine dispatch. Retail keeps
the constructor hook and position lookup. The shared tracking helper
has no new allocation, random source or timing input.

## Reproduce

Use the paired Python environment and existing engine build. Set
`OPENEE64` to that engine and run from the AI root.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/formation_slots.py
for check in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

The fixture and four source checks passed. The fixture compiles the
actual C layout and native callbacks under ASan and UBSan. It extracts
the host Arrange and MakeSlotGoal bodies and uses synthetic units, ranks,
initial slots and goal storage. It checks the ordering in both editions'
callers and deliberately swaps assignments. Two equal units at a target
of (10, 20) received X coordinates 9.3 and 10.7. With sizes 1 and 2 the
rows moved to Y 20 and 17.9. The circle check initially used two units
south of the target, which sorted differently than the expected east
and west positions. The corrected fixture places them east and west
and verifies both rings at Y 19.5 and 20.5 with independent headings.
It also checks the result identity, flags, height, single-unit fallback,
unrelated groups and units, unsupported kind and partial install.

The strict command still exits 1 before linking. It compiled 55 units,
matched 110 of 110 chains and reported zero ABI conflicts. Six targets,
six UI adapters, 578 called zero bodies and 185 called failed installers
remain. The unchanged manual list still names `ag_launch` and
`patch_formation_slots`. The native call inventory loses `patch_slot_goal`
and gains `patch_formation_goals` from `engine/groupmove.c:groupmove_install`.
The old retail installer remains an unused generated stub. The coordinator
owns the strict classification and shared inventory assertions.

This fixture simulates reassignment and march bookkeeping. It does not
exercise actual pathfinding, selection, order queues, DLL loading or LAN.
The separate order marker installer is still unavailable. After the
remaining bindings pass, check live near/far and queued orders, circle
facing, mixed sizes and transport unloads in both editions, then paired
determinism and save/reload. No host rebuild or publication here.
