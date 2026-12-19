# A2 wreck effect lifetime

OpenEE64 #7, branch `codex/a2-effect-lifetime` in both forks.

| Source | Commit |
| --- | --- |
| Engine stock control | `57d8967fef4beaa6eda3d2cd6f734d85df90902e` |
| Engine entries and focused test | `1b848b4be70d37f87d3b7784489e46a8b63f78f8` |
| AI control | `f632aa9f19c7a2f901a4367d1c620ca1bc550a88` |
| AI adapter, C handlers and tests | `c834dd3bc6ab7a6bf6810e06ca70f850fe873c35` |
| Combined macOS arm64 host | `cfbfd75309c260159ca349ee4b821dc6f4258143` |
| Final rerun | `8d58aaa406f3ac4c73510f480beaa0f22520204d` (only the shared host accounting test changed) |

## Two simulation entries

The original `collect_install` calls to `patch_effects_step` and `patch_unit_remove_effect` remain. The arm64 caller check found both, neither listed as a failed installer. Both entries have matching next labels, exported entries and bases. The three inspected IR units had no ABI conflicts or unresolved non-runtime C++ symbols.

* `EEEffectManager::Update()` has signature `void (ptr)`. Both tick sources call the same manager after the units and before calamities. The mod calls through `effect_mgr_step` to the next update once, after ground notifications and any pending wreck effects, outside the collector locks. The stock code owns goals, queued destruction, stepping, unlinking, handle removal and release. The tick itself remains unchanged. AoC as a mod uses the base player and tick-end events. Standalone AoC retains its resource timer.
* `EECreateUnitDeathEffect` has signature `void (ptr, ptr, ptr)`. It isolates the simple-unit effect inside `EEUnit::Kill`. The native callback returns the existing decision for a matching wreck when the collector owns its physics. All other cases go through the next entry with the original manager, unit and graphic effect. Sound, sight, resources, minimap, camera and loss accounting stay in Kill. The four airplane and helicopter sites belong to the separate aircraft work.

## Lifetime

The simulation resolves a wreck by ID. Each attached pose takes a unit reference and copies the three changed matrix rows before publishing the temporary pose. The current update owns this storage. Queued destruction and a completed effect can both drop references during the update. An effect queued for drawing may instead survive its removal from the manager. In either case the adapter restores the original objects in reverse pose order before releasing any pins through normal unit dereferencing. It never looks up a replacement to restore. There is no persistent matrix pointer into the unit pool.

Storage is allocated on the first borrow for the current wreck count. Without a safe borrow the crash uses the existing placed-effect path. The handlers check for missing splash and impact graphics before calling the stock factories, which dereference the graphic to test its detail level. A placed effect still depends on a registered placed kind.

## Reproduce offline

Use the project Python as `PY`, the isolated engine source checkout as `HOST`, and the built combined engine with its AoC module as `OPENEE64`. From the AI tree run

```sh
export OPENEE64 OPENEE64_TARGET=macos-arm64
(cd "$HOST" && "$PY" -IB tests/mods/effect_lifetime.py &&
    "$PY" -IB tools/override_entry.py check)
for t in layers style spec_check settings_check gen_openee64; do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB tests/effect_lifetime.py
```

All passed. The engine test compares the original units with the two default changes folded back in, checks both tick bodies and compiles three isolated arm64 units to verify signatures and single calls. The AI fixture runs the real manager list operations, update loop, Kill, pose math, reference primitives and adapter against synthetic units and effects under AddressSanitizer and UndefinedBehaviorSanitizer. It covers queued destruction and step result 7 with and without an extra drawing reference, death during a pose, duplicate poses, suppression and stock fallback, ground notifications, attached and placed crashes, and disabled hooks. It also checks the rebuilt AoC module for competing definitions.

The first generation rejected old metadata. A standalone include of the physical model preceded its viewport declaration and was removed in favour of the unit header. The first module inspection ran before the new AoC library existed. The final rerun used the rebuilt 667-entry host and expansion. Generation in this isolated AI branch reported 6,687 names in 26 files, 1,195 hand bindings and 137 installers left out overall. The previous generation reported 139 left out. The generated manager wrapper moved to the hand-written continuation. These totals include unused interfaces.

## Remaining evidence

The coordinator owns the combined strict gate, module link and live trials. This work did not run a game, full build, Windows test, visual comparison or LAN session. The fixture simulates the world and render reference, without concurrent renderer teardown or injected allocation failure. After integration, verify aircraft death and cleanup during a held frame in each edition, including map teardown and repeated games. The simple-unit condition in Kill and the collector's serial match are unchanged. Their frequency in actual matches is unmeasured.
