// THE AGE OF AI MAP'S OPTIONS (the player 2026-11-25: the mod's map type one entry, "Age of AI", its options in a
// dialog, with "a preview ... to give a rough idea what the setting will produce"): [random_map]'s keys, a dropdown
// each - their values those of the row (rows.h), each shown by its word map_v_<name> (language.eeai), the label its
// key's word - and beside them the map they make (mapgen_preview), made anew at each change. The scenario editor's
// Create Map with that type asks for them first (editor_undo.c's hook of EESEACreateRandomMap.run): its size and the
// seed are chosen by then, so the preview is the map OK makes (mapgen_preview: how alike) - for
// as many players as the editor has. New seed draws another (the editor's own, as its panel's Random does; the made
// map takes it). OK makes the map with them, Cancel no map and the options as they were. What OK takes is kept -
// g_set for the maps to come, and the file: the player's ageofai.ini, a test's own ini ([autotest] overrides a row by
// its name; the test's ageofai.ini is the repository's shipped one, never written). A modal dialog over the game in
// its look (game_dialog.c). The game setup screen's options button opens it too (mapgen_button.c md_open_setup).
#ifdef _WIN32
#define MD_FIRST MG_OPT_FIRST
#define MD_ROWS MG_OPTS
// the controls' ids: a row's and a group's ranges 200 apart. The labels were at 230 until 2026-11-30: the hill lands'
// rows made 33, the last three dropdowns took the first labels' ids, the last labels the preview's and New seed's,
// and the layout moved the wrong controls (the player: "the map creation dialog is completly broken")
#define MD_PREVIEW 101
#define MD_RESEED 102
#define MD_SEED 103     // the seed: a field to type it in
#define MD_KEEP 104
#define MD_SCROLL 105   // the options' scrolling: a window as wide as its bar, as high as the band (md_size)
#define MD_COMBO 200    // + the row: its dropdown
#define MD_LABEL 400    // + the row: its label
#define MD_HEAD 600     // + the group: its heading
_Static_assert(MD_ROWS <= MD_LABEL - MD_COMBO && MD_ROWS <= MD_HEAD - MD_LABEL && SETTING_GROUP_N <= 200, "the map options' control ids overlap");
#define MD_MIN_CY 200   // the least height in units the font is fitted to: more rows than the game's window has room for scroll
#define MD_TAIL 5       // units under the rows' end: the dialog's bottom edge (the buttons right, under the preview)
#define MD_ROOM 85      // the most of the game's window's height the dialog takes, percent (the player 2026-11-29: "in the
                        // games menu its taking the whole screen height alredy")
#define MD_CX 450       // its width in units (the dropdowns 140 wide: "2 Nahrung, 2 Gold & Eisen, 1 Stein")
#define MD_POINTS 9     // its font's size at the game's picture 1:1; the dialog's height then about 563 pixels with
                        // the title bar to 271 units (13 rows, measured), its width 755 to 428: md_open
#define MD_DONE (WM_APP + 1)   // the preview's worker is done
// THE GROUPS (the player 2026-11-28: "maybe time for some grouping, for a start: a "Forests" label spanning the whole
// width, "Amount" label and its dropbox, "Rain influence" label and its box ... elements of the same section should
// have no margin to each other"): a heading across the options' column (its word map_group_<name>), the group's rows
// under it with no gap between them - a row's label its key's word, said within the group (map_forests: Amount). A
// row outside a group 17 units from the next, as before; a group's rows in [random_map]'s order, first .. last.
// (the player, of the next ones: "group climate and water like that - climate should probably titled temperature
// since climate is the overall topic": the climate's own rows Temperature, Temperature range, Temperature zones)
// The groups are random_map.cs's (the player 2026-11-29: "the setting app understands the settings cs sections
// automaticly, maybe the map window should do the same? dubclasses as sections for example"): a class in the section
// a group, its keys its rows (rows.h SETTING_GROUPS) - ageofai_config.exe shows the same ones
internal int g_md_group[SETTING_GROUP_N], g_md_groups = -1;   // the groups of [random_map]: k_setting_groups' index
internal int md_groups(void) {
    if (g_md_groups < 0) {
        g_md_groups = 0;
        for (int g = 0; g < SETTING_GROUP_N; g++)
            if (k_setting_groups[g].first >= MD_FIRST && k_setting_groups[g].first <= MG_OPT_LAST) g_md_group[g_md_groups++] = g;
    }
    return g_md_groups;
}
#define MD_GROUP(k) (&k_setting_groups[g_md_group[k]])
internal int md_group_of(int row) {   // -1: none
    for (int k = 0; k < md_groups(); k++)
        if (MD_FIRST + row >= MD_GROUP(k)->first && MD_FIRST + row <= MD_GROUP(k)->last) return k;
    return -1;
}
internal uint8_t g_md_fold[SETTING_GROUP_N > 0 ? SETTING_GROUP_N : 1];   // a group folded (by k_setting_groups' index): kept while the game runs
// THE STARTING RESOURCES' PRESET (the player 2026-11-30: "id like it back with an added custom option, the other
// fields only apear when custom is selected"): a start's own rows (map_start_forage ...) shown only while
// map_start_resources is custom - its dropdown's choice (md_proc)
internal int g_md_custom;
internal int md_is_custom(int v) {
    char name[40];
    setting_choice_name(k_settings[SETTING_map_start_resources].choices, v, name, sizeof name);
    return !strcmp(name, "custom");
}
internal int md_hidden(int row) {   // (the six counts, map_start_forage .. forests)
    return !g_md_custom && MD_FIRST + row >= SETTING_map_start_forage && MD_FIRST + row <= SETTING_map_start_forests;
}
// where the rows and the headings go, top down from top: a row outside a group pitch from the next; a group's heading
// and rows tight apart (a dropdown's height), its last row's gap after it -> where the next would go (the buttons).
// folds: a folded group's heading alone, the gap after it, its rows -1 (not shown); a row hidden (md_hidden) -1 too
internal int md_place(int top, int pitch, int tight, int *row_y, int *head_y, int folds) {
    int y = top;
    for (int i = 0; i < MD_ROWS; i++) {
        int k = md_group_of(i), folded = folds && k >= 0 && g_md_fold[g_md_group[k]], gone = folded || (folds && md_hidden(i));
        int last = k < 0 || MD_FIRST + i == MD_GROUP(k)->last;
        if (k >= 0 && MD_FIRST + i == MD_GROUP(k)->first) { head_y[k] = y; y += folded ? pitch : tight; }
        row_y[i] = gone ? -1 : y;
        if (!gone) y += last ? pitch : tight;
        else if (!folded && last) y += pitch - tight;   // (the group's gap after it all the same)
    }
    return y;
}
// a preview made by a worker (md_render): the map's whole steps, 0.75 s on a Titanic map - on the dialog's thread
// it froze the dialog at each choice
struct md_job {
    HWND d;
    int n, np, side, ok;
    uint32_t seed, *px;
    char what[200];
    double ms;
};
internal struct {
    int result;
    int n, np;          // the map's tiles a side and players
    uint32_t seed;      // the map's seed (the editor's, or a new one drawn here)
    int was[MD_ROWS];   // the options as they were: Cancel puts them back
    uint32_t *px;       // the preview's picture, side x side
    int side;
    int setup;          // asked on the game setup screen (mapgen_button.c): the seed an example, "play this map" offered -
                        // 2: greyed, the setup's map not revealed (the map's seen in the preview: a game on it knows it)
    int keep;           // ... and ticked
    HANDLE worker;      // the preview being made (job), NULL none
    int dirty;          // a choice changed meanwhile: made anew once it is done
    struct md_job job;
    HFONT bold;         // the headings' (the dialog's font, bold)
    int top, pitch, tight, band;   // the options' band in pixels (md_size): its top, a row's pitch outside a group and in
                                   // one, its height
    int scroll, wheel;  // how far the band is scrolled (pixels); the wheel's turn not yet a pixel (x WHEEL_DELTA)
    int bar_x;          // where the game's bar goes (md_size): in the gap between the dropdowns and the preview
    int most;           // the scroll's most: what lies below the band (md_layout)
    HWND view, rows;    // the band's pane (it clips) and the rows' pane in it (the scroll moves it): md_size
    int lx, lw, cx, hw; // in them: the labels' left and width, the dropdowns' left, the headings' width
} g_md;

