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

The first five operations serve `dll/screens/diplomacy.c`. The form stores proportional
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

## Font and edit controls

With the same engine and commands, the follow-up to AI `0cb668a3` removed
nine called zero bodies. These were `ui_font_numbers`, `ui_font_title`,
`ui_control_change_font`, `edit_box_set_rectangle`, `edit_box_set_text`,
`edit_text`, `edit_box_set_caret`, `edit_box_tabbed_to` and `edit_box_select_text`.
The existing control rectangle setter now converts the four C coordinates
by value. The real `ds_put_edit` path exercises placement, inclusive width,
virtual font change and centering in the fixture. The font table, controls
and input state are synthetic. Live font selection, keyboard capture and
editor callbacks are unverified.

ASan/UBSan and all four repository checks passed. The strict audit exited
1 with 569 called zero bodies, down from 578. All other counts above held.

## Follow-up

The [combined pane path](a2-integration.md#pane-clipping-and-engine-work)
supersedes the retail table copy for diplomacy. The custom form, labels,
manager access and messaging remain incomplete. The separate editor tools
still need native mouse handling.
