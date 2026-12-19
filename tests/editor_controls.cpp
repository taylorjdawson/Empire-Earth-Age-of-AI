// The Python driver supplies the production functions. Model just the stock objects they consume.
#include <cassert>
#include <cstdint>
#include <cstddef>
#include <tuple>
#include <vector>
#include <cstring>
#include <string>
namespace layer {
template<class T> T* obj(void* p) { return static_cast<T*>(p); }
template<class T> T as(void* p) { return static_cast<T>(p); }
}
struct GE3DPoint { float yaw, pitch, roll; };
struct EECameraControl {
    float mQ014{}, mQ024{}, mQ04C{}, mQ05C{}, mStartOffset{}, mEndOffset{}, mStartFocus{}, mEndFocus{};
    float mWait{}, mChanged{}, mRate{}, mWaited{}, mFraction{};
    int calls{};
};
using ee_camera = EECameraControl;
static void sNext_free_turn(EECameraControl* c, GE3DPoint angles)
{
    ++c->calls;
    c->mQ014 += angles.yaw;
    c->mEndFocus += angles.pitch;
    c->mFraction += angles.roll;
    ++c->mChanged;
}

struct Unit {
    long mUnitType;
    Unit* GetUnitClass() { return this; }
};
struct UIControl { long DrawTextA() { return 31; } };
struct EEUICUnitIconBar : UIControl {
    bool mIsFolded = true;
    std::vector<Unit*> mCardUnits;
    std::vector<long> mCopiedNumbers;
    Unit* GetUnit(size_t i) { return mCardUnits.at(i); }
};
using ee_icon_bar = EEUICUnitIconBar;
long sNext_icon_bar_draw_text(ee_icon_bar* b) { assert(b->mCopiedNumbers.at(1) == 7); return 32; }
struct GERectangle { float left, top, right, bottom; };
struct GEText {};
using ee_text = GEText;
struct UIForm {
    UIControl* clipped{};
    void DrawClippedText(GERectangle r, GEText* t, UIControl* c)
    {
        assert(t && r.left == 11 && r.top == 22 && r.right == 44 && r.bottom == 75);
        clipped = c;
    }
};
using ee_ui_form = UIForm;

static int live, executed;
struct EEMessage {
    int slot = -1;
    EEMessage() { ++live; }
    virtual ~EEMessage() { --live; }
    void SetOriginatingSlot(unsigned char from) { slot = from; }
    virtual void Execute() = 0;
    void check(int kind) { assert(slot == 3 && live == 1); executed = kind; }
};
struct EEMGatherResource : EEMessage {
    EEMGatherResource(long id, bool queued) { assert(id == -5 && queued); }
    void Execute() override { check(1); }
};
struct EEMAttackUnit : EEMessage {
    EEMAttackUnit(long id, bool queued, bool force) { assert(id == -5 && queued && !force); }
    void Execute() override { check(2); }
};
struct EEMRepairUnit : EEMessage {
    EEMRepairUnit(long id, bool queued) { assert(id == -5 && queued); }
    void Execute() override { check(3); }
};
struct EEMLoadTransport : EEMessage {
    EEMLoadTransport(long id, long bay, long unit) { assert(id == -5 && bay == -1 && unit == 0); }
    void Execute() override { check(4); }
};
struct EEMPathTo : EEMessage {
    float mFacing{};
    bool mIsForcedMove;
    EEMPathTo(float x, float y, float z, bool a, bool force, bool queued, bool b) : mIsForcedMove(force)
    {
        assert(x == 8 && y == 9 && z == 0 && a && force && queued && !b);
    }
    void Execute() override { assert(mFacing == 1.5f); check(mIsForcedMove ? 0 : 5); }
};
struct EEMSelectTheseUnits { std::vector<long> ids; };
constexpr int kSlotNone = 255;
struct Comm {
    std::vector<long> ids;
    void ProcessLocalUserInput(EEMSelectTheseUnits* m, int slot)
    {
        assert(slot == kSlotNone);
        ids = m->ids;
        delete m;
    }
};
Comm* gCommunications;

