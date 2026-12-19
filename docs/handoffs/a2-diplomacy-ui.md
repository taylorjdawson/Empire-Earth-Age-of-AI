# A2 diplomacy screen and editor callers

[Issue #7](https://github.com/taylorjdawson/OpenEE64/issues/7) · [Earlier clipping work](a2-clipping.md) · [Integrated checks](a2-integration.md)

Engine `d21cca8` on `e8ed25ed` marks the main game diplomacy event for
presentation overrides. AI `ef2718be` and `2e549f2f` on `7242c578` supply
the screen adapters and the button hook. The integrated arm64 host at
`b06c037` contained the new exports. The subsequent engine handoff
through `8c94769` changed documentation only.

## Caller changes

A focused comparison of pre-optimization arm64 C calls found **19 fewer
distinct called missing bodies** and no additions. The following groups
account for all 19.

| Callers | Resolved targets |
| --- | --- |
| ds_make and editor_camera_hotkeys | ui_form_new, ui_form_get_manager, ui_form_add_press_hotkey, ui_form_set_form_update_event |
| ds_make, ds_label, ds_button, ds_make_players, ds_make_conversation, ds_text_white | text_label_new, ui_text_label_set_alignment, ui_label_text_set_transparent, ui_button_set_focused_text_color |
| ds_make and ds_pics_scale | uim_get_sb_up_normal, uim_get_sb_up_pressed, uim_get_sb_down_normal, uim_get_sb_down_pressed, uim_get_drag_bar, uim_create_bitmap_for_scaled_control, bitmap_get_x_scale, bitmap_set_xy_scale |
| ds_send_text | chat_pick_send, chat_type_send |
| hook_ds_button | eeuiemg_display_diplomacy_execute |

The label constructor is also used by ep_field_add, ep_form_add and
tf_label. Transparency serves mb_make and ui_check_box_label_yellow.
The camera hotkey path shares only the press registration adapter.
Its other event factories still need separate review.

One failed installer, patch_diplomacy_button, now has a typed override
of EEUIEMGDisplayDiplomacy::ProcessEvent and a generated next label.
EECreateMainGameEvent creates that event for the main game diplomacy
control. The host virtual table points to the marked entry. With no
hook, the setting off, no local player or failed construction, dispatch
continues to the next handler with the original UIEntity pointer and
full-width return value. The pointer stays on the calling thread, with
nested restoration. The shipped setting and retail hook are unchanged.

The only ui_form_new caller requests zero extra bytes. Native construction
rejects a retail storage extension. The form enables its initial group,
and Escape transfers its reference to AddHotKey. SetFormUpdateEvent retains
its own reference. A partially cached form stays unavailable if a later
control fails before the final index is stored. There is no partial form
recovery or teardown in this pass. Chat uses the same two stock input
messages as the game's chat controls. The existing sender temporarily
changes recipients and queues their restoration after the line.

## Reproduction and limits

Use the paired build environment with the host's entry IR retained.
From the AI root run

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB "$OPENEE64/tests/mods/diplomacy_button.py" --check-target
"$PY" -IB scripts/build/gen_openee64.py
for t in diplomacy_callers diplomacy_button diplomacy_ui ui_adapters diplomacy_edit clipping editor_input diplomacy
do
    "$PY" -IB "tests/$t.py" || exit 1
done
for t in layers style spec_check settings_check
do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All checks above passed. The button and UI sanitizer fixtures use
synthetic resources, a recording queue and a simulated factory for the
button's open path. They cover nested dispatch, repeated opens, disabled
and failed opens, group defaults, labels, event references, bitmap
scaling and chat recipient order. The focused IR check compiles the
actual C and both C++ units, checks the host entry and chat vtables,
and walks direct C calls from eight roots including the button
and edit callback. It found no reachable direct missing
bodies. Indirect dispatch, rendering and runtime lifetime still require
verification.

The coordinator owns the combined strict check and module build. No
game or module load ran here. Verify real form creation, Esc and close,
resize, repeated opens, scrolling, edit focus and the stock fallback.
Exercise editor labels and hotkeys, then verify recipient selection,
delivery and restoration on matching peers before drawing LAN conclusions.
