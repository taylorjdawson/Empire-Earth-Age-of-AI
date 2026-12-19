#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <vector>
#include "api/layer.h"
#include "lle/GETerrainMeshFlags.h"

struct GE3DPoint { float mX, mY, mZ; };
struct EECameraControl {
    GE3DPoint mStartFocus{}, mEndFocus{1, 2, 3};
    long mMode = 0;
    float GetZoom() const { return 0.75f; }
    void Scroll(float x, float y) { mEndFocus.mX += x; mEndFocus.mY += y; }
};
struct { EECameraControl mCameraControl; bool mInCinematic; } gWorld;
struct { float mCameraYaw = 1.25f; } gRenderEnvironment;
struct Settings {
    unsigned long mGameWindowWidth = 1920, mGameWindowHeight = 1080;
    float GetSideScrollSpeed() const { return 0.5f; }
    float GetGrabScrollSpeed() const { return 0.25f; }
    float GetMaxNumberOfSounds() const { return 0.875f; }
};
struct { Settings mSettings; } gGamePreferences;
bool gZoomEnabled, gFreeCamera, gOrthographicView;
struct UIForm { virtual ~UIForm() = default; };
struct EEUIFMainGame : UIForm {};
struct Derived : EEUIFMainGame {};
struct EEMouse {} *gMouse;
enum { kMouseZAxis = 2 };
struct ISEntity { long GetNormalizedValue() const { return -2; } };
struct ISMouse {
    ISEntity* wheel = nullptr;
    void GetEntity(unsigned long i, ISEntity*& axis) { assert(i == kMouseZAxis); axis = wheel; }
} *gISMouse;
struct GEWindow {
    unsigned long mWidth = 1280, mHeight = 720;
    unsigned long GetWidth() const { return mWidth; }
    unsigned long GetHeight() const { return mHeight; }
} *gGameWindow;
struct GETerrainMesh {
    struct Tile { unsigned char mWaterInfo; };
    struct Row { unsigned long mStart, mCount; Tile mTiles[2]; };
    unsigned long mTileRowCount = 1;
    Row mTileRows[1] = {{2, 2, {{1}, {0x81}}}};
    struct Point { float mZ = -2.5f; };
    struct GETMPointRow { unsigned long mStart = 2; Point mPoints[3]; };
    GETMPointRow rows[2];
    GETMPointRow* mPointRows = rows;
    double GetMeshZ(float, float) const;
#include "mesh.inc"
};
#include "height.inc"
struct UWideString {};
struct SEConductor {
    const UWideString* seen = nullptr;
    long SetMusicFolder(const UWideString& folder) { seen = &folder; return -15; }
};
static int actions;
struct EEAScroll {
    char largePoll[128];
    bool mScrollUp = false, mScrollLeft = false, mScrollDown = false, mScrollRight = false;
    unsigned long mElapsed = 0;
    EEAScroll() { actions++; }
    ~EEAScroll() { actions--; }
};
struct Node {};
struct Category {};
struct SESoundManager {
    std::vector<Node*> mChannels, mPaused;
    std::vector<Category*> mCategories;
    long SetMaxChannels(unsigned long n) { mChannels.resize(n); return -7; }
} *gSoundManager;
static long (*sNext_music_folder)(SEConductor*, const UWideString&) =
    [](SEConductor* c, const UWideString& folder) { return c->SetMusicFolder(folder); };
#include "adapters.inc"

enum { MIXER_SET_CHANNEL_SAMPLE, MIXER_PLAY_CHANNEL, MIXER_SET_SAMPLE_VOLUME };
using mix_set_fn = int (*)(int, void*);
using mix_play_fn = int (*)(int);
using mix_vol_fn = int (*)(void*, float);
mix_set_fn g_mix_set;
mix_play_fn g_mix_play;
mix_vol_fn g_mix_vol;
int hook_mix_set(int i, void* p) { return g_mix_set(i, p); }
int hook_mix_play(int i) { return g_mix_play(i); }
int hook_mix_vol(void* p, float v) { return g_mix_vol(p, v); }
void* slots[3];
void** mixer_fn_at(ee_mixer*, int k) { return slots[k] ? &slots[k] : nullptr; }
#define internal static
#include "sound.inc"

#define EE_MOD_NATIVE
#define REPLY(...) ((void)0)
static int bits;
static void scroll_set_ticks(ee_scroll* obj, unsigned long n) { layer::obj<EEAScroll>(obj)->mElapsed = n; }
static float camera_get_x(ee_camera* cam) { return camera_look_at(cam)[0]; }
static float camera_get_y(ee_camera* cam) { return camera_look_at(cam)[1]; }
static void hook_scroll_execute(ee_scroll* obj)
{
    const auto& scroll = *layer::obj<EEAScroll>(obj);
    assert(actions == 1 && scroll.mElapsed == 1);
    bits = 0;
    for (int i = 0; i < 4; i++)
        bits |= scroll_get_key(obj, i) << i;
    assert(bits == scroll.mScrollLeft + 2 * scroll.mScrollRight + 4 * scroll.mScrollUp + 8 * scroll.mScrollDown);
}
#include "command.inc"

