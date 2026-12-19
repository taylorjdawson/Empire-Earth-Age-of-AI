# A2 hero goal access · OpenEE64 #7

Offline on `codex/a2-formations` above AI `550fd731` with engine
`7ee247d53f4ea62ec5ba29399f912d00447056f4` and `OPENEE64_TARGET=macos-arm64`.

- `dll/ai/heroes.c:hr_restale` checks `goal_is_location` before copying a
  destination. `goal_get_dest_z` and `goal_set_dest_z` use the float
  `EEUGLocation::mLocation.mZ` alongside X and Y. Identical X/Y leaves
  the queued goal alone, even if height differs.
- `heroes_tick` calls `goal_is_heal` twice to count healing and preserve
  an active heal. Both `EEUGHealUnit` constructors set `kGoalHealUnit`
  despite inheriting location storage. The adapter checks that exact kind.

After `"$PY" -IB scripts/build/gen_openee64.py`, run
`"$PY" -IB tests/hero_goals.py`. ASan and UBSan passed with synthetic
queue storage, extracted constructors and the real repair loop. No
pointer accessor or other goal subtype was enabled. Treat Z access
as valid only for checked move goals. Live hero behavior remains untested.

`"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check`
still exits 1 before linking. The called zero-body list lost exactly these
three names (578 to 575). Other reported gaps were unchanged, with
110/110 matching override chains and zero ABI conflicts.