// a label's word, a space in: off its box's edge (the caller copies it before the next)
internal int *md_value(int row) { return (int *)((uint8_t *)&g_set + k_settings[MD_FIRST + row].off); }
internal HWND md_ctl(HWND d, int id) {   // a control: the dialog's, else the rows' pane's (a row, a heading)
    HWND c = GetDlgItem(d, id);
    return c || !g_md.rows ? c : GetDlgItem(g_md.rows, id);
}
// A NUMBER'S ROW (the starting resources' counts; the player 2026-12-05: "a dropbox that also acapts typing in? (and
// red text if the value cant be parsed)"): its dropdown lists the row's range (a long one a list of its own: md_list)
// and takes a number typed in its field. Text that is no whole number in the range is red (the palette's mistake colour, ageofai_config.exe's) and not taken:
// the preview keeps the last good one, OK is refused while one is (the field gets the focus)
internal int md_is_number(int row) { return k_settings[MD_FIRST + row].kind != SETK_CHOICE; }
internal uint8_t g_md_bad[MD_ROWS];
// A named value ([value_name]: the citizens' per_player) is the list's first line, by its word (map_v_<name>), and
// taken typed as the word or the name
internal const wchar_t *md_named(int row, int *v) {   // the row's named value's word (*v the value), NULL none
    char key[48];
    const char *name = setting_value_name(&k_settings[MD_FIRST + row], v);
    if (!name) return NULL;
    snprintf(key, sizeof key, "map_v_%s", name);
    return word_w(key);
}
// A number whose range is too long to list has a list of its own; any other in the range typed in (the player
// 2026-12-06: "reduce the citezen dropdown to 1,2,3,4,5,10,15,20 and allow manual number up to 100")
internal const struct { int row, n, v[12]; } k_md_lists[] = { { SETTING_map_start_citizens, 8, { 1, 2, 3, 4, 5, 10, 15, 20 } } };
internal int md_list(int row, int k, int *v) {   // the row's list's k-th number -> 1, *v; 0 past its end
    const struct setting_row *r = &k_settings[MD_FIRST + row];
    for (int i = 0; i < (int)(sizeof k_md_lists / sizeof *k_md_lists); i++)
        if (k_md_lists[i].row == MD_FIRST + row) {
            if (k >= k_md_lists[i].n) return 0;
            *v = k_md_lists[i].v[k];
            return 1;
        }
    if (k > r->b - r->a) return 0;   // (else its whole range)
    *v = r->a + k;
    return 1;
}
internal void md_number_text(int row, int v, wchar_t *t, int cap) {   // a number's field as the dialog shows it
    int named;
    const wchar_t *w = md_named(row, &named);
    if (w && v == named) lstrcpynW(t, w, cap);
    else _snwprintf(t, (size_t)cap, L"%d", v);
}
internal int md_number(HWND d, int row, int *v) {   // the field's number -> 1, *v; 0 none in the row's range
    const struct setting_row *r = &k_settings[MD_FIRST + row];
    wchar_t t[48] = L"", *end;
    char name[48];
    int named;
    const wchar_t *w = md_named(row, &named);
    GetWindowTextW(md_ctl(d, MD_COMBO + row), t, 48);
    WideCharToMultiByte(CP_ACP, 0, t, -1, name, sizeof name, NULL, NULL);
    if (w && (!lstrcmpiW(t, w) || !lstrcmpiA(name, setting_value_name(r, NULL)))) { *v = named; return 1; }
    long n = wcstol(t, &end, 10);
    while (*end == L' ') end++;
    if (end == t || *end || ((n < r->a || n > r->b) && !(w && n == named))) return 0;
    *v = (int)n;
    return 1;
}
// a choice's dropdown that is red (g_md_bad: a start its layout can't have) - theme.c's look of a field, set while
// the dialog is open
internal int md_field_look(HWND c, COLORREF *text, COLORREF *bk) {
    int id = GetDlgCtrlID(c);
    if (id < MD_COMBO || id >= MD_COMBO + MD_ROWS || md_is_number(id - MD_COMBO) || !g_md_bad[id - MD_COMBO]) return 0;
    *text = g_pal.text_mistake;
    *bk = g_pal.field;
    return 1;
}
internal int md_check(HWND d, int row) {   // a number's field read again: red or not -> 1 a good one
    int v, good = md_number(d, row, &v);
    if (g_md_bad[row] != !good) {
        g_md_bad[row] = (uint8_t)!good;
        COMBOBOXINFO ci = { .cbSize = sizeof ci };
        if (GetComboBoxInfo(md_ctl(d, MD_COMBO + row), &ci) && ci.hwndItem) InvalidateRect(ci.hwndItem, NULL, TRUE);
    }
    return good;
}

internal RECT md_rect(HWND d, int id) {   // a control's place in the dialog's client area
    RECT r;
    GetWindowRect(md_ctl(d, id), &r);
    MapWindowPoints(NULL, d, (POINT *)&r, 2);
    return r;
}
// a pane (the band's, the rows'): the painting under it as under the dialog's controls (theme_under: a THEME_PANE),
// what its children tell their parent the dialog's
internal LRESULT CALLBACK md_pane_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_ERASEBKGND: {
        RECT r;
        GetClientRect(w, &r);
        theme_under((HDC)wp, w, &r);
        return 1;
    }
    case WM_COMMAND: case WM_DRAWITEM: case WM_MEASUREITEM: case WM_NOTIFY: case WM_MOUSEWHEEL:
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORBTN:
        return SendMessageW(GetAncestor(w, GA_ROOT), msg, wp, lp);
    }
    return DefWindowProcW(w, msg, wp, lp);
}

