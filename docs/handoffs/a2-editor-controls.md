# A2 editor controls and cards

The production pair is host `105982a9` (base `31e2e53`) and AI `ddfa1511`
plus `444d7440` (base `432c2a15`). The latter adds a terrain color field
and its event lifetime tests. The focused arm64 check used the combined
host through `976a9e1`. The coordinator owns integration and the full gates.

## Behavior

* The host exposes 25 typed entries. Without overrides the camera,
  cliff and texture helpers perform the original operations. The host
  fixture compares the affected bodies with the pre-change revision.
* Selection uses the stock selection_card event for folding and retains
  the host's health averages and ID groups. The click path sends an
  owned EEMSelectTheseUnits through local input. Shadow text uses copied
  card counts and geometry and passes the actual control and rectangle
  to UIForm::DrawClippedText. Custom count passes call the stock base
  drawing methods without changing copied numbers or the queue flag.
  Disabled count overrides forward to the next draw method.
* Command motion preserves the GE2DPoint and forwards to editor movement
  for formation drags or the gameplay implementation in Orders mode.
  Release reads the engine's Shift and Control state. Gather, attack,
  repair, transport and path messages have native object lifetimes and
  execute under the existing temporary player selection. Editor return
  uses a scoped FSFileSpec for the saved scenario read.
* Camera input retains the form and entity across nested event forwards.
  Opening mode, distance and floor reads have separate policies. A turn
  that would lift the eye too far restores the interpolation fields,
  then retries yaw alone when needed. The global visibility flag stays
  untouched.
* The editor actions bracket terrain and elevation paint separately.
  UpdateCliffs dispatches by the active brush and forwards other calls.
  The load pass and its four texture sites, cliff placement and removal,
  and color and water writes keep their own call contexts. The bounds
  bridge restores signed edge coordinates on LP64. Elevation controls
  register close before creation. Missing cliff rows are appended before
  preview loading without editing shared terrain records.
* With terrain_palette enabled, enter RRGGBB or #RRGGBB in the terrain
  tab's + RGB field and press Enter. A successful edit adds and selects
  one flat map color. Rejected input stays selected for correction. The
  panel owns the field, and deletion invalidates a pending Enter event.
  The Windows retail dialog is unchanged. Native picker, ramp editing,
  replacement, deletion and recent swatches remain outside this field.

## Reproduction and evidence

Use the project Python as PY. In the isolated host containing the host
commit, with its base revision available, both commands passed.

```sh
"$PY" -IB tools/override_entry.py check
"$PY" -IB tests/mods/editor_controls.py
```

In the AI checkout set OPENEE64 to the linked combined host. These
focused checks passed. They only generate into the module's local output
and compile the relevant units and synthetic fixtures.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
for test in editor_controls editor_placement editor_input diplomacy_ui diplomacy_callers camera_audio clipping; do
    "$PY" -IB "tests/$test.py" || exit 1
done
for check in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
git diff --check
```

Generation reported 6,401 names, 999 handwritten and 164 installers
left out across this branch. Comparing unoptimized C calls to generated
missing bodies with the base gives 278 down to 253 distinct names,
25 removed and none added. The baseline clipping group also had 26
called left-out installers here. The native path now implements 24 and
uses panel made/closed events in place of the other two. The uncalled
retail elevation constructor and destructor installers remain left out.
Two brush callbacks share UpdateCliffs and three camera entries share
one installer. Separate missing calls for map generation, build-menu
spacing and the epoch statistics graph remain on this isolated branch.

The AI test checks real C caller reachability, C++ definitions, next
labels and host exports. ASan and UBSan exercise production functions
against instrumented objects, including nested brush restore, negative
bounds, long writeback, camera retry, message lifetime, signed IDs, empty
selection, card clipping, invalid colors, exhausted slots and an Enter
event after panel deletion.

## Still needed

No game, full build, global inventory or package run here. Validate both
editions with fresh writable scenarios. Exercise the elevation checkboxes,
west-edge brush, water, cliff textures, save/reload and undo. Check RGB
field fit and focus at both editor resolutions and after resize, repeated
tab changes and editor close. Verify formation facing, Shift queues,
Control attack moves, test-scenario return and restoration of orders.
Check water camera limits and home rotation together with the camera
module. Compare card and production counts, partial clipping and group
selection with the stock host, including cargo and other selection mods.
Custom number drawing replaces the derived count pass, so another mod
customizing that same pass needs an explicit coexistence check.
