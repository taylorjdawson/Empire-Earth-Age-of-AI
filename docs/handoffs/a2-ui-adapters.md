# Native diplomacy UI adapters

Tested on `codex/a2-ui-adapters` from AI `31965625` with OpenEE64 `7ee247d53f4ea62ec5ba29399f912d00447056f4`.
Use an already built engine checkout at that revision, set `OPENEE64` to its root
and run from the AI checkout with the project Python environment.

```sh
export OPENEE64_TARGET=macos-arm64
python -IB scripts/build/gen_openee64.py
python -IB tests/ui_adapters.py
for check in layers style spec_check settings_check; do
    python -IB "scripts/build/$check.py" || exit 1
done
python -IB scripts/build/openee64_posix.py "$OPENEE64" "$OPENEE64_TARGET" 2 --check
```

The five operations serve `dll/screens/diplomacy.c`. The form stores proportional
edges in `ds_make` and receives new design dimensions on window changes in
`ds_place`. Both `ds_open` and the stock form comparison need the UI thread's
push operation. `EEUserInterface::SwitchToForm` queues that push. The similarly
named `OpenForm` queues a swap. `ds_width` measures with a dedicated label, and
`ds_put_edit` adjusts the origin of one line after the font change.

The ASan/UBSan fixture passed using generated C declarations, the native
layout class, extracted message and text setters, and synthetic controls,
font metrics and queue. The four repository checks passed. The strict check
exited 1 with 55 IR units, 109/109 matched override references, zero ABI
conflicts, six missing targets, one unbound adapter, 578 called zero bodies,
186 called failed installers and two manual fallbacks. No link or live UI
test was attempted.

## Blocking work

Keep `ui_control_vtable_copy` unbound. Its only caller, `ds_cut_in`, copies a
fixed number of retail slots, replaces two draw entries and writes the
result back to the control. The native C++ ABI cannot promise those slots,
prefix or table length. The adjacent `ui_vt_draw_polygons` and
`ui_vt_draw_text` accessors are also missing. The mod's clip state is consumed
by the retail rendering and text paths. A native implementation needs a
typed drawing path that clips polygons and text per pane, suppresses content
under the amount editor and restores the previous clip after drawing.
Test it with scrolled rows, chat and items before removing the gate.

The custom screen also needs real construction and update paths, including
`ui_form_new`, `text_label_new`, `edit_box_set_rectangle` and
`ui_control_change_font`. These still have generated missing bodies.
An offline adapter pass cannot establish that the screen opens or renders.