// THE SCROLLING AND THE FOLDING (the player 2026-11-29: "build it now, with the folding headings too, than we can
// split stuff like the starting resources up witout worry"): the options lie in a band from the top to the buttons -
// as high as they are with every group open where the game's window has room, else as high as the window lets the
// dialog be, the font at its full size (it shrank to fit the height before: 8 points at 800 x 600). The band scrolls
// by whole rows - the game's scrollbar right of the dropdowns, the wheel anywhere in the dialog, over a closed dropdown
// too (which would change its choice) -, a row the band's edge cuts hidden. A click on a heading folds its group to the
// heading alone and opens it again. The dialog keeps its height whatever is folded: nothing moves but what is below.
//
// the dialog at its height, the band's place, OK and Cancel at the bottom (md_open's template has every row open; a
// dropdown in the game's look is taller than the template's at a large font: theme_control - md_place in pixels),
// centred over the game's window again; the preview a square as wide as its column where the height lets it, New
// seed and the seed's field (as tall as the button) right under it
internal void md_size(HWND d) {
    RECT unit = { 0, 8, 4, 17 }, tail = { 0, 0, 4, MD_TAIL }, foot = { 0, 0, 4, 22 }, least = { 0, 0, 4, MD_MIN_CY }, gap = { 0, 0, 4, 4 };
    MapDialogRect(d, &gap);
    MapDialogRect(d, &unit);
    MapDialogRect(d, &tail);
    MapDialogRect(d, &foot);
    MapDialogRect(d, &least);
    RECT c0 = md_rect(d, MD_COMBO), cl, w, oc, ow;
    g_md.top = unit.top; g_md.pitch = unit.bottom; g_md.tight = c0.bottom - c0.top;
    int row_y[MD_ROWS], head_y[SETTING_GROUP_N > 0 ? SETTING_GROUP_N : 1];
    int end = md_place(g_md.top, g_md.pitch, g_md.tight, row_y, head_y, 0);   // every group open
    GetClientRect(d, &cl);
    GetWindowRect(d, &w);
    int frame = w.bottom - w.top - cl.bottom, high = end + tail.bottom;
    HWND o = GetWindow(d, GW_OWNER);
    if (o && GetClientRect(o, &oc) && high > oc.bottom * MD_ROOM / 100 - frame)
        high = oc.bottom * MD_ROOM / 100 - frame > least.bottom ? oc.bottom * MD_ROOM / 100 - frame : least.bottom;
    int by = high - foot.bottom;   // OK's and Cancel's top
    g_md.band = high - tail.bottom - g_md.top;
    int delta = by - md_rect(d, IDOK).top;
    static const int below[] = { MD_KEEP, IDOK, IDCANCEL };
    for (unsigned k = 0; delta && k < sizeof below / sizeof *below; k++) {
        RECT r = md_rect(d, below[k]);
        SetWindowPos(GetDlgItem(d, below[k]), NULL, r.left, r.top + delta, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
    }
    RECT p = md_rect(d, MD_PREVIEW), f = md_rect(d, MD_RESEED), s = md_rect(d, MD_SEED);
    int fh = f.bottom - f.top, room = by - 2 * gap.bottom - fh - p.top, side = p.right - p.left < room ? p.right - p.left : room;
    SetWindowPos(GetDlgItem(d, MD_PREVIEW), NULL, 0, 0, p.right - p.left, side, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE);
    SetWindowPos(GetDlgItem(d, MD_RESEED), NULL, f.left, p.top + side + gap.bottom, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
    HWND e = GetDlgItem(d, MD_SEED);   // the field as high as its text and frame, beside the button's middle: a field's
    HDC dc = GetDC(e);                 // single line keeps to its top
    HFONT of = (HFONT)SelectObject(dc, (HFONT)SendMessageW(e, WM_GETFONT, 0, 0));
    TEXTMETRICW tm;
    int eh = GetTextMetricsW(dc, &tm) ? tm.tmHeight + 2 * GetSystemMetrics(SM_CYEDGE) + 2 * theme_px(2) : fh;
    SelectObject(dc, of);
    ReleaseDC(e, dc);
    if (eh > fh) eh = fh;
    SetWindowPos(e, NULL, s.left, p.top + side + gap.bottom + (fh - eh) / 2, p.right - s.left, eh, SWP_NOZORDER | SWP_NOACTIVATE);
    int y = w.top - delta / 2;
    if (o && GetWindowRect(o, &ow)) y = (ow.top + ow.bottom - (frame + high)) / 2;
    SetWindowPos(d, NULL, w.left, y, w.right - w.left, frame + high, SWP_NOZORDER | SWP_NOACTIVATE);
    HWND bar = GetDlgItem(d, MD_SCROLL);   // in the gap between the dropdowns and the preview
    int bw = g_gl.on ? theme_sb_width(bar) : GetSystemMetrics(SM_CXVSCROLL);
    g_md.bar_x = c0.right + (p.left - c0.right - bw) / 2;
    SetWindowPos(bar, NULL, g_md.bar_x, g_md.top, bw, g_md.band, SWP_NOZORDER | SWP_NOACTIVATE);
    // the panes: the band's (it clips the rows at its edges) and the rows' in it, as wide as the column to the bar;
    // the rows, labels and headings into the rows' pane (their x as in the dialog: the panes start at its left)
    RECT l0 = md_rect(d, MD_LABEL);
    g_md.lx = l0.left; g_md.lw = l0.right - l0.left; g_md.cx = c0.left; g_md.hw = c0.right - l0.left;
    // the band and the bar on the painting darkened, a margin left of the labels only (the player, of one round them
    // all: "remove the margin except to the left") - the player 2026-11-29: "make the label fully transparent and give
    // the whole scrollable area an half transparent dark backround like the labels had": the labels' ground is the
    // same darkened copy, no box of theirs to see
    RECT area = { g_md.lx - theme_px(6), g_md.top, g_md.bar_x + bw, g_md.top + g_md.band };
    theme_dim_area(d, &area);
    static int registered;
    if (!registered) {
        WNDCLASSW wc = { 0 };
        wc.lpfnWndProc = md_pane_proc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = L"AgeOfAIMapPane";
        registered = RegisterClassW(&wc) != 0;
    }
    // (the band's pane composited: it and all in it painted off screen, then shown at once - the player 2026-11-29:
    // "when dragging the scrollbar with my mouse the transparent parts flicker": the ball's drag scrolls a pixel at a
    // time, and each step showed the pane's ground, then each label's box and its text, one after another. The
    // dialog itself isn't: composited, Windows' bar showed through the game's and the seed's field flickered)
    g_md.view = CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_NOPARENTNOTIFY | WS_EX_COMPOSITED, L"AgeOfAIMapPane", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                                0, g_md.top, g_md.bar_x, g_md.band, d, NULL, GetModuleHandleW(NULL), NULL);
    g_md.rows = g_md.view ? CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_NOPARENTNOTIFY, L"AgeOfAIMapPane", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
                                            0, 0, g_md.bar_x, g_md.band, g_md.view, NULL, GetModuleHandleW(NULL), NULL) : NULL;
    if (!g_md.rows) return;   // (no window: the rows stay the dialog's, unscrolled)
    SetPropA(g_md.view, THEME_PANE, (HANDLE)1);
    SetPropA(g_md.rows, THEME_PANE, (HANDLE)1);
    for (int i = 0; i < MD_ROWS; i++) {
        SetParent(GetDlgItem(d, MD_COMBO + i), g_md.rows);
        SetParent(GetDlgItem(d, MD_LABEL + i), g_md.rows);
    }
    for (int k = 0; k < md_groups(); k++) SetParent(GetDlgItem(d, MD_HEAD + k), g_md.rows);
}

