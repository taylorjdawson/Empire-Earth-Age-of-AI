// Only synthetic host objects and clocks surround the extracted implementations.
#include <atomic>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdlib>
#include "api/layer.h"

#define __thiscall
#define internal static
using DWORD = uint32_t;
using LONG = int;
using LONGLONG = long long;
struct GETerrainMesh {};
struct GE3DPoint { float mX, mY, mZ; };
struct GE2DPoint { float x, y; };
struct EECameraControl {
    static float GetPitch(float z, long mode) { assert(mode == 1); return -2 * z; }
} camera;
struct EEUnit {};
struct EEAScroll {
    bool mScrollLeft, mScrollRight, mScrollUp, mScrollDown;
    unsigned long mElapsed;
    bool Update(const GE2DPoint&);
    void Virtual4();
};
struct Button { bool down; bool JustPressed() { return down; } } button;
struct UIEditBox;
struct UIForm {
    UIEditBox* box;
    bool mapped;
    bool GetIsMapped() const { return mapped; }
    UIEditBox* GetKeyboardCaptured() { return box; }
} form;
struct UIManager {
    int draws;
    static Button* GetLMouseButton() { return &button; }
    void RedrawAll() { ++draws; }
    long Push(UIForm*);
    long SwapForm(UIForm*);
    long PopTo(UIForm*);
    long Pop();
} manager;
struct UIEditBox {
    long UpdateKeyboard();
    UIForm* GetForm() { return &form; }
    void ReleaseCapturedKeyboard() { form.box = nullptr; }
    UIEditBox& GetRectangle() { return *this; }
    bool Contains(float pos) { return pos <= 10; }
    float GetMouseLocation() { return form.mapped ? 9 : 18; }
} box;
struct EEUserInterface {
    unsigned long width;
    void ResizeGameScreen(unsigned long, unsigned long, bool, bool);
} ui, *gUserInterface = &ui;
using EditorResize = void (*)(int, int, int, int);
static void sNext_editor_resize(EEUserInterface* u, unsigned long w, unsigned long h) {
    u->ResizeGameScreen(w, h, false, true);
}
using EEModCameraFollowEndsFunction = bool (*)(const EEUnit*, bool);
using EEModCameraPitchFunction = float (*)(float, long, float);
static EEModCameraFollowEndsFunction follow;
static EEModCameraPitchFunction pitch;
static bool editorEvent(const char* name, EEModCameraFollowEndsFunction fn) {
    assert(!strcmp(name, "camera_follow_ends")); follow = fn; return true;
}
static bool editorEvent(const char* name, EEModCameraPitchFunction fn) {
    assert(!strcmp(name, "camera_pitch")); pitch = fn; return true;
}
static int mesh_has_tile(const void*, int x, int y) { return x >= 0 && y >= 0 && x < 8 && y < 8; }
#include "chains.inc"

static DWORD ticks, g_scroll_last;
static float dx, dy, g_vel_x, g_vel_y;
static int g_scroll_aoc, g_scroll_calls, g_cam_smooth;
static DWORD os_ticks() { return ticks; }
static int os_atomic_inc(int* v) { return ++*v; }
static float scroll_speed() { return .5f; }
static float scroll_setting() { return .5f; }
static void input_pan(float x, float y) { dx += x; dy += y; }
static int g_log;
static void log_locked(const char*, ...) {}
static float mesh_z(const void*, float x, float y) { assert(mesh_has_tile(nullptr, int(x), int(y))); return x + y; }
static float mesh_surface_z(const void* mesh, float x, float y) { return mesh_z(mesh, x, y); }
static float camera_eye_distance() { return 10; }
static struct { float camera_height_smooth; } g_set{.1f};
static struct { float x, y, z; int ok; } g_cam_z_last;
static bool g_qs_on, g_rd_on;
static float g_qs_off[2];
static long long g_qs_at;
#define QS_FADE_MS 120.0
static long long qpc_ticks() { return ticks; }
static int rd_qpc_ms(int ms) { return ms; }
#include "policy.inc"

struct Window {
    float GetWidth() { return 1920; }
    float GetHeight() { return 1080; }
} window, *gGameWindow = &window;
struct UIAnchor { static float GetShare(const UIForm*) { return 1; } };
#define GX_GUARD
enum { GX_OK = 0, GXFVF_XYZ = 1, GXFVF_NORMAL = 2, GXFVF_DIFFUSE = 4, GXFVF_TEX1 = 8 };
using GXRESULT = long;
struct GXVERTEXBUFFERDESC { unsigned dwFVF, dwNumVertices; };
struct GXVertexBuffer {
    unsigned long mCount, mStride;
    unsigned char* mVertices;
    GXRESULT Lock(unsigned long, void**, unsigned long*);
    ~GXVertexBuffer() { free(mVertices); }
};
struct GXDirectDraw { GXRESULT CreateVertexBuffer(GXVERTEXBUFFERDESC*, GXVertexBuffer**, unsigned long); };
#include "host.inc"

