# Escape attacker sort for OpenEE64 #7

Engine `f086f18e70860befe082064f9afcf32650bd32bc` from `7ee247d5`,
AI `codex/a2-range` from `c9274230d8f0083cbbb8c4a1909433f1c8145c91`.
The AI changes and this note form one commit.

## Scope

Both editions' `kActionFindSafeLocation` cases call the host's
`EEUnitClass::FindSafeLocation`. Only computer players reach
`EEGetEscapePoint`. The shared implementation calls the new AI mark
`EESortEscapeAttackers(EEComplexUnit*, std::vector<EEUnit*>&)` once for
more than one attacker. The helper keeps the original `USort` expression.
The gap calculation and movement math are unchanged. AoC has an inline
comparator definition but no separate escape routine.

The existing `attack_install` registers `hook_range_sort` through
`patch_range_sort`. Before registration the override delegates to the next
handler. It gives the installed C hook an array of full-width pointers
and writes the permutation back into the same vector. The historical
`unit_distance` name denotes the heading from the unit's tile to the
attacker's tile via `EEGetUnitAngle`. Each key rounds to float once.
Equal headings retain input order, including attackers at different radii.

The C insertion sort handles up to 1024 entries. Check the pointer
difference before converting the bounded count to int. Larger native
ranges use cached float keys and a stable sort. The uninstalled host
retains its original asymmetric comparator. It can compare an element
less than itself, so the stock controls use exactly representable keys.
Only the installed path runs the affected cases. The retail large-range
fallback is unchanged.

## Offline checks

Use the paired Python environment with `OPENEE64` pointing to the engine
and run from the AI checkout.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB "$OPENEE64/tools/override_entry.py" check
"$PY" -IB tests/range_sort.py
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

Passed the mark check, four project checks and paired fixture. The fixture
runs the engine's `tests/mods/escape_sort.py` control, including the
rewritten stock entry and a source comparison against `7ee247d5`. It
checks the module signature and next label and runs the real C hook,
adapter and host angle math under ASan and UBSan using synthetic units.
Sizes tested were 0, 1, 2, 16, 17, 18, 63, 1024, 1025 and 4097.
The test reproduces the asymmetric self-comparison without requesting
stock partitioning on those inputs. It verifies one heading per entry
for installed sorts of two or more and repeatable tie order.

A separate arm64 IR check on the changed host translation unit confirmed
one call through the entry and no direct base call. The isolated adapter
also compiled with real engine headers and module float flags. The mark
has kind `ai` and signature `void (ptr, ptr)`.

After the coordinator rebuilds the combined host and regenerates bindings,
run the following before updating the shared control.

```sh
"$PY" -IB tests/range_sort.py --check-target
"$PY" -IB tests/combat.py
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

Target mode requires the linked exports, AoC ownership check, host entry
IR, generated label and generated `unit_distance`. Offline mode uses the
fixture's measured symbol and a direct float conversion of the engine
angle. No full build, generated inventory, module loading, gameplay or
two-peer comparison was run here. Confirm that `patch_range_sort` leaves
the failed-installer list and compare equal-angle escapes on both peers.
