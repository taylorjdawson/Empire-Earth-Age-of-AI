// Real native diplomacy layout and control clip setter over synthetic controls.
#include <cassert>
#include <cmath>
#define LLE_API
#define internal static
#define EE_MOD_NATIVE
#include "lle/UIPaneClip.h"
#include "api/layer.h"

struct UIControl {
    struct { float mLeft, mTop, mRight, mBottom; } mRectangle{};
    UIPaneClip mPaneClip;
    unsigned dirties = 0;
    void SetDirty(bool b) { assert(b); ++dirties; }
#include "control.inc"
};
#include "clip.inc"
#include "panes.inc"
struct {
    ds_pane pane[DS_PANES];
    struct { ee_ui_control *button, *cell[DS_COLS]; } row[DS_ROWS];
    struct { ee_ui_control *who, *res, *amt, *del, *ul[3], *txt[DS_SEGS]; } tr[DS_OFFER];
    ee_ui_control *chat[DS_CHAT], *pal[DS_PAL], *card, *in_accept, *in_reject, *in_counter;
    struct { bool open; float rc[4]; ee_ui_control *box[2]; } amt;
} g_ds;
static float ds_px(float n) { return n * 1.5f; }
#include "screen.inc"

int main()
{
    UIControl row, cell, chat, item, link, button, editor, outside;
    auto as = [](UIControl& c) { return layer::as<ee_ui_control*>(&c); };
    g_ds.row[DS_ROWS-1].button = as(row);
    g_ds.row[0].cell[DS_NAME] = as(cell);
    g_ds.chat[DS_CHAT-1] = as(chat);
    g_ds.pal[DS_PAL-1] = as(item);
    g_ds.tr[DS_OFFER-1].ul[2] = as(link);
    g_ds.tr[0].txt[DS_SEGS-1] = as(outside);
    g_ds.in_accept = as(button);
    g_ds.amt.box[0] = as(editor);
    g_ds.pane[DS_P_ROWS] = {10.25f, 70, 30, 110};
    g_ds.pane[DS_P_CHAT] = {90, 180, 40, 120};
    g_ds.pane[DS_P_ITEMS] = {200, 270, 30, 110};
    ds_pane& p = g_ds.pane[DS_P_ROWS];
    p.pos = 18; p.total = 120; p.shown = 80;
    assert(ds_pane_shows(&p, 30-ds_pane_off(&p), 50-ds_pane_off(&p)));
    assert(!ds_pane_shows(&p, 0, 24) && !ds_pane_shows(&p, 116, 135));
    p.back = true;
    assert(ds_pane_off(&p) == 22);
    for (int i = 0; i < DS_PANES; ++i) ds_cut_controls(i);
    assert(row.mPaneClip == UIPaneClip({5,24,76,116,true}) && row.mPaneClip == cell.mPaneClip);
    assert(item.mPaneClip == UIPaneClip({194,24,276,116,true}));
    auto original = chat.mPaneClip;
    assert(original == UIPaneClip({84,34,186,126,true}));
    assert(!editor.mPaneClip.mEnabled);
    ds_cut_controls(DS_P_CHAT);
    assert(chat.dirties == 1);
    g_ds.amt = {true, {90, 60, 180, 94}, {as(editor), nullptr}};
    chat.mRectangle = button.mRectangle = {92, 54, 100, 70};
    outside.mRectangle = {92, 94, 100, 110};
    link.mRectangle = {92, 100, 110, 101};
    ds_cut_controls(DS_P_CHAT);
    UIPaneClip empty{0,0,0,0,true};
    assert(chat.mPaneClip == empty && button.mPaneClip == empty && link.mPaneClip == empty);
    assert(outside.mPaneClip == original && !editor.mPaneClip.mEnabled);
    assert(row.dirties == 1 && item.dirties == 1);
    g_ds.amt.open = false;
    ds_cut_controls(DS_P_CHAT);
    assert(chat.mPaneClip == original && link.mPaneClip == original && chat.dirties == 3);
    g_ds.pane[DS_P_CHAT].bottom = 90;
    ds_cut_controls(DS_P_CHAT);
    assert(chat.mPaneClip.mBottom == 96);
}