// the rows' pane at the scroll and painted now (whole: its pixels not copied - the painting under the rows stays
// where it is, the rows move over it), the bar's range and place
internal void md_scrolled(HWND d) {
    if (g_md.rows) {
        SetWindowPos(g_md.rows, NULL, 0, -g_md.scroll, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOCOPYBITS);
        RedrawWindow(g_md.view, NULL, NULL, RDW_UPDATENOW | RDW_ALLCHILDREN);
    }
    HWND bar = GetDlgItem(d, MD_SCROLL);
    SCROLLINFO si = { sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS, 0, g_md.most + g_md.band - 1, (UINT)g_md.band, g_md.scroll, 0 };
    if (g_md.most > 0) {   // (shown first: the game's bar follows a visible one's range)
        ShowWindow(bar, SW_SHOWNA);
        SetScrollInfo(bar, SB_VERT, &si, TRUE);
        // the game's bar lies right of the window's client area (theme_sb_place), which is narrower by Windows' bar
        // and by the game's wider one only where its frame was measured with it (16 points: 18 pixels left, the bar
        // 18 pixels into the preview): the window moved so that the bar is at bar_x
        RECT hc, hw = md_rect(d, MD_SCROLL);
        GetClientRect(bar, &hc);
        if (hw.left + hc.right != g_md.bar_x)
            SetWindowPos(bar, NULL, g_md.bar_x - hc.right, hw.top, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
        // and drawn at the new position: SetScrollInfo is no message - the game's bar follows the window's messages
        // (theme_sb_after), its ball dragged and its knots draw it themselves, the wheel and the Tab key didn't (the
        // player 2026-11-29: "when scroling with the mouse the scrollbar position dosnt get updated")
        if (g_gl.on) theme_sb_sync(bar);
    } else ShowWindow(bar, SW_HIDE);
}

// the rows and headings at their places in the rows' pane for the folds, the pane as high as they are (the scroll
// 0 .. what lies below the band at most) - a folded group's rows hidden, the focus off a hidden dropdown onto the
// first shown. The player 2026-11-29: "right now the scrollbar only does full step, is it possible to allow smoth
// scrolling?" - by pixels, a row the band's edge cuts cut; then "its laggy, and the top and bottom arent fully cut
// off, cauing dirty draws and flicker": the rows had been the dialog's, each moved and cut (a window region) at each
// step and the column painted again - now they are a pane's that the band's pane clips, a step moves that one window
internal void md_layout(HWND d) {
    int row_y[MD_ROWS], head_y[SETTING_GROUP_N > 0 ? SETTING_GROUP_N : 1], first = -1;
    int base = g_md.rows ? 0 : g_md.top, content = md_place(base, g_md.pitch, g_md.tight, row_y, head_y, 1) - base;
    g_md.most = g_md.rows && content > g_md.band ? content - g_md.band : 0;
    if (g_md.scroll > g_md.most) g_md.scroll = g_md.most;
    if (g_md.scroll < 0) g_md.scroll = 0;
    int t = g_md.tight;
    HDWP dw = BeginDeferWindowPos(2 * MD_ROWS + md_groups());
    for (int i = 0; i < MD_ROWS && dw; i++) {
        int show = row_y[i] >= 0, y = show ? row_y[i] : 0;
        UINT how = SWP_NOZORDER | SWP_NOACTIVATE | (show ? SWP_SHOWWINDOW : SWP_HIDEWINDOW);
        dw = DeferWindowPos(dw, md_ctl(d, MD_COMBO + i), NULL, g_md.cx, y, 0, 0, how | SWP_NOSIZE);
        if (dw) dw = DeferWindowPos(dw, md_ctl(d, MD_LABEL + i), NULL, g_md.lx, y, g_md.lw, t, how);
        if (show && first < 0) first = i;
    }
    for (int k = 0; k < md_groups() && dw; k++)
        dw = DeferWindowPos(dw, md_ctl(d, MD_HEAD + k), NULL, g_md.lx, head_y[k], g_md.hw, t, SWP_NOZORDER | SWP_NOACTIVATE);
    if (dw) EndDeferWindowPos(dw);
    if (g_md.rows) SetWindowPos(g_md.rows, NULL, 0, 0, g_md.bar_x, content > g_md.band ? content : g_md.band, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOMOVE);
    HWND f = GetFocus();
    if (f && !IsWindowVisible(f) && first >= 0 && (GetParent(f) == d || GetParent(f) == g_md.rows))
        SendMessageW(d, WM_NEXTDLGCTL, (WPARAM)md_ctl(d, MD_COMBO + first), TRUE);
    for (int i = 0; i < MD_ROWS; i++)   // a number's field moved or sized selects its text (a blue bar): none but in the one typed in
        if (md_is_number(i) && GetFocus() != md_ctl(d, MD_COMBO + i) && !IsChild(md_ctl(d, MD_COMBO + i), GetFocus()))
            SendMessageW(md_ctl(d, MD_COMBO + i), CB_SETEDITSEL, 0, MAKELPARAM(-1, 0));
    if (g_md.rows) RedrawWindow(g_md.view, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
    md_scrolled(d);
}

// the band scrolled to px (0 .. most) / by n rows; a row's dropdown brought into it (the focus came to it: the Tab key)
internal void md_scroll_px(HWND d, int px) {
    if (px > g_md.most) px = g_md.most;
    if (px < 0) px = 0;
    if (px != g_md.scroll) { g_md.scroll = px; md_scrolled(d); }
}
internal void md_scroll_to_row(HWND d, int i) {
    int row_y[MD_ROWS], head_y[SETTING_GROUP_N > 0 ? SETTING_GROUP_N : 1];
    md_place(0, g_md.pitch, g_md.tight, row_y, head_y, 1);
    if (!g_md.rows || row_y[i] < 0) return;
    if (row_y[i] < g_md.scroll) md_scroll_px(d, row_y[i]);
    else if (row_y[i] + g_md.tight > g_md.scroll + g_md.band) md_scroll_px(d, row_y[i] + g_md.tight - g_md.band);
}
internal void md_scroll_by(HWND d, int n) { md_scroll_px(d, g_md.scroll + n * g_md.tight); }

// the scrollbar's window: the game's bar over it (theme_control's text panel's: WM_VSCROLL from its knots and track,
// EM_LINESCROLL by pixels from its ball), Windows' own without the game's pictures (its thumb's track position)
internal LRESULT CALLBACK md_scroll_proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    HWND d = GetParent(w);
    switch (msg) {
    case WM_VSCROLL: {
        int code = LOWORD(wp);
        if (code == SB_LINEUP || code == SB_LINEDOWN) md_scroll_by(d, code == SB_LINEUP ? -1 : 1);
        else if (code == SB_PAGEUP) md_scroll_px(d, g_md.scroll - g_md.band + g_md.tight);
        else if (code == SB_PAGEDOWN) md_scroll_px(d, g_md.scroll + g_md.band - g_md.tight);
        else if (code == SB_THUMBTRACK || code == SB_THUMBPOSITION) {
            SCROLLINFO si = { sizeof si, SIF_TRACKPOS, 0, 0, 0, 0, 0 };
            GetScrollInfo(w, SB_VERT, &si);
            md_scroll_px(d, si.nTrackPos);
        }
        return 0;
    }
    case EM_LINESCROLL: md_scroll_px(d, g_md.scroll + (int)lp); return TRUE;
    case WM_MOUSEWHEEL: return SendMessageW(d, msg, wp, lp);
    }
    return DefWindowProcW(w, msg, wp, lp);
}
// a closed dropdown's wheel scrolls the band (its own would change the choice under the mouse); an open one's list
// scrolls as ever
internal LRESULT CALLBACK md_combo_proc(HWND c, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    (void)id; (void)data;
    if (msg == WM_MOUSEWHEEL && !SendMessageW(c, CB_GETDROPPEDSTATE, 0, 0)) return SendMessageW(GetParent(c), msg, wp, lp);
    return DefSubclassProc(c, msg, wp, lp);
}

// a group's heading: a bar across the options' column, its word bold - on the band's darkened panel (md_size)
// darkened once more as the labels' boxes darken the painting (the player 2026-11-29: "give the sections their
// darkend background back (to add on it)"). Drawn off screen, as the buttons are (theme_drawn_proc): the shade's
// blend onto the static's own DC took no effect
internal void md_draw_head(const DRAWITEMSTRUCT *di, int k) {
    RECT c;
    GetClientRect(di->hwndItem, &c);
    RECT r = { 0, 0, c.right, c.bottom };
    HDC mem = CreateCompatibleDC(di->hDC);
    HBITMAP bm = mem ? CreateCompatibleBitmap(di->hDC, r.right, r.bottom) : NULL;
    HDC dc = bm ? mem : di->hDC;
    HBITMAP ob = bm ? (HBITMAP)SelectObject(mem, bm) : NULL;
    if (g_gl.on && g_gl.b_dim) {
        theme_under(dc, di->hwndItem, &r);
        theme_shade(dc, &r, 255 * (100 - g_style->dim) / 100);
    } else FillRect(dc, &r, g_pal.b_back);
    HFONT old = (HFONT)SelectObject(dc, g_md.bold ? g_md.bold : (HFONT)SendMessageW(di->hwndItem, WM_GETFONT, 0, 0));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, g_pal.text);
    char key[64];
    wchar_t t[128] = { L' ', g_md_fold[g_md_group[k]] ? 0x25B8 : 0x25BE, L' ' };   // a triangle right / down: ageofai_config.exe's
    snprintf(key, sizeof key, "map_group_%s", MD_GROUP(k)->name);
    lstrcpynW(t + 3, word_w(key), 125);
    DrawTextW(dc, t, -1, &r, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    SelectObject(dc, old);
    if (bm) {
        BitBlt(di->hDC, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, ob);
        DeleteObject(bm);
    }
    if (mem) DeleteDC(mem);
}

// the dropdowns' choices into g_set (mapgen_preview reads them) - never while a worker makes a preview of them
internal void md_read(HWND d) {
    for (int i = 0; i < MD_ROWS; i++) {
        int v;
        if (md_is_number(i)) { if (md_number(d, i, &v)) *md_value(i) = v; continue; }   // (a bad one: the last good one)
        LRESULT k = SendMessageW(md_ctl(d, MD_COMBO + i), CB_GETCURSEL, 0, 0);
        if (k >= 0) *md_value(i) = (int)k;
    }
}
internal DWORD WINAPI md_work(void *arg) {
    struct md_job *j = arg;
    LARGE_INTEGER f, t0, t1;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t0);
    j->ok = j->px && mapgen_preview(j->n, j->np, j->seed, j->px, j->side, j->what, sizeof j->what);
    QueryPerformanceCounter(&t1);
    j->ms = (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)f.QuadPart;
    PostMessageW(j->d, MD_DONE, 0, 0);
    return 0;
}
// the preview made anew for the dropdowns' choices and the seed - as large as its box - by a worker: the dialog
// answers meanwhile, the last picture stays till the new one is done (md_draw, MD_DONE: md_done). A change while one is being
// made only marks it dirty: the next is made of the choices then, once it is done - none made for each step of a
// scroll through a list. The game waits in the dialog's loop meanwhile: its data (mapgen_preview's types and
// textures) holds still
internal void md_render(HWND d) {
    if (g_md.worker || g_md.job.px) { g_md.dirty = 1; return; }   // (one made, not taken yet: its MD_DONE is coming)
    md_read(d);
    RECT r;
    GetClientRect(GetDlgItem(d, MD_PREVIEW), &r);
    int side = (r.right < r.bottom ? r.right : r.bottom) - 2 * theme_px(2);
    if (side < 16) return;
    struct md_job *j = &g_md.job;
    memset(j, 0, sizeof *j);
    j->d = d; j->n = g_md.n; j->np = g_md.np; j->seed = g_md.seed; j->side = side;
    j->px = malloc((size_t)side * (size_t)side * sizeof *j->px);
    // (the generator's steps want more stack than a thread's default 1 MB might leave: as the game's main thread's)
    g_md.worker = CreateThread(NULL, 8u << 20, md_work, j, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL);
    if (!g_md.worker) md_work(j);   // (no thread: made here, as before; its MD_DONE comes next)
    if (!g_md.px) InvalidateRect(GetDlgItem(d, MD_PREVIEW), NULL, FALSE);   // (the first: black till it is done, md_draw)
}
// a worker's preview taken: its picture shown, the next made if a choice changed meanwhile. show 0: only waited for
// (OK, Cancel: the dialog closes)
internal void md_done(HWND d, int show) {
    if (g_md.worker) { WaitForSingleObject(g_md.worker, INFINITE); CloseHandle(g_md.worker); g_md.worker = NULL; }
    struct md_job *j = &g_md.job;
    if (!j->px && !j->ok) return;   // (none made, or taken already)
    if (g_log) log_locked("# mapgen: preview - %d tiles a side, %d players, seed %u: %s (%.0f ms)\n", j->n, j->np, j->seed,
                          j->ok ? j->what : "no memory", j->ms);
    if (show && j->ok) { free(g_md.px); g_md.px = j->px; g_md.side = j->side; }
    else free(j->px);
    j->px = NULL; j->ok = 0;
    if (!show) return;
    InvalidateRect(GetDlgItem(d, MD_PREVIEW), NULL, FALSE);
    if (g_md.dirty) { g_md.dirty = 0; md_render(d); }
}

