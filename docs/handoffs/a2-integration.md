# Native AI integration for Apple silicon

[OpenEE64 #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Exact pair and host setup](https://github.com/taylorjdawson/OpenEE64/blob/develop/docs/age-of-ai/PAIRING.md)

This checkpoint combines four branches and the graph work from AI `7242c578` with
engine `7ee717cf400790379cf1dce95612cdbe3c537742`. The module cannot link
yet. The pinned classic build remains separate.

## Reproduce

Use the paired guide to prepare the existing arm64 engine build, Python
environment, historical reader and comparison inventory. Keep the engine
object directory with its entry IR. From this AI checkout run the following.

```sh
export OPENEE64_TARGET=macos-arm64
for t in gather_credit exit_credit escape_sort map_list diplomacy_button
do
    "$PY" -IB "$OPENEE64/tests/mods/$t.py" --check-target || exit 1
done
for t in ai_entries pane_clip subgroup camera_range
do
    "$PY" -IB "$OPENEE64/tests/mods/$t.py" || exit 1
done
"$PY" -IB scripts/build/gen_openee64.py
A2_ENGINE_CALLS=1 "$PY" -IB tests/test_openee64.py -v
for t in visibility range_sort damage_display map_list
do
    "$PY" -IB "tests/$t.py" --check-target || exit 1
done
"$PY" -IB tests/exit_credit.py --generated
for t in clipping diplomacy_edit simulation camera_audio draw_records editor_input \
         carriers combat diplomacy economy target_search \
         population_timer hero_goals override_callers attack_group formation_slots \
         override_audit transport ui_adapters space_terrain treaty_income \
         summary_graphs render_maps diplomacy_button diplomacy_callers diplomacy_ui camera_range
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
"$PY" -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

The host accounting and export checks, thirteen binding tests without skips,
32 offline fixtures and four repository checks passed. The last command
exited 1 before link. A compiler error or a missing control is a different failure.

| arm64 check | Previous | Combined |
| --- | ---: | ---: |
| Matching override references | 127/127 | 139/139 |
| ABI conflicts | 0 | 0 |
| Marked targets without a definition | 0 | 0 |
| Unbound UI adapters | 0 | 0 |
| Called functions with generated placeholder bodies | 460 | 374 |
| Called installers that report failure | 168 | 155 |

The historical reader groups both ResearchNode overloads together and flags
the name as ambiguous. The control checks the exact symbols, requires the
no-argument method and excludes the unit-taking slot. The generator also
has a synthetic Windows overload check. No Windows build ran.

The historical reader identifies two manual fallbacks by name even after
implementation. The production check now inspects the actual call paths
for attack task validation and creation, both formation guards, registration
and goal tracking. A negative test removes each connection in turn.
The compiled source spans 57 translation units. Direct calls include test
and optional code and do not measure what runs during a match.

## New engine calls

The engine has 534 marked functions, 39,074 exported symbols and the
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

Set `A2_ENGINE_CALLS=1` as above for one line per outstanding engine
target. Each line includes its owner and every direct caller, even outside
the engine. The area totals below count a shared name once. The wider
directory totals can overlap. The control rejects an unassigned source.

| Area | Placeholders before → now | Failed installers before → now | Next work |
| --- | ---: | ---: | --- |
| clipping | 94 → 71 | 56 → 53 | Start with editor placement, terrain palette and undo. Check the event and control lifetimes. |
| simulation | 43 → 43 | 29 → 28 | Check map file load and save handlers, data ordering and synchronized selection. |
| camera-audio | 19 → 7 | 30 → 24 | Bind sound mixer events and check screenshot ownership before enabling the relevant hooks. |
| draw-records | 104 → 69 | 28 → 26 | Expose a typed host walk under the picker lock. Replace remaining part storage and frame copies. |
| Total | 260 → 190 | 143 → 131 | 321 distinct engine targets remain. |

Outside the engine, account for startup clock and load calls, game and
voice adapters, and 175 placeholder targets and 11 failed installers
called from tests. Retain optional and test callers in the check. AI and
screen directories have zero direct targets in both categories. The
combined counts deduplicate shared calls.

The strict check still blocks linking. No game, module load, live
save/reload, rendering, sound or LAN trial ran. Keep the installed classic
build separate and use matching peers for any future simulation trials.
