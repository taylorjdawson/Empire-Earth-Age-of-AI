# Native editor placement, palette and undo

AI `93ae3790b3fc47387e9112275fd53e7da642ce50` on `93115941` pairs with
engine `1b31a4a3284b0065327db328290e923947bb7f9c` on `7ee717cf`.
Offline arm64 checks used the coordinator's combined host linked at
`e534608a204aa8df147c42b38c2665bf58c9f3c8`, which includes these entries.
The integration checkout advanced to `9f2700f` during the checks.

## Scope

* The engine adds 18 simulation entries. The mod binds 21 including
  existing place-unit, delete-unit and minimap entries. The action hooks
  cover blank and random maps, place unit/wall/gate, delete, move, rotate,
  paint area/elevation/mountains/terrain and undo/redo. The other seven
  cover the minimap rectangle, editor preview, quick read, map color
  table, terrain rectangle, its color pass and ambient placement.
  Editor preview has two callers. Normal game placement still uses the
  unwrapped function. The original routines remain the fallback.
* Unit and terrain panels register through host events. The mod registers
  close before creation. The editor detaches module controls before the
  close callback deletes them. A prior listing veto stays in effect.
  A UIEditBox subclass calls stock keyboard and mouse methods and keeps
  their return values. The form index crosses by value with bounds checks.
  There is no retail vtable copy or vector end-pointer edit.
* The preview takes the recursive ghost lock, scopes a one-item vector
  around stock preview for block placement, then restores the original
  vector and fits and places the remaining ghosts. Undo hotkeys enqueue
  actual actions. Undo deletion uses an immediate constructor and the
  stock delete body directly so it cannot enqueue a second deletion.
  Recreated units keep a reference until ID reconciliation or reset.
* Palette sets keep the engine's unsigned long indices even on LP64.
  New registrations copy 32-bit indices by value. Custom types use
  constructed table objects and the engine's list and vector methods.
  TPAL parsing now reads the record before passing its length. Native
  filters call mesh setters directly. The native list omits the new-item
  sentinel because the color dialog is unavailable on macOS.
* A local scan of unoptimized ageofai.c LLVM direct calls against
  generated missing bodies fell from 374 distinct targets to 330, with
  44 removed and none added. This is a scoped comparison. The combined
  strict inventory and runtime results belong to integration.

## Offline evidence

Use the project Python as PY. From the paired engine checkout run

```sh
"$PY" -IB tools/override_entry.py check
"$PY" -IB tests/mods/editor_placement.py
```

Both passed. The engine fixture needs the base commit in git history.
It compares the 14 Virtual4 bodies and quick read with stock, checks the
brush and palette forwarding changes, compiles marked units for arm64,
checks 20 simulation signatures and checks preview and quick-read callers
in the base and expansion sources.

From this AI checkout, with OPENEE64 pointing at the built combined host,
run

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
for check in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$check.py" || exit 1
done
for test in editor_placement editor_input camera_audio diplomacy_ui diplomacy_callers; do
    "$PY" -IB "tests/$test.py" || exit 1
done
```

All passed. Generation reported 6,405 names, 908 handwritten bindings and
190 installers left out on this branch. The editor test checks the
reachable direct calls from the scoped C callbacks, compiles the mod C
unit and five handwritten/generated C++ units to LLVM, and checks the
21 definitions, next labels and host/base exports. ASan and UBSan fixtures
exercise a 2 by 3 block at the map edge, preview restoration even during
unwinding, posted action ownership, immediate deletion, unit diffs and
ID reconciliation, panel registration failure, reopen and prior list veto,
palette disabled/enabled behavior, duplicate sets, a high LP64 index,
TPAL truncation and round trip, and list selection after removal.
The fixtures use instrumented objects and synthetic data.

## Remaining work

* No live game, full build, package, global gate or LAN test in this
  slice. Exercise both editions with a disposable editor profile.
  Check repeated tab switches and close/reopen, resolution changes,
  search and keyboard focus, moving and stationary blocks, wall/gate
  preview, placement and deletion across owners, and rapid Ctrl-Z/Y.
  Verify stock and filtered brushes, minimap and shoreline redraw,
  scenario test and return, and map changes with pending undo records.
  Measure large-map undo snapshots and frame time during strokes.
* Undo remains lossy. Recreated units can have different IDs and lose
  cargo and orders. Test delayed creation and rapid undo before a tick.
  Preview and list fixtures cannot prove real thread and UI lifetimes.
* The Win32 color dialog, elevation panel controls and cliff/water
  interception remain unavailable. The palette reports each group
  separately. Test real scenario persistence after save integration.
  The standalone branch lacks the save and load adapters. The
  [integrated map work](a2-map-persistence.md) supplies them. An in-memory TPAL round trip does not
  establish persistence across save/reload.
* Separate editor command drag/order hooks, editor camera patching,
  random-map creation helpers and custom renderer ghost records remain
  outside this slice. Native panel events replace the retail unit and
  terrain constructor/destructor installers in the caller paths.
  Preserve the strict checks for all remaining gaps.