// the preview's box: the picture in its middle in a sunken frame, the parchment round it; black while the dialog's
// first is being made. Later ones keep the last picture till theirs is done: a flash of black at each change was
// jarring and hid what the change did (the player, 2026-11-27)
internal void md_draw(const DRAWITEMSTRUCT *di) {
    RECT r = di->rcItem;
    theme_under(di->hDC, di->hwndItem, &r);
    int first = !g_md.px && (g_md.worker || g_md.job.px);
    if (!first && !g_md.px) return;
    int s = first ? g_md.job.side : g_md.side, b = theme_px(2), x = (r.right - r.left - s) / 2, y = (r.bottom - r.top - s) / 2;
    RECT f = { x - b, y - b, x + s + b, y + s + b };
    theme_bevel(di->hDC, &f, 1);
    if (first) {
        RECT in = { x, y, x + s, y + s };
        FillRect(di->hDC, &in, (HBRUSH)GetStockObject(BLACK_BRUSH));
        return;
    }
    BITMAPINFOHEADER h = { sizeof h, s, -s, 1, 32, BI_RGB, 0, 0, 0, 0, 0 };
    SetDIBitsToDevice(di->hDC, x, y, (DWORD)s, (DWORD)s, 0, 0, 0, (UINT)s, g_md.px, (BITMAPINFO *)&h, DIB_RGB_COLORS);
}

