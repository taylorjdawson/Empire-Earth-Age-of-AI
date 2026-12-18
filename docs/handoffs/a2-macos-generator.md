# A2 macOS arm64 generator handoff

**Generation works. The strict check fails before linking.** No module was
linked, deployed or run. This change is local to Age of AI, based on
`00166b3715e0dd40fb9b91caa3e5bdd9b4685e69`. Engine inputs match
`9a60716f21e50d35fa4853d861a6694c535b6311`. The control is the separate
OpenEE64 inventory commit `70ff4c986d87cafe8e4a491fb31d0f7fca6e89f9`.

## Repeat without a game installation

Use the paired arm64 export probe and `build/a2-inventory.json` from
`docs/age-of-ai/INVENTORY.md` at the control commit. If absent, follow
its preparation and inventory steps in the engine clone with the original
AI pin. Keep that diagnostic run separate. From this AI checkout with
Python 3.12 and Apple Clang 21.0.0, set `OPENEE64` to the absolute path
of that engine clone and run the following.

```sh
export OPENEE64_TARGET=macos-arm64
PY=python3.12
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB tests/test_openee64.py -v
for t in layers style spec_check settings_check; do
    "$PY" -IB scripts/build/"$t".py || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 4 --check
```

Seven tests and four repository checks passed. Check for zero skipped tests.
The engine's `tools/ee.py:193` emits ResourceWarnings reading unit lists.
The final command exits 1 with `Unresolved macOS bindings. No module built.`
The same check runs before the normal macOS link. Keep generated files,
local probe data and logs out of commits.

The integration test verifies the paired probe hashes and the control's
mark and export digests, regenerates twice with an unusable Windows build
path and compares file hashes. It feeds real pre-optimization IR into the
control's inventory reader without its generator substitutions, omitted
units or compile retries. It requires the same override definitions,
rejects new fallback names and checks that the strict gate stays closed.
The Windows metadata test uses a stand-in demangler. Actual Windows, Linux
and Intel Mac builds remain untested.

## What changed

The selected POSIX target supplies its own marks, exports and Itanium
names. Only the Windows path imports `undname`. POSIX selection requires
one complete parameter list and member qualifiers. Matching tolerates
spacing and libc++'s inline namespace. Labels preserve the target spelling
and use `EE_MOD_DECORATED` for Darwin's extra underscore. Nine hand labels
now use [next.tsv](../../scripts/build/openee64/next.tsv). For overloaded
exports, only `SendChat(long, long)` and the seven-argument
`CreateRandomMap` are marked. The test compares compiled names and
lowered signatures with the pinned definitions. Engine `module_scan`
also rejects a wrong lowered return or parameter type.

| Measure | Diagnostic control | Real generation |
|---|---:|---:|
| Units emitting IR on first attempt | 50/55 | 55/55 |
| Exact marked definitions, generated + hand | 21 + 85 | 21 + 85 |
| Matching distinct $next labels | 97/108 | 106/108 |
| Cross-unit ABI conflicts | 2/1,810 | 0/1,815 |
| Zero bodies / directly called targets / sites / targets from dll/ai | 5,315 / 598 / 1,209 / 29 | 5,295 / 582 / 1,177 / 25 |
| Failed installers, same measures | 231 / 187 / 191 / 14 | 231 / 187 / 191 / 14 |
| Reviewed manual fallbacks, same measures | 2 / 2 / 3 / 1 | 2 / 2 / 3 / 1 |

The 514 marks have entry and base exports among 39,019 exported names.
Of 667 external function declarations, 496 match host exports. No
non-runtime C++ imports remain under the engine classifier. The previous
`lstrcmpiA`, `rd_lean_end` and `player_stock_at` calls are gone. Founding
and priority now read one resource at a time through `player_get_stock`
to respect the native long array stride. The landing callback preserves
the full continent pointer. The failed `patch_map_scales` installer now
takes its unsigned argument correctly but still installs nothing.

The drop in zero bodies includes explicit refusals. Of the 17 plain C
blockers, nine retain their source bodies, including morale with native
variant access. The unused retail export probe is refused. Seven helpers
remain declarations with diagnostics and block the gate. Besides
`stock_add_gathered`, these are `ui_control_vtable_copy`, `ui_form_place`,
`edit_box_center_text`, `ui_form_set_design_size`, `ui_form_show` and
`ui_label_measure`. Six further invalid accessors or constructors are
refused at compile time. See [dropped.tsv](../../scripts/build/openee64/dropped.tsv).

## Engine review needed from A1

Two simulation paths define exported functions without engine marks. No
chain variable can be provided until A1 reviews the following exact targets.
Signatures below come from local arm64 definitions and include `this`.

| Installer and AI definition | Engine definition under src/Empire Earth | Itanium name and lowering |
|---|---|---|
| `patch_civ_powers` in [hooks.cpp](../../openee64/api/hooks.cpp#L277) | `Civilization Builder/EECivilizationManager.cpp:451` · `bool EECivilizationManager::ApplyUpgrade(unsigned short, long)` | `_ZN21EECivilizationManager12ApplyUpgradeEtl` · `i1 (ptr, i16, i64)` |
| `patch_map_dims` in [setup.cpp](../../openee64/api/setup.cpp#L132) | `Empire Earth/EEGameOptions.cpp:329` · `void EEGameOptions::GetMapDimensions(long&, long&)` | `_ZN13EEGameOptions16GetMapDimensionsERlS0_` · `void (ptr, ptr, ptr)` |

Review whether to mark each for simulation or provide a supported event.
Check AoC ordering and rebuild the paired metadata before testing a new
engine revision. Preserve the original control. Do not fabricate a chain
variable or call around the override.

## Next simulation work

1. Identify native gather provenance for `ai/treaty.c:share_taken`.
   `stock_add_gathered` uses retail return addresses. A native event must
   distinguish gathered stock from transfers before treaty sharing can work.
2. Of 84 distinct table targets, 76 have overrides alongside 30 additional
   definitions. Besides the two above, failed installers leave
   `EECPPersonnel::UnloadTransport`, `EECPResourceManager::FerryGatherers`,
   `EEComplexUnit::SetGoal`, `RTSUnit::FreeNode` and presentation
   `RTSMiniMap::Ping` uncovered. Review whether `patch_citizens_wanted`
   serving `GetWantedCitizens` also needs `EECPUnitManager::Update`.
3. Audit `tile_is_space`, `game_asg_queue_pop`, energy-wall accessors,
   `ag_launch` and `patch_formation_slots`. Direct calls include disabled
   and test code, exclude indirect calls and say nothing about frequency.
   Callback pointees, system and data imports, layout, runtime ordering,
   persistence and LAN behavior remain unverified.
