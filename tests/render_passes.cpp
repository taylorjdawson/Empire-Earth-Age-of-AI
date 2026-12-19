#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "api/layer.h"
#define LLE_API
#include "lle/GEColor.h"
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GE3DPoint.h"
#include <cmath>
#include <algorithm>
class GEOrientation {};
#include "lle/GETransformation.h"

struct EEPlayer {};
struct EEUnit { int refs; };
struct GERectangle {};
struct EERenderObject {
    void PrepareFrameTerrain();
    void PickFrameUnits(const GERectangle&, EEPlayer*);
    EEUnit *PickFrameUnit();
};
struct EEE3DRain { long DrawPass6(); };
struct EEE3DSnow { long DrawPass6(); };
struct EEE3DDisease { long DrawPass5(); };
struct EEE3DVirus { long DrawPass5(); };
struct EEE3DHurricane { long DrawPass6(); };
struct EEE3DParticle {
    GE3DPoint mPosition;
    float mYaw, mPitch, mRoll, mLifeFraction, mLastTime;
    long DrawPass6();
};
struct EEE2DParticle {
    GE3DPoint mDrawPosition;
    float mRotation, mDrawAge, mLastTime;
    long DrawPass6();
};
struct EEGraphicEffect { unsigned long mDuration; };
struct EEE3DWaterSplash {
    EEGraphicEffect *mGraphicEffect;
    float mAge, mDrawAge;
    long DrawPass6();
};
struct GEModel {
    GETransformation *mInternalTransforms;
    int **mVertexArrays;
    GEModel **mSubModels = nullptr;
    unsigned long mSubModelCount = 0, mFrameCount = 3, mGraphicsCurrentFrame = 0, mGraphicsNextFrame = 2;
    float mFractionalFramePosition = 0.5f, mGraphicsScale = 2;
    GETransformation mGraphicsPreModelTransform{false}, mGraphicsPostModelTransform{false}, mGraphicsTransform{false};
    void PrepareTransforms();
    void Stock();
};
#include "stock.inc"

static EEPlayer player;
static EEUnit hit{};
static GERectangle rect;
static int terrain, rectangles, depth, expected, stock, rain, clockReads;
static float wantedX, wantedAngle, wantedAge;
static bool failDraw;
static constexpr long big = 1L << 34;
static void sNext_frame_terrain(EERenderObject *) { ++terrain; }
static void sNext_frame_rectangle(EERenderObject *, const GERectangle& area, EEPlayer *p) {
    assert(&area == &rect && p == &player);
    ++rectangles;
}
static EEUnit *sNext_frame_mouse(EERenderObject *) { ++hit.refs; return &hit; }
static long sNext_draw_rain(EEE3DRain *) {
    assert(depth == expected);
    ++rain;
    return big;
}
static long sNext_draw_snow(EEE3DSnow *) {
    assert(depth == expected);
    ++expected;
    assert(EEE3DRain{}.DrawPass6() == big);
    --expected;
    return -4;
}
static long sNext_draw_disease(EEE3DDisease *) { assert(depth == expected); return 5; }
static long sNext_draw_virus(EEE3DVirus *) { assert(depth == expected); return 6; }
static long sNext_draw_hurricane(EEE3DHurricane *) { assert(depth == expected); return 7; }
static long sNext_draw_particle(EEE3DParticle *p) {
    assert(depth == expected && p->mPosition.GetX() == wantedX && p->mLifeFraction == wantedAge);
    assert(p->mYaw == wantedAngle && p->mPitch == 2 && p->mRoll == -2);
    if (failDraw) throw 9;
    return big;
}
static long sNext_draw_2dparticle(EEE2DParticle *p) {
    assert(depth == expected && p->mDrawPosition.GetX() == wantedX);
    assert(p->mRotation == wantedAngle && p->mDrawAge == wantedAge);
    return -7;
}
static long sNext_draw_watersplash(EEE3DWaterSplash *p) {
    assert(depth == expected && p->mDrawAge == wantedAge);
    p->mDrawAge = 1 - (1 - wantedAge) * (1 - wantedAge);
    return big;
}
static void sNext_model_transforms(GEModel *m) { ++stock; m->Stock(); }
#include "passes.inc"

#define internal static
#define EE_MOD_NATIVE
using LONGLONG = long long;
using LONG = int;
static int g_uc_during, g_uc_anim_smooth = 1, g_cp_smooth, g_cp_cs_ok = 1;
static int g_fx_on, g_fx_remake_cs, g_fx_remake_hooked;
static int rd_qpc_ms(int ms) { return ms; }
static void pt_clock() { assert(depth); ++clockReads; }
static int game_physics() { return 1; }
static float physics_get_time_ms(int) { return 100; }
static void os_lock_init(int *cs) { assert(cs == &g_fx_remake_cs); }
static void os_lock_enter(int *cs) { assert(cs == &g_fx_remake_cs); ++depth; }
static void os_lock_leave(int *cs) { assert(cs == &g_fx_remake_cs && depth); --depth; }
#include "policy.inc"

