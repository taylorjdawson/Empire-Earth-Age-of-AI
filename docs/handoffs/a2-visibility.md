# A2 player-file visibility

AI base `c9274230d8f0083cbbb8c4a1909433f1c8145c91`, engine
`1f52d50b6a720579c4a9e5923566e2dcdef726fe` on
`7ee247d53f4ea62ec5ba29399f912d00447056f4`. This addresses the
[missing intelligence decision](a2-economy.md#remaining-engine-dependency).

## Decision and timing

One new `ai` mark in the existing EECPIntelligence.cpp unit serves
`patch_intel_file_hp`. Its entry is
`EECPIntelligencePlayerFile::CountUnit(EEComputerPlayer*, EEUnit*, bool)`,
arm64 `i1 (ptr, ptr, ptr, i1)`. The stock result is the original positive
hit-point test. Update saves the next link before the call. The final
argument stays true until that invocation admits its first unit. No field
was added to a saved object.

The adapter calls the next layer once and cannot undo a rejection. A
registered non-vanilla observer matching the file owner applies the C
honest-vision policy to enemy files only. It clears the original head
coordinates even for a dead or hidden head, then seeds bounds with the
first admitted unit. No map or no class means no admission for that enemy
unit. Nested observers use their own update state. The retail assembly
path retains its separate walk state. Uninstalled, disabled, allied, own,
vanilla and unrelated observers retain the lower decision.

The existing policy accepts remembered units. The file aggregates their
**current** positions and stats. It does not reconstruct a last-seen
snapshot. The visibility floor, attacker and memory tables still depend
on the regular AI scan. The registration guard leaves stock behavior in
place before a player is registered. Verify first-turn and reload timing
in a controlled run. Other intelligence queries outside Update are unchanged.

## Reproduce

Set `OPENEE64` to the paired engine checkout and `PY` to the project Python.
From the AI root the following passed without a game or generated bindings.

```sh
export OPENEE64_TARGET=macos-arm64
(cd "$OPENEE64" && "$PY" -IB tools/override_entry.py check && "$PY" -IB tests/mods/intelligence.py)
"$PY" -IB tests/visibility.py
for t in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

The engine test compares Update with the original and compiles just the
marked unit. The AI test compiles the adapter against the engine headers
and checks the lowered signature. ASan and UBSan exercise the actual C
installer, sight, memory and filter with the C++ adapter and extracted
host predicate, Update, Reset, family, unit-type, domain and bounds code.
Synthetic dependencies include the map, visibility words, scan data, clock,
units, player registry, army insertion and lower-layer dispatch. The test
checks dead and unseen heads, all rejected, empty list, missing map, a hidden
foundation, remembered gatherer, nested and replaced observers, allies,
vanilla, disabled and original paths, a lower veto, forced updates and
the exact 30-second boundary. Two observers each counted one of three
living units with different bounds. The first counted three attack points
instead of nine, one land unit, one army insertion and no gathered resource.

After the combined host build and AI regeneration run these additional
checks. They require the actual host inventory and generated labels.

```sh
"$PY" -IB tests/visibility.py --check-target
"$PY" -IB tests/economy.py
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

Combined inventory, module linking, live activation, AoC, saves and LAN
remain unverified here. Expect one more matching override and one fewer
called failed installer from this change alone. Keep the strict gate enabled.