// AN OPTION THAT DOES NOTHING for the other choices (mg_opt_idle: the land maps' sea, a feature's size with the feature
// none - the player 2026-12-02: "steps that wont do anething on the current layout shoudl be grayed out (dark
// yellow?)"): its dropdown off, label and choice in the colours of a control that is off (theme.c's editor
// style). Its choice stays as it was: it counts again once the layout or the feature is back.
internal uint8_t g_md_idle[MD_ROWS];
internal void md_idle(HWND d) {
    int v[MD_ROWS];
    for (int i = 0; i < MD_ROWS; i++) {
        LRESULT k = md_is_number(i) ? -1 : SendMessageW(md_ctl(d, MD_COMBO + i), CB_GETCURSEL, 0, 0);
        v[i] = k >= 0 ? (int)k : *md_value(i);
        if (md_is_number(i)) md_number(d, i, &v[i]);
    }
    // A START THE LAYOUT CAN'T HAVE (mg_start_avail: at sea on Landlocked, no water at all; from space off the planets): its choice red and OK
    // refused - never played as another start (the player 2026-12-05: "it should be clear from the map layout if a
    // start is availabe")
    int sr = SETTING_map_start - MD_FIRST, bad = !mg_start_avail(v[SETTING_map_layout - MD_FIRST], v[sr]);
    if (g_md_bad[sr] != bad) { g_md_bad[sr] = (uint8_t)bad; InvalidateRect(md_ctl(d, MD_COMBO + sr), NULL, FALSE); }
    for (int i = 0; i < MD_ROWS; i++) {
        uint8_t idle = (uint8_t)mg_opt_idle(v, i);
        if (idle == g_md_idle[i]) continue;
        g_md_idle[i] = idle;
        EnableWindow(md_ctl(d, MD_COMBO + i), !idle);
        InvalidateRect(md_ctl(d, MD_LABEL + i), NULL, TRUE);
    }
}
internal INT_PTR CALLBACK md_proc(HWND d, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_INITDIALOG: {
        SetWindowTextW(d, word_w("map_options"));
        game_dialog_init(d);
        for (int i = 0; i < MD_ROWS; i++) {
            const struct setting_row *r = &k_settings[MD_FIRST + i];
            HWND c = md_ctl(d, MD_COMBO + i);
            if (md_is_number(i)) {   // (the range listed, the value in the field)
                wchar_t t[48];
                int named;
                if (md_named(i, &named)) { md_number_text(i, named, t, 48); SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)t); }
                for (int k = 0, n; md_list(i, k, &n); k++) { wsprintfW(t, L"%d", n); SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)t); }
                md_number_text(i, *md_value(i), t, 48);
                SendMessageW(c, CB_LIMITTEXT, 40, 0);
                SetWindowTextW(c, t);
                SendMessageW(c, CB_SETEDITSEL, 0, MAKELPARAM(-1, 0));   // (nothing selected: Windows selects it all, a blue bar on every field)
                g_md_bad[i] = 0;
                theme_control(c, WC_COMBOBOXA);
                SetWindowSubclass(c, md_combo_proc, 2, 0);
                continue;
            }
            for (int k = 0; ; k++) {
                char name[40], key[48];
                setting_choice_name(r->choices, k, name, sizeof name);
                if (!name[0] || (MD_FIRST + i == SETTING_map_layout && k >= MG_L_PLANETS && !mg_space_here())) break;   // (the planets, the last ones: Art of Conquest's)
                if (MD_FIRST + i == SETTING_map_start && k >= MG_START_PLANETFALL && !mg_space_here()) break;   // (planetfall, the last: the same)
                snprintf(key, sizeof key, "map_v_%s", name);
                SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)word_w(key));
            }
            SendMessageW(c, CB_SETCURSEL, (WPARAM)*md_value(i), 0);
            theme_control(c, WC_COMBOBOXA);
            SetWindowSubclass(c, md_combo_proc, 2, 0);
        }
        static int registered;
        if (!registered) {
            WNDCLASSW wc = { 0 };
            wc.lpfnWndProc = md_scroll_proc;
            wc.hInstance = GetModuleHandleW(NULL);
            wc.hCursor = LoadCursor(NULL, IDC_ARROW);
            wc.lpszClassName = L"AgeOfAIMapScroll";
            registered = RegisterClassW(&wc) != 0;
        }
        HWND bar = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"AgeOfAIMapScroll", L"", WS_CHILD | WS_VSCROLL, 0, 0, 0, 0, d,
                                   (HMENU)(INT_PTR)MD_SCROLL, GetModuleHandleW(NULL), NULL);
        if (bar) {   // the game's bar (a text panel's) over it; the window itself shows nothing - Windows' own bar in it
            theme_control(bar, PANEL_CLASS);   // is narrower than the game's at a large font: it showed beside it
            SetWindowRgn(bar, CreateRectRgn(0, 0, 0, 0), FALSE);
        }
        SendDlgItemMessageW(d, MD_SEED, EM_LIMITTEXT, 10, 0);   // (a seed: 0 .. 4294967295)
        SetDlgItemInt(d, MD_SEED, g_md.seed, FALSE);
        theme_control(GetDlgItem(d, MD_SEED), WC_EDITA);
        static const int buttons[] = { IDOK, IDCANCEL, MD_RESEED, MD_KEEP };
        for (unsigned k = 0; k < sizeof buttons / sizeof *buttons; k++) theme_control(GetDlgItem(d, buttons[k]), WC_BUTTONA);
        if (!g_md.setup) ShowWindow(GetDlgItem(d, MD_KEEP), SW_HIDE);
        if (g_md.setup == 2) EnableWindow(GetDlgItem(d, MD_KEEP), FALSE);
        LOGFONTW lf;
        if (!g_md.bold && GetObjectW((HFONT)SendMessageW(d, WM_GETFONT, 0, 0), sizeof lf, &lf)) { lf.lfWeight = FW_BOLD; g_md.bold = CreateFontIndirectW(&lf); }
        g_md.scroll = g_md.wheel = 0;
        g_md_custom = md_is_custom(*md_value(SETTING_map_start_resources - MD_FIRST));
        memset(g_md_idle, 0, sizeof g_md_idle);
        md_idle(d);
        md_size(d);
        md_layout(d);
        md_render(d);
        SetFocus(GetDlgItem(d, IDOK));
        return FALSE;
    }
    case WM_ERASEBKGND:
        if (!theme_erase(d, (HDC)w)) break;
        SetWindowLongPtrW(d, DWLP_MSGRESULT, 1);
        return TRUE;
    case WM_CTLCOLORSTATIC: case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: case WM_CTLCOLORBTN: case WM_CTLCOLORDLG: {
        INT_PTR brush = (INT_PTR)theme_ctlcolor(msg, w, l);   // a dialog procedure answers these with the brush itself
        int id = GetDlgCtrlID((HWND)l);
        if (msg == WM_CTLCOLORSTATIC && id >= MD_LABEL && id < MD_LABEL + MD_ROWS && g_md_idle[id - MD_LABEL]) SetTextColor((HDC)w, g_pal.grey_label);
        int combo = msg == WM_CTLCOLOREDIT ? GetDlgCtrlID(GetParent((HWND)l)) : 0;   // (a number's field: its dropdown's child)
        if (combo >= MD_COMBO && combo < MD_COMBO + MD_ROWS && g_md_bad[combo - MD_COMBO]) SetTextColor((HDC)w, g_pal.text_mistake);
        return brush;
    }
    case MD_DONE:
        md_done(d, 1);
        return TRUE;
    case WM_MOUSEWHEEL: {   // the system's rows a notch (3), a page's at "a screen at a time" - by pixels as far as it
        UINT lines = 3;     // turned (a touchpad's small turns scroll a little)
        SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &lines, 0);
        int per = lines > 20 ? g_md.band - g_md.tight : (int)lines * g_md.tight;   // pixels a notch
        g_md.wheel += GET_WHEEL_DELTA_WPARAM(w) * per;
        int px = g_md.wheel / WHEEL_DELTA;
        g_md.wheel -= px * WHEEL_DELTA;
        if (px) md_scroll_px(d, g_md.scroll - px);
        SetWindowLongPtrW(d, DWLP_MSGRESULT, 0);
        return TRUE;
    }
    case WM_WINDOWPOSCHANGED:   // shown: the game's bar over the scrolling's window (hidden while the dialog was: md_layout)
        if (((const WINDOWPOS *)l)->flags & SWP_SHOWWINDOW && g_gl.on) theme_sb_sync(GetDlgItem(d, MD_SCROLL));
        break;
    case WM_SETCURSOR:   // a heading: the hand - a click folds it
        if ((HWND)w && GetDlgCtrlID((HWND)w) >= MD_HEAD && GetDlgCtrlID((HWND)w) < MD_HEAD + md_groups()) {
            SetCursor(LoadCursor(NULL, IDC_HAND));
            SetWindowLongPtrW(d, DWLP_MSGRESULT, TRUE);
            return TRUE;
        }
        break;
    case WM_DRAWITEM:
        if (w == MD_PREVIEW) { md_draw((const DRAWITEMSTRUCT *)l); return TRUE; }
        if (w >= MD_HEAD && w < (WPARAM)(MD_HEAD + md_groups())) { md_draw_head((const DRAWITEMSTRUCT *)l, (int)w - MD_HEAD); return TRUE; }
        if (theme_draw_item((const DRAWITEMSTRUCT *)l)) return TRUE;   // the dropdowns' lists
        break;
    case WM_COMMAND:
        if (LOWORD(w) >= MD_COMBO && LOWORD(w) < MD_COMBO + MD_ROWS && md_is_number(LOWORD(w) - MD_COMBO) &&
            (HIWORD(w) == CBN_SELCHANGE || HIWORD(w) == CBN_EDITCHANGE)) {
            int row = LOWORD(w) - MD_COMBO;
            if (HIWORD(w) == CBN_SELCHANGE) {   // (the field gets the item's text after this: put there now to read it)
                wchar_t t[48] = L"";
                LRESULT k = SendMessageW((HWND)l, CB_GETCURSEL, 0, 0);
                if (k >= 0 && SendMessageW((HWND)l, CB_GETLBTEXTLEN, (WPARAM)k, 0) < 48) SendMessageW((HWND)l, CB_GETLBTEXT, (WPARAM)k, (LPARAM)t);
                SetWindowTextW((HWND)l, t);
            }
            if (md_check(d, row)) { md_idle(d); md_render(d); }
            return TRUE;
        }
        if (LOWORD(w) >= MD_COMBO && LOWORD(w) < MD_COMBO + MD_ROWS && HIWORD(w) == CBN_SELCHANGE) {
            if (LOWORD(w) - MD_COMBO == SETTING_map_start_resources - MD_FIRST) {   // (the preset: its rows shown or hidden)
                int custom = md_is_custom((int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0));
                if (custom != g_md_custom) { g_md_custom = custom; md_layout(d); }
            }
            md_idle(d);
            md_render(d);
            return TRUE;
        }
        if (LOWORD(w) >= MD_COMBO && LOWORD(w) < MD_COMBO + MD_ROWS && HIWORD(w) == CBN_SETFOCUS) { md_scroll_to_row(d, LOWORD(w) - MD_COMBO); return TRUE; }
        if (LOWORD(w) >= MD_HEAD && LOWORD(w) < MD_HEAD + md_groups() && (HIWORD(w) == STN_CLICKED || HIWORD(w) == STN_DBLCLK)) {
            g_md_fold[g_md_group[LOWORD(w) - MD_HEAD]] ^= 1;   // (a quick second click a double one: it folds back)
            md_layout(d);
            InvalidateRect((HWND)l, NULL, FALSE);
            return TRUE;
        }
        if (LOWORD(w) == MD_RESEED && HIWORD(w) == BN_CLICKED) {   // as the panel's Random: 0 .. 999999
            uint32_t s = g_md.seed ^ GetTickCount() ^ 0x9E3779B9u;
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            g_md.seed = s % 1000000u;
            SetDlgItemInt(d, MD_SEED, g_md.seed, FALSE);   // (its EN_CHANGE finds the seed it has)
            md_render(d);
            return TRUE;
        }
        if (LOWORD(w) == MD_SEED && HIWORD(w) == EN_CHANGE) {   // one typed in (the player 2026-11-29: "turn that into a
            char t[16] = "";                                     // writable textbox"): the preview of it, empty 0
            GetDlgItemTextA(d, MD_SEED, t, sizeof t);
            unsigned long long v = strtoull(t, NULL, 10);
            uint32_t seed = v > 0xFFFFFFFFull ? 0xFFFFFFFFu : (uint32_t)v;
            if (seed != g_md.seed) { g_md.seed = seed; md_render(d); }
            return TRUE;
        }
        if (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL) {
            for (int i = 0; LOWORD(w) == IDOK && i < MD_ROWS; i++)   // a number not taken (red): OK refused, its field shown
                if ((md_is_number(i) ? !md_check(d, i) : g_md_bad[i]) && !md_hidden(i)) {
                    MessageBeep(MB_ICONWARNING);
                    md_scroll_to_row(d, i);
                    SetFocus(md_ctl(d, MD_COMBO + i));
                    return TRUE;
                }
            md_done(d, 0);   // (a preview being made: waited for, its picture let go)
            if (LOWORD(w) == IDOK) md_read(d), g_md.keep = IsDlgButtonChecked(d, MD_KEEP) == BST_CHECKED;   // the choices into g_set
            g_md.result = LOWORD(w);
            EndDialog(d, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// the choices into the file: the player's ageofai.ini [random_map], a test's own ini [autotest]
internal void md_keep(void) {
    for (int i = 0; i < MD_ROWS; i++) {
        const struct setting_row *r = &k_settings[MD_FIRST + i];
        char name[40];
        if (md_is_number(i)) setting_text(r, (const uint8_t *)md_value(i), name, sizeof name);   // (a named value by its name)
        else setting_choice_name(r->choices, *md_value(i), name, sizeof name);
        os_ini_set(g_autotest ? "autotest" : r->sec, r->key, name, g_autotest ? g_ini : g_aimod_ini);
    }
}

// the dialog for a map of n tiles a side and np players from *seed (a new one drawn: there): 1 OK (the choices in
// g_set and the file), 0 cancelled or not opened. setup: the game setup screen's - "play this map" offered (2: greyed)
internal int md_open(int n, int np, uint32_t *seed, int setup) {
    static WORD tpl[2048];
    memset(tpl, 0, sizeof tpl);
    DLGTEMPLATE *dt = (DLGTEMPLATE *)tpl;
    // every row open: a row outside a group 17 units from the next, a group's 14 (about a dropdown's height: md_size
    // makes it its own), the rows down to the bottom; on the right the preview, New seed and the seed's field under it
    // (the player 2026-11-29: "move the new seed button and it seed view ... under the map preview"), "play this map",
    // OK and Cancel at the bottom - md_size cuts the height to the game's window, md_layout places the rows for the
    // folds and scroll
    int row_y[MD_ROWS], head_y[SETTING_GROUP_N > 0 ? SETTING_GROUP_N : 1];
    short cy = (short)(md_place(8, 17, 14, row_y, head_y, 0) + MD_TAIL), by = (short)(cy - 22);
    // (its size in pixels at MD_POINTS; its height the least it may be - more rows than fit scroll: md_size)
    int points = game_dialog_points(MD_POINTS, MD_CX * 755 / 428, (cy < MD_MIN_CY ? cy : MD_MIN_CY) * 563 / 271), ctx;
    // (WS_CLIPCHILDREN: the parchment not painted under the controls - no flicker as rows move: md_layout)
    *dt = (DLGTEMPLATE){ .style = DS_MODALFRAME | DS_SETFONT | WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, .cdit = (WORD)(2 * MD_ROWS + md_groups() + 6), .cx = MD_CX, .cy = cy };
    WORD *p = (WORD *)(dt + 1);
    *p++ = 0, *p++ = 0;               // no menu, the dialog class
    p = cpk_tpl_str(p, L"");          // the title: set at its start
    *p++ = (WORD)points;
    p = cpk_tpl_str(p, GAME_DIALOG_FACE);
    p = cpk_tpl_item(p, BS_DEFPUSHBUTTON | WS_TABSTOP | WS_GROUP, 336, by, 50, 15, IDOK, 0x80, word_w("ok"));
    p = cpk_tpl_item(p, BS_PUSHBUTTON | WS_TABSTOP, 392, by, 50, 15, IDCANCEL, 0x80, word_w("cancel"));
    for (int k = 0; k < md_groups(); k++)
        p = cpk_tpl_item(p, SS_OWNERDRAW | SS_NOTIFY, 8, (short)head_y[k], 222, 12, (WORD)(MD_HEAD + k), 0x82, L"");
    for (int i = 0; i < MD_ROWS; i++) {
        short y = (short)row_y[i];
        p = cpk_tpl_item(p, SS_LEFT | SS_CENTERIMAGE, 8, y, 80, 12, (WORD)(MD_LABEL + i), 0x82, word_w_lead(k_settings[MD_FIRST + i].key));
        p = cpk_tpl_item(p, (md_is_number(i) ? CBS_DROPDOWN | CBS_AUTOHSCROLL : CBS_DROPDOWNLIST) | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS | WS_VSCROLL | WS_TABSTOP | WS_GROUP,
                         90, y, 140, 100, (WORD)(MD_COMBO + i), 0x85, L"");
    }
    p = cpk_tpl_item(p, SS_OWNERDRAW, 246, 8, 196, (short)(by - 33), MD_PREVIEW, 0x82, L"");   // (16 units after the dropdowns: the bar)
    p = cpk_tpl_item(p, BS_PUSHBUTTON | WS_TABSTOP, 246, (short)(by - 21), 72, 15, MD_RESEED, 0x80, word_w("map_new_seed"));
    p = cpk_tpl_item(p, ES_NUMBER | ES_AUTOHSCROLL | WS_TABSTOP, 322, (short)(by - 21), 120, 15, MD_SEED, 0x81, L"");
    p = cpk_tpl_item(p, BS_AUTOCHECKBOX | WS_TABSTOP, 246, (short)(by + 1), 88, 12, MD_KEEP, 0x80, word_w("map_keep_seed"));
    g_md.result = IDCANCEL;
    g_md.setup = setup; g_md.keep = 0;
    g_md.n = n; g_md.np = np; g_md.seed = *seed;
    g_md.view = g_md.rows = NULL;   // (md_size makes them, the dialog's end takes them)
    for (int i = 0; i < MD_ROWS; i++) g_md.was[i] = *md_value(i);
    memset(g_md_bad, 0, sizeof g_md_bad);
    int (*look)(HWND, COLORREF *, COLORREF *) = theme_field_look;
    theme_field_look = md_field_look;
    INT_PTR r = game_dialog_show(dt, md_proc, &ctx);
    theme_field_look = look;
    md_done(NULL, 0);   // (closed some other way with a preview being made)
    g_md.view = g_md.rows = NULL;   // (gone with the dialog)
    g_md.dirty = 0;
    if (g_md.bold) { DeleteObject(g_md.bold); g_md.bold = NULL; }
    free(g_md.px);
    g_md.px = NULL; g_md.side = 0;
    if (g_md.result == IDOK) { md_keep(); *seed = g_md.seed; }
    else for (int i = 0; i < MD_ROWS; i++) *md_value(i) = g_md.was[i];
    if (g_log) {
        char line[1200];   // (every option: 300 ended it before the starts' own, 2026-12-05)
        int at = snprintf(line, sizeof line, "# mapgen: the options' dialog (%s, %d points): %s", ctx ? "common controls 6" : "the old controls", points,
                          r < 0 ? "FAILED to open" : g_md.result == IDOK ? "OK -" : "cancel");
        for (int i = 0; g_md.result == IDOK && i < MD_ROWS && at > 0 && at < (int)sizeof line - 40; i++) {
            char name[40];
            if (md_is_number(i)) setting_text(&k_settings[MD_FIRST + i], (const uint8_t *)md_value(i), name, sizeof name);
            else setting_choice_name(k_settings[MD_FIRST + i].choices, *md_value(i), name, sizeof name);
            at += snprintf(line + at, sizeof line - (size_t)at, " %s %s", k_settings[MD_FIRST + i].key + 4, name);
        }
        if (g_md.result == IDOK && at > 0 && at < (int)sizeof line - 40)
            snprintf(line + at, sizeof line - (size_t)at, ", seed %u%s", g_md.seed, !setup ? "" : g_md.keep ? " (to play)" : " (an example)");
        log_locked("%s\n", line);
    }
    return g_md.result == IDOK;
}

#else   // Linux, macOS: no Win32 dialog over the game's window - nothing asked, the options as ageofai.ini has them

internal struct { int result, keep; } g_md;   // (md_open_setup's: no choice made here, no map kept)
internal int md_open(int n, int np, uint32_t *seed, int setup) {
    (void)n; (void)np; (void)seed; (void)setup;
    return 1;   // as OK with nothing changed: the editor's Create Map makes the map from the options and seed it has
}

#endif

// the editor's Create Map (editor_undo.c's hook, before the map is made): with the mod's type chosen the options
// first - its size the action's, the players the scenario's (its Players screen's count: before run the game's 17
// slots all look alike), the seed the editor's (a new one drawn in
// the dialog becomes the editor's) - 0: cancelled, no map
internal int mapgen_editor_ask(ee_se_random_map *a) {
    int i = se_random_map_get_map_type(a), np = editor_get_world_player_count() - 1;   // the world is one of them: not a start
    if (i < 0 || (unsigned)i >= map_types_count() || !mapgen_is_ours(map_type_name_text(map_types_at((unsigned)i)))) return 1;
    ee_ui *ui = game_get_ui();
    uint32_t seed = ui ? ui_get_seed(ui) : 0;
    if (!md_open(map_scale_tiles(se_random_map_get_map_scale(a)), np > 0 ? np : 1, &seed, 0)) return 0;
    if (ui) ui_set_seed(ui, seed);
    g_mg_editor = 1;   // (the map made next is the editor's: mapgen_make THE BOARDING)
    return 1;
}

// the game setup screen's options button (mapgen_button.c): the dialog for its map, seed an example - "play this map"
// keeps it for the next single-player game's map (g_mg_keep). Only with the setup's map revealed (the player
// 2026-11-27): else a game on a map seen in the preview would know what its fog hides - greyed then
internal void md_open_setup(int n, int np, uint32_t seed, int revealed) {
    if (md_open(n, np, &seed, revealed ? 1 : 2) && g_md.keep) { g_mg_keep.on = 1; g_mg_keep.seed = seed; }
    else if (g_md.result == IDOK) g_mg_keep.on = 0;
}

// edmap [size [type]]: the editor's Create Map as its button makes it - the map size's index in its list (default 1,
// small) and a map type by its name (default the mod's) - for a test's way to the dialog without the panel's clicks.
// Queued by its constructor: run with the editor's next actions, the seed the one the editor's last map had
internal void cmd_edmap(char *out, const char *args) {
    int size = 1;
    char name[64] = MG_NAME;
    sscanf(args, "%d %63[^\n]", &size, name);
#ifdef EE_MOD_NATIVE
    if (size < 0 || (unsigned)size >= setup_map_scales()) { REPLY("error: invalid editor size\n"); return; }
#endif
    unsigned i = 0, n = map_types_count();
    while (i < n && os_strcmpi(map_type_name_text(map_types_at(i)), name)) i++;
    if (i == n) { REPLY("error: no map type \"%s\" (%u types)\n", name, n); return; }
    if (!se_random_map_new((uint32_t)size, i)) { REPLY("error: no memory\n"); return; }
    REPLY("ok: Create Map queued - size %d, type %u \"%s\"\n", size, i, name);
}