static void frame() {
    EERenderObject render;
    assert(render.PickFrameUnit() == &hit && --hit.refs == 0);
    assert(patch_frame_passes(uc_frame_during));
    for (int during : {0,1,0}) {
        g_uc_during = during;
        render.PrepareFrameTerrain();
        render.PickFrameUnits(rect, &player);
        auto *u = render.PickFrameUnit();
        if (during) assert(!u && hit.refs == 0);
        else assert(u == &hit && --u->refs == 0);
    }
    assert(terrain == 2 && rectangles == 2);
}

static void effects() {
    assert(EEE3DRain{}.DrawPass6() == big);
    assert(!patch_effect_passes(pt_enter_draw, nullptr, pt_blend, ws_progress));
    assert(fx_remake_install() && g_fx_remake_hooked);
    EEGraphicEffect fx{100};
    EEE3DWaterSplash splash{&fx, 0.5f, 0.5f};
    wantedAge = 0.5f;
    assert(splash.DrawPass6() == big && splash.mDrawAge == 0.75f && !clockReads);
    splash.mDrawAge = 0.5f;
    g_fx_on = expected = 1;
    assert(EEE3DSnow{}.DrawPass6() == -4 && rain == 2 && !depth);
    assert(EEE3DDisease{}.DrawPass5() == 5 && EEE3DVirus{}.DrawPass5() == 6 && EEE3DHurricane{}.DrawPass6() == 7);
    assert(splash.DrawPass6() == big && splash.mDrawAge == 0.5f && !clockReads);
    g_cp_smooth = 1;
    g_pt_show_ms = 75;
    g_pt_show_at = 1;
    wantedAge = 0.25f;
    assert(splash.DrawPass6() == big && splash.mDrawAge == 0.5f && !depth);
    EEE3DParticle p{{0,1,2}, 0,2,-2,0.25f,50};
    EEE2DParticle q{{0,1,2},0,0.25f,50};
    assert(p.DrawPass6() == big && q.DrawPass6() == -7);
    p.mPosition.SetX(2);
    q.mDrawPosition.SetX(2);
    p.mYaw = 1;
    q.mRotation = 5;
    p.mLifeFraction = q.mDrawAge = 0.75f;
    p.mLastTime = q.mLastTime = 100;
    wantedX = 1;
    wantedAge = wantedAngle = 0.5f;
    assert(p.DrawPass6() == big && p.mPosition.GetX() == 2 && p.mLifeFraction == 0.75f && p.mYaw == 1);
    failDraw = true;
    try { p.DrawPass6(); assert(false); } catch (int e) { assert(e == 9); }
    assert(!depth && p.mPosition.GetX() == 2 && p.mYaw == 1);
    wantedAngle = 5;
    assert(q.DrawPass6() == -7 && q.mDrawPosition.GetX() == 2 && q.mDrawAge == 0.75f && !depth);
    g_fx_on = g_cp_smooth = expected = 0;
}

static void translate(GETransformation& m, float x) {
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j) m.SetElement(i, j, float(i == j));
    m.SetElement(0, 3, x);
}
static void transforms() {
    GETransformation poses[] = {GETransformation(false), GETransformation(false), GETransformation(false)};
    for (int i = 0; i < 3; ++i) translate(poses[i], float(i) * 10);
    int a, b;
    int *arrays[] = {&a, &a, &b};
    GEModel root{poses, arrays}, child{poses, arrays};
    GEModel *sub = &child;
    root.mSubModelCount = 1;
    root.mSubModels = &sub;
    for (GEModel *m : {&root, &child}) {
        translate(m->mGraphicsPreModelTransform, 1);
        translate(m->mGraphicsPostModelTransform, 2);
    }
    assert(patch_model_transforms(pt_smoothing, mt_blend));
    root.PrepareTransforms();
    assert(stock == 2 && root.mGraphicsTransform.GetElement(0,3) == 3);
    g_cp_smooth = 1;
    root.mGraphicsCurrentFrame = 1;
    root.mFractionalFramePosition = 0.25f;
    child.mGraphicsCurrentFrame = 2;
    child.mGraphicsNextFrame = 0;
    root.PrepareTransforms();
    assert(stock == 2 && root.mGraphicsTransform.GetElement(0,3) == 8);
    assert(child.mGraphicsTransform.GetElement(0,3) == 13 && poses[1].GetElement(0,3) == 10);
    float actual[4][4];
    memcpy(actual, root.mGraphicsTransform.mMatrix, sizeof actual);
    translate(poses[1], 5);
    root.Stock();
    assert(!memcmp(actual, root.mGraphicsTransform.mMatrix, sizeof actual));
    root.mGraphicsNextFrame = 99;
    root.PrepareTransforms();
    assert(stock == 3);
}
int main() { frame(); effects(); transforms(); }