int main()
{
    cmd_scrolltest(nullptr, "left 1");
    assert(bits == 1 && actions == 0);
    cmd_scrolltest(nullptr, "right 1");
    assert(bits == 2 && actions == 0);
    cmd_scrolltest(nullptr, "down 1");
    assert(bits == 4 && actions == 0);
    cmd_scrolltest(nullptr, "up 1");
    assert(bits == 8 && actions == 0);
    auto& cam = gWorld.mCameraControl;
    float* focus = camera_look_at(game_camera());
    camera_pan(-2, 5);
    focus[2] += 4;
    assert(focus[0] == -1 && focus[1] == 7 && cam.mEndFocus.mZ == 7 && cam.mStartFocus.mZ == 0);
    assert(camera_yaw() == 1.25f && scroll_speed() == 0.75f && scroll_setting() == 0.5f && grab_setting() == 0.25f);
    for (int i = 0; i < 8; i++) {
        gZoomEnabled = i & 1;
        gWorld.mInCinematic = i & 2;
        cam.mMode = i & 4 ? 3 : 0;
        assert(*game_screen_ready_at() == gZoomEnabled && *game_cinematic_at() == gWorld.mInCinematic);
        assert(wheel_zoom_free() == (i == 1 || i == 3 || i == 7));
    }
    gFreeCamera = gOrthographicView = true;
    assert(editor_is_on() && camera_fixed_view() && *game_camera_fixed_at());
    EEUIFMainGame game;
    Derived other;
    assert(!ui_form_is_game(nullptr) && ui_form_is_game(layer::as<ee_ui_form*>(&game)));
    assert(!ui_form_is_game(layer::as<ee_ui_form*>(&other)));
    assert(!input_mouse() && !game_mouse() && !mouse_wheel_notches());
    ISMouse mouse;
    EEMouse cursor;
    gMouse = &cursor;
    gISMouse = &mouse;
    assert(input_mouse() && game_mouse() && !mouse_wheel_notches());
    ISEntity wheel;
    mouse.wheel = &wheel;
    assert(mouse_wheel_notches() == -2);
    GEWindow window;
    gGameWindow = &window;
    auto w = game_window();
    int width = window_get_width(w), height = window_get_height(w);
    window_set_width(w, 800);
    window_set_height(w, 600);
    assert(window.mWidth == 800 && window.mHeight == 600 && game_res_w() == 1920 && game_res_h() == 1080);
    window_set_width(w, width);
    window_set_height(w, height);
    assert(window.mWidth == 1280 && window.mHeight == 720);
    GETerrainMesh terrain;
    assert(!mesh_has_tile(&terrain, 1, 0) && !mesh_has_tile(&terrain, 4, 0) && !mesh_has_tile(&terrain, 2, -1));
    assert(mesh_surface_z(&terrain, 2.5f, 0) == 0 && mesh_surface_z(&terrain, 3.5f, 0) == -2.5f);
    assert(!mesh_has_tile(&terrain, 2, 1));
    terrain.mPointRows[0].mPoints[0].mZ = 4;
    assert(mesh_z(&terrain, 2.5f, 0.5f) == 0.75f);
    assert(mesh_surface_z(&terrain, 2, 0) == 4);

    UWideString folder;
    SEConductor conductor;
    assert(set_music_folder(&conductor, &folder) == -15 && conductor.seen == &folder);
    SESoundManager manager;
    assert(!sound_manager());
    gSoundManager = &manager;
    auto sm = sound_manager();
    assert(sound_percent() == 0.875f && sound_paused_count(sm) == 0);
    assert(snd_set_max_channels(sm, 17) == -7 && manager.mChannels.size() == 17);
    Node node;
    Category cat;
    manager.mChannels[16] = &node;
    manager.mPaused = {&node, nullptr, &node};
    manager.mCategories = {nullptr, &cat};
    assert(layer::obj<Node>(sound_mgr_get_slots(sm)[16]) == &node && sound_paused_count(sm) == 3);
    auto cats = sound_mgr_get_cats_begin(sm);
    assert(sound_mgr_get_cats_end(sm) - cats == 2 && !cats[0] && layer::obj<Category>(cats[1]) == &cat);
    auto set = +[](int i, void*) { return i; };
    slots[0] = (void*)set;
    slots[1] = (void*)+[](int i) { return i + 1; };
    assert(!sound_mix_hooks(nullptr) && slots[0] == (void*)set && !g_mix_set);
    slots[2] = (void*)+[](void*, float v) { return (int)v; };
    assert(sound_mix_hooks(nullptr) && ((mix_play_fn)slots[1])(4) == 5 && ((mix_vol_fn)slots[2])(nullptr, 3) == 3);
}
