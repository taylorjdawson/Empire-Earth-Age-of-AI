# A2 diplomacy pane clipping and keyboard

Engine `1127a6b` on `a1508130` pairs with AI `cbdedc89` on
`8b9f2ddf` and the keyboard follow-up here. Rebuild the engine and all
consumers together. The pending and copied clip fields change the layout
of UIControl and derived classes. [Integration](a2-integration.md) moved SetPaneClip out of line.
Use the integrated host for the current fixture. The commands below
describe the isolated branch before integration.

## Drawing and input

Diplomacy assigns window bounds to player rows, chat (including treaty
links and buttons) and item controls after placement. Opening or closing
the amount editor reapplies the chat bounds. Overlapping content gets
an empty clip while the editor itself stays outside the pane.

UIControl snapshots bounds in CopyData. UIForm scopes the copied bounds
around polygon and text dispatch, preserving nested intersections and
restoring the prior state even on early exit. The control still runs its
draw callback. The DX7 path crops rectangular solid and textured UI
quads after mapping and adjusts UVs. Window text intersects its mapped
bounds with the clip before drawing. Arbitrary polygon clipping is out
of scope.

The single-line chat and two amount controls now use a UIEditBox subclass.
It samples Enter before stock UpdateKeyboard, then invokes the shared
submit logic and preserves the native long result. The retail path still
uses its original slots. Missing edit font leaves the form index unchanged.

## Offline evidence

Use the project Python as PY, a built engine as OPENEE64 and matching
source as CLIP_ENGINE. The isolated run generated against the existing
arm64 build at a1508130 and used 1127a6b for the new headers and tests.

```sh
export OPENEE64_TARGET=macos-arm64
"$PY" -IB scripts/build/gen_openee64.py
"$PY" -IB "$CLIP_ENGINE/tests/mods/pane_clip.py"
OPENEE64="$CLIP_ENGINE" "$PY" -IB tests/clipping.py
OPENEE64="$CLIP_ENGINE" "$PY" -IB tests/ui_adapters.py
"$PY" -IB tests/diplomacy_edit.py
for t in layers style spec_check settings_check; do
    "$PY" -IB "scripts/build/$t.py" || exit 1
done
```

All four ASan/UBSan fixtures passed with synthetic controls and input.
They cover nested restore, mapped and unmapped geometry, UV and text
bounds, scrolling, editor overlap, repeated Enter, both amount boxes,
callback ordering and full-width status. All four source checks passed.
The three changed engine translation units passed arm64 syntax checks.

Focused arm64 LLVM IR checks of ageofai.c and api/ui.cpp found calls to
both native_ui_pane_clip and native_diplomacy_edit. The generator refuses
ui_control_vtable_copy (one fewer unbound adapter), ui_vt_draw_polygons
and ui_vt_draw_text. The two draw helpers and ui_enter_key_pressed no
longer have native calls (three fewer called missing bodies). Other
screens still call edit_box_line_new and edit_box_vtable_copy. No new
engine marks or installer changes. No global inventory run in this branch.

## Remaining work

Direct missing calls from ds_ functions in this isolated tree include

* ui_form_new, ui_form_get_manager, ui_form_add_press_hotkey,
  ui_form_set_form_update_event, text_label_new, ui_text_label_set_alignment,
  ui_label_text_set_transparent and ui_button_set_focused_text_color
* bitmap_get_x_scale, bitmap_set_xy_scale, uim_create_bitmap_for_scaled_control,
  uim_get_drag_bar and the four uim_get_sb_{up,down}_{normal,pressed} getters
* input_mouse, mouse_wheel_notches, chat_pick_send and chat_type_send
* game_window and window_get_width/height, supplied separately by camera-audio

The patch_diplomacy_button installer remains unresolved. Verify the combined
build and module load, real screen creation, scrolling and text at multiple
window scales, amount overlap on open and close, keyboard focus and actual
chat delivery. No game, GPU, binary parity or paired session was run here.
