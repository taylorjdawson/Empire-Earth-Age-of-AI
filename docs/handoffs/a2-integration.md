# Native AI integration for Apple silicon

[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Exact pair and host setup](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)

The Mac module links against OpenEE64 `8d58aaa406f3ac4c73510f480beaa0f22520204d`.
All eight previously called blockers are clear. This is an experimental
local build. Classic 1.0.7 remains separate. A local AoC trial verified
live activation, control of both computer opponents and economy updates.
The [engine handoff](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)
tracks repeatability and the remaining multiplayer work.

## Reproduce

Use the paired guide to prepare the existing arm64 engine build, Python
environment, historical reader and comparison inventory. Keep the engine
object directory with its entry IR. From this AI checkout run the following.

```sh
export OPENEE64_TARGET=macos-arm64
for t in aircraft_effects effect_lifetime media_load
do
    "$PY" -IB "$OPENEE64/tests/mods/$t.py" 57d8967f || exit 1
done
for t in gather_credit exit_credit escape_sort map_list diplomacy_button startup map_persistence player_events
do
    "$PY" -IB "$OPENEE64/tests/mods/$t.py" --check-target || exit 1
done
for t in ai_entries pane_clip subgroup camera_range mixer editor_placement aoc_data_order shadow_capacity \
         editor_controls camera_input simulation_state epoch_span neutral_state chat_waits scenario_tests
do
    "$PY" -IB "$OPENEE64/tests/mods/$t.py" || exit 1
done
"$PY" -IB "$OPENEE64/tests/mods/render_walk.py" 7ee717cf
"$PY" -IB "$OPENEE64/tests/mods/render_fill.py" 31e2e53
"$PY" -IB "$OPENEE64/tests/mods/render_passes.py" 976a9e18
"$PY" -IB "$OPENEE64/tests/mods/picker_capacity.py" 976a9e18
"$PY" -IB scripts/build/gen_openee64.py
A2_ENGINE_CALLS=1 "$PY" -IB tests/test_openee64.py -v
for t in visibility range_sort damage_display map_list map_persistence simulation_state neutral_state
do
    "$PY" -IB "tests/$t.py" --check-target || exit 1
done
"$PY" -IB tests/exit_credit.py --generated
for t in clipping diplomacy_edit simulation camera_audio draw_records editor_input \
         carriers combat diplomacy economy target_search \
         population_timer hero_goals override_callers attack_group formation_slots \
         override_audit transport ui_adapters space_terrain treaty_income \
         summary_graphs render_maps diplomacy_button diplomacy_callers diplomacy_ui camera_range \
         startup editor_placement mixer render_walk \
         editor_controls camera_input render_fill player_events menu_guards wall_buffers \
         chat_waits match_setup scenario_tests render_passes scenario_harness \
         aircraft_effects effect_lifetime media_load module_layout module_trial space_collision
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

After the strict check passes, build and package the module.

```sh
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 8
GAME="$OPENEE64/build/xbuild/$OPENEE64_TARGET/game"
```

See [private staging and trial verification](a2-module-layout.md).
Use a pristine app and a fresh copy of the converted assets for each
trial. Stage the paired expansion before Age of AI. Sign the copied
libraries and app locally, then run the following before starting the
game. APP names the private bundle containing the staged resources.

```sh
"$PY" -IB tests/macos_bundle.py --game "$GAME" --app "$APP"
```

The signed bundle check matched all 755 AI and 2,160 expansion imports
from the executable, including 48 shared override targets. The binding
suite now requires a successful strict check. The engine checks include
1,024 paratrooper launches and terrain failure cases. Full retail table
trees were unavailable. The Python engine and settings readers emitted
existing file-handle warnings.

| arm64 check | Previous | Combined |
| --- | ---: | ---: |
| Matching override references | 279/279 | 286/286 |
| ABI conflicts | 0 | 0 |
| Marked targets without a definition | 0 | 0 |
| Unbound UI adapters | 0 | 0 |
| Called functions with generated placeholder bodies | 1 | 0 |
| Called installers that report failure | 7 | 0 |

The historical reader groups both ResearchNode overloads together and flags
the name as ambiguous. The control checks the exact symbols, requires the
no-argument method and excludes the unit-taking slot. The generator also
has a synthetic Windows overload check. No Windows build ran.

The historical reader identifies two manual fallbacks by name even after
implementation. The production check now inspects the actual call paths
for attack task validation and creation, both formation guards, registration
and goal tracking. A negative test removes each connection in turn.
The compiled source spans 69 translation units. Direct calls include test
and optional code and do not measure what runs during a match.

## Native loading and effects

Seven new host entries cover six simulation paths and one presentation
path. All 660 earlier marks and 39,378 earlier exports remain. The totals
are now 667 marks and 39,400 exports. All 410 expansion overrides remain.
Keep source, data, settings and load order identical on both peers.

- [Aircraft](a2-aircraft-effects.md) checks the four impact and splash
  decisions against the stock fallback, including the expansion airplane.
- [Effect lifetime](a2-effect-lifetime.md) checks queued removals, live
  references and pose restoration while the host owns the tick.
- [Native acquisition](a2-media-load.md) replaces the retail graphics lock and acquire hook.
  Require the model manager's private preparation path, publication and
  retry. Wall skirts can use the native renderer. The folded extension
  builder has no consumer for its unfolding table. Exercise that code in
  the isolated fixture and reject it in production.

## Previous simulation, drawing, chat and scenario changes

* [Simulation and diplomacy](a2-neutral-state.md) covers team rebuilding,
  gate and healing rules, reload timing, aim, group markers, map choices
  and path sectors. The lobby can show the preceding entry for a saved
  population cap between steps without rewriting the saved value.
* [Drawing](a2-render-passes.md) covers effect passes, picking, model
  transforms and shared mesh ownership. The picker checks capacity
  before borrowing a slot. Retain the world and picker locks and keep
  the copied and concurrent paths disabled.
* [Chat and waits](a2-chat-waits.md) covers title lifetime and both
  scheduler wait paths. The checks use synthetic clocks and events.
* [Scenario tests](a2-scenario-tests.md) exercise the command parser
  against native scenario collections. Keep retail aliases outside
  the declarations consumed by the generator. Marking the entire
  physics tick caused AoC to replace it, losing player and end-of-tick
  notifications. The host now wraps the virtual call at both scheduler
  sites and the catch-up loop. Check the AoC chain set on every rebuild.

The `match_setup.py` fixture runs the production seat switch over
all 16 slots and checks that readiness survives. The harness uses
native lobby actions and a formless random-map Start, retaining the
engine's checks. A refused Start must retry, even when the event
handler returns success. A handover keeps the observer in the victory
check and restores its object count. Sanitizers covered the synthetic
state, with no active lobby or save.

## Previous controls, simulation and render records at AI `22c001be`

The paired engine keeps all 568 prior marks, 39,153 previous exports and
410 AoC override chains. Its 25 additional simulation and 31 presentation
entries bring the totals to 624 marks and 39,292 exports. The AI test
requires every previous override plus all 56 new host entries and eight existing
entries for scrolling, menus and farms. It checks
the exact compiled calls to the adapters and probes runtime dependencies
with the arm64 SDK.

- [Editor controls](a2-editor-controls.md) covers selection cards, camera
  changes, orders and terrain brushes. The merged camera comparison expands
  both height callbacks before comparing with the prior methods. Enter a
  flat color as six hex digits. Full gradient editing remains unavailable.
- [Simulation](a2-simulation-state.md) connects selection, herd updates,
  wall placement, local input and menu handling. Verify the expansion's
  power queries before first-step cleanup and test identical peers later.
- [Camera input](a2-camera-input.md) uses host edge decisions, UI events,
  timing and terrain samples. The inactive offset renderer leaves the
  original quake motion in place. Check actual Option drags and pacing later.
- [Render records](a2-render-fill.md) keeps allocations between frames,
  ghost placement inside the host lock and effect teardown inside the
  initialized scene's read lock. The integration also checks farm vertices
  and rejects unavailable wall and wreck geometry. Keep concurrent
  collection disabled.
- [Player and menu guards](a2-menu-guards.md) confines persona colors to
  computer slots, retires borrowed references and tests the native postgame
  interval, button positions and random map queue.

## Previous editor and persistence work at AI `432c2a15`

The host then had 568 marked functions and 39,153 exports. It preserves
all prior entries and exports and the same 410 AoC chains. There are 25
new simulation and nine presentation entries. Three existing entries
(place unit, delete unit and minimap redraw) account for the rest of
the 37 additional AI overrides.

- [Editor placement](a2-editor-placement.md) adds search, previews, palette
  operations and undo. Test panel lifetime and undo in real scenarios.
  Undo can lose state such as unit orders and cargo. At this revision new custom
  colors required the Windows dialog.
- [Map persistence](a2-map-persistence.md) connects the editor palette to
  save and both load paths. The integrated fixture checks free, occupied
  and shared color slots. It also checks native-width statuses. The host
  supports opt-in AoC archive priority when preparing two installations.
  Test real saves, data order and synchronized selection on matched peers.
- [Sound and capture](a2-mixer.md) uses native mixer state and scopes
  camera changes to the capture. The device controls the sample rate.
  Check real audio, extended zoom and orthographic capture later.
- [Render walk](a2-render-walk.md) keeps the live walk under the host
  picker lock. The host checks capacity before writing a remembered
  object's position. A stock comparison covers in-range writes and the
  guarded boundary. Keep asynchronous collection off.
- [Startup](a2-startup.md) binds native argument handling and scopes the
  test clock to the process. The Windows external monitor cannot observe it.

## Previous engine calls at AI `93115941`

The engine then had 534 marked functions, 39,074 exported symbols and the
same 410 AoC chains. All 522 previous entries and 39,044 exports remain.
The twelve new entries include one simulation call and eleven presentation
calls. The combined check rejects missing registration paths and compares
the exact sets of removed placeholders and failed installers. These
counts include calls that now use native alternatives.

- [Map list](a2-map-list.md) registers after the engine sorts its scripts.
  The cold-start check covers message registration when logging is unavailable.
  Integration also checks chained errors wider than a C int. Verify lobby
  selection, shared seeds and generated maps on matching peers later.
- [Diplomacy](a2-diplomacy-ui.md) and [camera and editor](a2-camera-range.md)
  share one press handler. Both fixtures exercise it. The screen directory
  has no direct calls to placeholders or failed installers. Test real form
  lifetime, resize, input focus and chat delivery after linking. The fixture
  explicitly enables the scroll chains that depend on renderer selection.
- [Render lists](a2-render-maps.md) use the host's storage and stable sort.
  The SDK probe links the two allocation operators used by that sort.
  Pose capture stores matrices. Keep optional concurrent collection disabled
  until the host walk, part storage and object lifetimes are verified.
- [Summary graphs](a2-graphs.md) compare native series with host behavior,
  including duplicate times and combining samples on different timelines.
  The comparison covers 50,000 points. Real exit timing is unmeasured.

## Pane clipping and engine work

- [Diplomacy](a2-clipping.md) uses copied pane bounds for rows, chat and
  item controls. The native edit subclass handles Enter. The strict check
  follows all five layout callbacks to the host setter and rejects retail
  draw-table calls. The host changed the UIControl layout. Rebuild the
  engine, expansion and AI together. Synthetic checks cover clipped text,
  bitmap quads and restoring nested bounds. Verify real drawing later.
- [Simulation](a2-simulation.md) covers build saves, map placement,
  cargo and terrain. The combined host resolves the queue problem left
  open on that branch. Both air and ground attack groups use
  `EECPPersonnelRequest::PopSurvivingUnit`. After area removal the queue
  returns a unit only when another owner holds it. The host fixture compares
  survivors to `06aca7e7` and tests last-owner cases separately. The Mac
  module requires that symbol instead of installing the retail queue hook.
  This changes simulation in this candidate even without the module.
- [Camera and audio](a2-camera-audio.md) cover camera and scroll access,
  terrain heights, window dimensions, sound queues and music folder calls.
  [Editor input](a2-editor-input.md) covers unit selection, picked references,
  halting and palette row access.
- [Rendering](a2-draw-records.md) uses native record sizes, health bars,
  selection lists, full-width texture keys and owned tree storage. The Mac
  private tree renderer stays disabled. A standalone SDK link probe checks
  the new array operators without linking any game or mod code.

## Previous seven direct AI calls

The previous checkpoint preserved 517 host entries and 410 native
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

1. Extend the [verified opening](a2-module-layout.md) to Planets Small.
   Check spaceship contact during a live game. Verify that the mod
   continues to place buildings, research and advance epochs.
2. Exercise aircraft crashes, held effects, repeated wall loads, clipping
   and Option drag on the live build. Keep concurrent drawing disabled.
3. Compare repeated seeded openings, saves and reloads. Investigate any
   first divergent tick before trying a paired build.
4. Use separate Macs with matching settings, modules and load order for
   join, mixed-build rejection and long-game tests. Keep #7 open.

Use `A2_ENGINE_CALLS=1` to identify owners if the direct-call counts
regress. Optional and test calls remain in the inventory.