struct RTSMap { void Raise(long*, long*, long*, long*, float, float, float, float, bool); };
struct EEMap : RTSMap { void UpdateCliffs(long, long, long, long); };
using ee_map = EEMap;
static int stock, paint, elevation, removed, raised;
void sNext_map_cliff_pass_paint(EEMap*, long l, long r, long b, long t)
{
    assert(l == -2 && r == 11 && b == -1 && t == 17);
    ++stock;
}
void sNext_map_cliff_remove(EEMap*, long, long, long) { ++removed; }
void sNext_map_elevation_change(RTSMap*, long*, long*, long*, long*, float, float, float, float, bool) { ++raised; }
#define internal static
struct ee_se_color_list {};
static ee_se_color_list list, *g_tp_panel;
static unsigned g_tp_types = 2, g_tp_list_base = 11, selection;
enum { TP_FLAT, TP_SRGB };
static bool space;
static ee_se_color_list* se_terrain_get_color_list(ee_se_color_list* p) { return p; }
static int tp_type_put(unsigned i, int mode, int blend, unsigned n, const uint8_t (*rgb)[3])
{
    assert(i == g_tp_types && mode == TP_FLAT && blend == TP_SRGB && n == 1);
    assert(rgb[0][0] == 0 && rgb[0][1] == 0xb7 && rgb[0][2] == 0xff);
    if (!space) return 0;
    ++g_tp_types;
    return 1;
}
static void se_color_list_select(ee_se_color_list* p, unsigned i, int scroll, int fire)
{
    assert(p == &list && scroll && fire);
    selection = i;
}

constexpr int kErrorOK = 0, kControlTriggerEnterPressed = 1, gU531930 = 5;
using UWideString = std::string;
struct UIEntity {};
struct UIEvent {
    int refs = 1;
    virtual ~UIEvent() = default;
    virtual long ProcessEvent(UIForm*, UIEntity*) = 0;
    void Reference() { ++refs; }
    void Dereference() { if (!--refs) delete this; }
};
struct UIEditBox : UIEntity {
    UIForm* owner;
    UIEvent* event{};
    bool selected{};
    std::string text;
    UIEditBox(unsigned, int, unsigned cap, bool numeric, GERectangle, UIForm* form, unsigned long, int, bool multi, bool)
        : owner(form) { assert(cap == 7 && !numeric && !multi); }
    virtual ~UIEditBox() { event->Dereference(); }
    UIForm* GetForm() { return owner; }
    void SetTriggerEvent(int kind, UIEvent* ev)
    {
        assert(kind == kControlTriggerEnterPressed);
        event = ev;
        event->Reference();
    }
    virtual long MouseLButtonUp() { return 9; }
    void SetText(const UWideString& data) { text = data; }
    const char* GetText(int) { return text.c_str(); }
    void SelectText() { selected = true; }
};
#include "controls.inc"