static void terrainAndQuake()
{
    GETerrainMesh mesh;
    sNext_camera_ground = sNext_cursor_ground = [](const GETerrainMesh*, float, float) { return 1.00000000001; };
    assert(EECameraGroundZ(&mesh, 0, 0) == 1.00000000001);
    assert(!patch_cursor_ground_z(nullptr) && patch_cursor_ground_z(hook_cursor_ground_z));
    assert(EECursorGroundZ(&mesh, 1, 1) == 1.00000000001);
    assert(EECursorGroundZ(&mesh, -.1f, 0) == 0 && EECursorGroundZ(&mesh, NAN, 0) == 0);
    assert(patch_camera_lift_z(hook_camera_lift_z) == 2);
    assert(EECameraGroundZ(&mesh, 0, 0) > 0 && g_cam_z_last.ok);
    assert(std::fabs(EECameraGroundZ(&mesh, 3, 3) - 6) < .0001);
    static int moves;
    sNext_quake_camera = [](EECameraControl* c, const GE3DPoint& from, const GE3DPoint& to) {
        assert(c == &camera && from.mX == 1 && to.mY == 6); ++moves;
    };
    auto shake = [] { EEApplyQuakeCamera(&camera, {1, 2, 3}, {3, 6, 3}); };
    shake();
    native_quake_camera(quake_offset);
    g_qs_on = true; shake();  // host renderer
    g_rd_on = true; g_qs_on = false; shake();
    ticks = 500; g_qs_on = true; shake();
    assert(moves == 3 && g_qs_at == 500);
    float m[16]{};
    ticks += 60; quake_shake_frame(m);
    assert(m[3] == 1 && m[7] == 2);
    ticks += 60; quake_shake_frame(m);
    assert(!g_qs_at && m[3] == 1 && m[7] == 2);
}

static void edges()
{
    sNext_frame_idle = [](double) { return 7UL; };
    assert(RTSFrameIdleDelay(0) == 7);
    native_frame_wait(2);
    assert(RTSFrameIdleDelay(-1) == 7 && !RTSFrameIdleDelay(.099) && RTSFrameIdleDelay(.1) == 7);
    native_frame_wait(1); assert(!RTSFrameIdleDelay(-1));
    static int stock;
    sNext_edge_frame = [](float) { ++stock; };
    sNext_edge_action = [](EEAScroll*) { ++stock; };
    sNext_edge_update = [](EEAScroll*, const GE2DPoint& p) { return p.x == 0; };
    EEAScroll s{false, true, true, false, 2};
    s.Virtual4(); EEScrollEdges(.01f);
    assert(stock == 2);
    native_edge_scroll(edge_step, os_ticks);
    ticks = UINT32_MAX - 4;
    assert(s.Update({0, 0}));
    ticks += 10;
    EEScrollEdges(.006f); assert(!dx && !dy);
    EEScrollEdges(.005f); assert(std::fabs(dx - .1f) < 1e-6f && dx == dy);
    // A rejected grab update can leave old flags on the action. It must stop the camera.
    assert(!s.Update({1, 1}));
    EEScrollEdges(.02f); assert(g_scroll_calls == 1);
    assert(s.Update({0, 0})); ticks += 101;
    EEScrollEdges(.01f); assert(g_scroll_calls == 1);
    g_scroll_aoc = g_cam_smooth = 1;
    s.Virtual4(); assert(g_scroll_calls == 2 && dx > .1f && dx < .15f && stock == 2);
    native_edge_scroll(nullptr, nullptr); EEScrollEdges(.01f); assert(stock == 3);
}

static void forms()
{
    assert(native_camera_pitch(1) && native_camera_focus());
    assert(!follow(nullptr, true) && pitch(1, 0, -.5f) == -.5f);
    assert(std::fabs(pitch(1, 1, -1.75f) + 1.65f) < 1e-6f);
    assert(native_camera_pitch(0) && pitch(1, 1, -1.75f) == -1.75f);
    sNext_edit_focus = [](UIEditBox*) { return 1L << 42; };
    form.box = &box; button.down = true;
    assert(box.UpdateKeyboard() == (1L << 42) && form.box);
    native_edit_focus(1);
    form.mapped = true; box.UpdateKeyboard(); assert(form.box);
    float x, y;
    GetMapScale(&form, x, y); assert(x == 1 && y == 1);
    form.mapped = false; box.UpdateKeyboard(); assert(!form.box);
    GetMapScale(&form, x, y); assert(x == y && std::fabs(y - 1.8f) < .0001);
    static int calls;
    sNext_form_push = [](UIManager*, UIForm* f) { assert(f == &form); return 0L; };
    sNext_form_swap = [](UIManager*, UIForm*) { return -9L; };
    sNext_form_pop_to = [](UIManager* m, UIForm*) { return m->Pop(); };
    sNext_form_pop = [](UIManager*) { return 0L; };
    assert(!manager.Push(&form) && !manager.draws);
    native_form_changes(1, [](int op, void* m, void*, ee_ui_form* f) { ++calls; return native_form_next(op, m, f); });
    assert(!manager.Push(&form) && manager.SwapForm(&form) == -9);
    assert(!manager.PopTo(&form) && calls == 3 && manager.draws == 2 && !changingForm);
    static int other;
    sNext_other_resize = [](EEUserInterface* u, unsigned long w, unsigned long, bool, bool) { u->width = w; };
    assert(patch_other_resolution([](int w, int h, int force, int flag) {
        ++other; native_resize_other(w, h, force, flag);
    }, nullptr));
    native_resize_editor(1600, 900); assert(!other && ui.width == 1600 && !resizingEditor);
    ui.ResizeGameScreen(1920, 1080, true, false); assert(other == 1 && ui.width == 1920);
    ui.ResizeGameScreen(1UL << 42, 1080, true, false); assert(other == 1 && ui.width == (1UL << 42));
}

int main()
{
    terrainAndQuake(); edges(); forms();
    GXDirectDraw draw;
    GXVERTEXBUFFERDESC desc{GXFVF_XYZ | GXFVF_NORMAL | GXFVF_DIFFUSE | GXFVF_TEX1, 5};
    GXVertexBuffer* vb;
    assert(draw.CreateVertexBuffer(&desc, &vb, 0) == GX_OK);
    void* data;
    unsigned long size;
    assert(vb->Lock(0, &data, &size) == GX_OK && data == vb->mVertices && size == 180);
    memset(data, 17, size);
    assert(vb->mVertices[size - 1] == 17);
    delete vb;
}