int main()
{
    EECameraControl cam;
    auto lift = [](ee_camera* c) { return c->mEndFocus; };
    float angles[] = {5, 8, 2};
    native_editor_turn(&cam, angles, lift, 6);
    assert(cam.calls == 2 && cam.mQ014 == 5 && cam.mEndFocus == 0 && cam.mFraction == 0 && cam.mChanged == 1);
    angles[0] = 0;
    native_editor_turn(&cam, angles, lift, 6);
    assert(cam.calls == 3 && cam.mChanged == 1 && cam.mEndFocus == 0);
    native_editor_turn(&cam, angles, lift, 8);
    assert(cam.calls == 4 && cam.mEndFocus == 8 && cam.mFraction == 2);

    UIForm form;
    GEText text;
    ee_icon_bar bar;
    float rect[] = {75, 11, 44, 22};
    ui_form_draw_clipped_text(&form, rect, &text, &bar);
    assert(form.clipped == &bar);
    Unit a{48}, b{55};
    bar.mCardUnits = {&a, &b};
    bar.mCopiedNumbers = {-1, 7};
    int out[2] = {};
    assert(!native_card_kinds(&bar, out, 1) && !native_card_counts(&bar, out, 1));
    assert(native_card_kinds(&bar, out, 2) == 2 && out[0] == 48 && out[1] == 55);
    assert(native_card_counts(&bar, out, 2) == 2 && out[0] == -1 && out[1] == 7);
    assert(native_card_base_text(&bar, 1) == 31 && native_card_base_text(&bar, 0) == 32);
    bar.mIsFolded = false;
    assert(!native_card_kinds(&bar, out, 2));

    for (int k = 0; k <= 5; ++k) {
        executed = -1;
        native_editor_order(k, 3, 0xfffffffb, 1, 8, 9, 1.5f, k == 5);
        assert(executed == k && !live);
    }
    uint32_t ids[] = {5, 0xfffffffb};
    assert(!select_these_send(ids, 2));
    Comm comm;
    gCommunications = &comm;
    assert(!select_these_send(nullptr, 2));
    assert(select_these_send(ids, 2) && comm.ids == std::vector<long>({5, -5}));
    assert(select_these_send(nullptr, 0) && comm.ids.empty());

    assert(!td_add_rgb("#00B7ff"));
    g_tp_panel = &list;
    for (auto bad : {"#01234", "00B7ff!", "g0B7ff", " 0B7ff", "RRGGBB", ""}) assert(!td_add_rgb(bad));
    auto* input = new RGBInput(3, {}, &form, 4, td_add_rgb);
    auto* queued = input->event;
    queued->Reference();
    input->SetText("#00B7ff");
    queued->ProcessEvent(&form, input);
    assert(input->selected && !selection && g_tp_types == 2);
    space = true;
    UIForm other;
    queued->ProcessEvent(&other, input);
    assert(!selection && g_tp_types == 2);
    queued->ProcessEvent(&form, input);
    assert(selection == 13 && g_tp_types == 3 && input->text.empty());
    input->SetText("00b7fF");
    delete input;
    queued->ProcessEvent(&form, nullptr);
    queued->Dereference();
    assert(selection == 13 && g_tp_types == 3);

    EEMap map;
    assert(patch_map_cliff_pass_paint([](EEMap* m, uint32_t l, uint32_t r, int b, int t) {
        ++paint;
        map_cliff_pass(m, l, r, b, t);
    }));
    assert(patch_map_cliff_pass_elevation([](EEMap*, uint32_t, uint32_t, int, int) { ++elevation; }));
    assert(patch_map_cliff_remove([](EEMap*, uint32_t, uint32_t, uint32_t) { removed += 10; }));
    assert(patch_map_elevation_change([](ee_map*, int* l, int* r, int* t, int* b,
                                         float h, float slope, float edge, float es, int8_t up) {
        assert(*l == -2 && !r && *t == 7 && *b == 9 && h == 1 && slope == 2 && edge == 3 && es == 4 && up);
        *l = -8;
        *b = 11;
    }));
    auto update = [&] { map.UpdateCliffs(-2, 11, -1, 17); };
    update();
    int initial = native_editor_brush(1);
    update();
    EERemoveCliffTile(&map, 1, 2, 3);
    long l = -2, t = 7, btm = 9;
    auto raise = [&] { map.Raise(&l, nullptr, &t, &btm, 1, 2, 3, 4, true); };
    raise();
    int previous = native_editor_brush(2);
    update();
    EERemoveCliffTile(&map, 1, 2, 3);
    raise();
    assert(raised == 1 && l == -8 && t == 7 && btm == 11 && removed == 11);
    assert(native_editor_brush(previous) == 2);
    update();
    assert(native_editor_brush(initial) == 1);
    update();
    assert(stock == 4 && paint == 2 && elevation == 1);
}
