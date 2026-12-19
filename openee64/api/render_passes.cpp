// Frame-local presentation callbacks. See docs/handoffs/a2-render-passes.md.
#include <algorithm>
#include <cmath>
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/GETerrainMesh.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GEPolygonArray.h"
#include "lle/GERasterizer.h"
#include "lle/GEMaterial.h"
#include "lle/GEModel.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GELight.h"
#include "lle/GEBitmap.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIAnchor.h"
#include "ee/EmpireEarth.h"
#include "ee/EEMap.h"
#include "ee/EEUnit.h"
#include "ee/EEPlayer.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/RTSGraphics.h"
#include "ee/EEGraphics.h"
#include "ee/EEGraphicObject.h"
#include "ee/EERenderLists.h"
#include "ee/EERenderObject.h"
#include "ee/EEEffect.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEDoppelganger.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEAreaEffectKindIDs.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"
#include "lle/SESoundManager.h"
#include "lle/U2DPoint.h"
#include "ee/EEEffect3D.h"
#include "ee/EEEffect2D.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEE3DStorm.h"
#include "ee/EEE3DRain.h"
#include "ee/EEE3DSnow.h"
#include "ee/EEE3DDisease.h"
#include "ee/EEE3DHurricane.h"
#include "ee/EEE3DVirus.h"
#include "ee/EEE2DParticle.h"
#include "ee/EEE3DParticle.h"
#include "ee/EEE3DWaterSplash.h"

// Frame picks return a referenced unit. The host checks HP and releases it.
// over: EERenderObject::PrepareFrameTerrain
extern "C" void (*sNext_frame_terrain)(EERenderObject*) __asm__(EE_MOD_DECORATED("?PrepareFrameTerrain@EERenderObject@@QEAAXXZ$next", AGE_NEXT_frame_terrain));
// over: EERenderObject::PickFrameUnits
extern "C" void (*sNext_frame_rectangle)(EERenderObject*, const GERectangle& inRectangle, EEPlayer* inPlayer) __asm__(EE_MOD_DECORATED("?PickFrameUnits@EERenderObject@@QEAAXAEBVGERectangle@@PEAVEEPlayer@@@Z$next", AGE_NEXT_frame_rectangle));
// over: EERenderObject::PickFrameUnit
extern "C" EEUnit* (*sNext_frame_mouse)(EERenderObject*) __asm__(EE_MOD_DECORATED("?PickFrameUnit@EERenderObject@@QEAAPEAVEEUnit@@XZ$next", AGE_NEXT_frame_mouse));

extern "C" { typedef int (*frame_flag)(void); }
static frame_flag sDuring;
extern "C" int patch_frame_passes(frame_flag during) {
    sDuring = during;
    return during != nullptr;
}
void EERenderObject::PrepareFrameTerrain() {
    if (!sDuring || !sDuring()) sNext_frame_terrain(this);
}
void EERenderObject::PickFrameUnits(const GERectangle& rect, EEPlayer *player) {
    if (!sDuring || !sDuring()) sNext_frame_rectangle(this, rect, player);
}
EEUnit *EERenderObject::PickFrameUnit() {
    return sDuring && sDuring() ? nullptr : sNext_frame_mouse(this);
}

// Use the same lock as queue construction, including any state restoration.
// When the producer and smoothing are disabled the callback takes no lock.
extern "C" {
typedef void (*release_draw)(void);
typedef int (*blend_particle)(void *, float, float *, int, const float *);
typedef float (*splash_age)(void *, float, float, int);
}
static frame_flag sEnter;
static release_draw sLeave;
static blend_particle sBlendParticle;
static splash_age sSplash;
extern "C" int patch_effect_passes(frame_flag enter, release_draw leave, blend_particle blend, splash_age splash) {
    if (!enter || !leave || !blend || !splash) return 0;
    sLeave = leave;
    sBlendParticle = blend;
    sSplash = splash;
    sEnter = enter;
    return 1;
}
namespace {
template<class T>
struct DrawValue {
    T& field;
    T saved;
    DrawValue(T& value, T draw) : field(value), saved(value) { field = draw; }
    ~DrawValue() { field = saved; }
    DrawValue(const DrawValue&) = delete;
};
struct DrawLock {
    bool held = sEnter && sEnter();
    ~DrawLock() { if (held) sLeave(); }
};
}
// over: EEE3DRain::DrawPass6
extern "C" long (*sNext_draw_rain)(EEE3DRain*) __asm__(EE_MOD_DECORATED("?DrawPass6@EEE3DRain@@UEAAJXZ$next", AGE_NEXT_draw_rain));
long EEE3DRain::DrawPass6() {
    DrawLock lock;
    return sNext_draw_rain(this);
}
// over: EEE3DSnow::DrawPass6
extern "C" long (*sNext_draw_snow)(EEE3DSnow*) __asm__(EE_MOD_DECORATED("?DrawPass6@EEE3DSnow@@UEAAJXZ$next", AGE_NEXT_draw_snow));
long EEE3DSnow::DrawPass6() {
    DrawLock lock;
    return sNext_draw_snow(this);
}
// over: EEE3DDisease::DrawPass5
extern "C" long (*sNext_draw_disease)(EEE3DDisease*) __asm__(EE_MOD_DECORATED("?DrawPass5@EEE3DDisease@@UEAAJXZ$next", AGE_NEXT_draw_disease));
long EEE3DDisease::DrawPass5() {
    DrawLock lock;
    return sNext_draw_disease(this);
}
// over: EEE3DVirus::DrawPass5
extern "C" long (*sNext_draw_virus)(EEE3DVirus*) __asm__(EE_MOD_DECORATED("?DrawPass5@EEE3DVirus@@UEAAJXZ$next", AGE_NEXT_draw_virus));
long EEE3DVirus::DrawPass5() {
    DrawLock lock;
    return sNext_draw_virus(this);
}
// over: EEE3DHurricane::DrawPass6
extern "C" long (*sNext_draw_hurricane)(EEE3DHurricane*) __asm__(EE_MOD_DECORATED("?DrawPass6@EEE3DHurricane@@UEAAJXZ$next", AGE_NEXT_draw_hurricane));
long EEE3DHurricane::DrawPass6() {
    DrawLock lock;
    return sNext_draw_hurricane(this);
}
// over: EEE3DParticle::DrawPass6
extern "C" long (*sNext_draw_particle)(EEE3DParticle*) __asm__(EE_MOD_DECORATED("?DrawPass6@EEE3DParticle@@UEAAJXZ$next", AGE_NEXT_draw_particle));
long EEE3DParticle::DrawPass6() {
    DrawLock lock;
    if (!lock.held) return sNext_draw_particle(this);
    const auto position = mPosition;
    const float saved[] = {position.GetX(), position.GetY(), position.GetZ(), mYaw, mPitch, mRoll, mLifeFraction};
    float draw[7];
    if (!sBlendParticle(this, mLastTime, draw, 7, saved)) return sNext_draw_particle(this);
    DrawValue<GE3DPoint> point(mPosition, GE3DPoint(draw[0], draw[1], draw[2]));
    DrawValue<float> yaw(mYaw, draw[3]), pitch(mPitch, draw[4]), roll(mRoll, draw[5]), age(mLifeFraction, draw[6]);
    return sNext_draw_particle(this);
}
// over: EEE2DParticle::DrawPass6
extern "C" long (*sNext_draw_2dparticle)(EEE2DParticle*) __asm__(EE_MOD_DECORATED("?DrawPass6@EEE2DParticle@@UEAAJXZ$next", AGE_NEXT_draw_2dparticle));
long EEE2DParticle::DrawPass6() {
    DrawLock lock;
    if (!lock.held) return sNext_draw_2dparticle(this);
    const auto position = mDrawPosition;
    const float saved[] = {position.GetX(), position.GetY(), position.GetZ(), mRotation, mDrawAge};
    float draw[5];
    if (!sBlendParticle(this, mLastTime, draw, 5, saved)) return sNext_draw_2dparticle(this);
    DrawValue<GE3DPoint> point(mDrawPosition, GE3DPoint(draw[0], draw[1], draw[2]));
    DrawValue<float> angle(mRotation, draw[3]), age(mDrawAge, draw[4]);
    return sNext_draw_2dparticle(this);
}
// over: EEE3DWaterSplash::DrawPass6
extern "C" long (*sNext_draw_watersplash)(EEE3DWaterSplash*) __asm__(EE_MOD_DECORATED("?DrawPass6@EEE3DWaterSplash@@UEAAJXZ$next", AGE_NEXT_draw_watersplash));
long EEE3DWaterSplash::DrawPass6() {
    DrawLock lock;
    if (!lock.held) return sNext_draw_watersplash(this);
    const float saved = mDrawAge;
    const auto life = mGraphicEffect ? mGraphicEffect->mDuration : 0;
    DrawValue<float> age(mDrawAge, life && life <= INT32_MAX ? sSplash(this, mAge, saved, int(life)) : saved);
    return sNext_draw_watersplash(this);
}
// over: GEModel::PrepareTransforms
extern "C" void (*sNext_model_transforms)(GEModel*) __asm__(EE_MOD_DECORATED("?PrepareTransforms@GEModel@@QEAAXXZ$next", AGE_NEXT_model_transforms));
extern "C" { typedef void (*blend_pose)(const float *, const float *, float, float *); }
static frame_flag sSmooth;
static blend_pose sBlendPose;
extern "C" int patch_model_transforms(frame_flag smooth, blend_pose blend) {
    if (!smooth || !blend) return 0;
    sBlendPose = blend;
    sSmooth = smooth;
    return 1;
}

// Match mt_frame's held-pose rule without exposing host array strides or
// modifying the animation's source matrices. A loop back uses its two ends.
static bool frame_pose(const GEModel& m, GETransformation& pose) {
    auto first = m.mGraphicsCurrentFrame, last = m.mGraphicsNextFrame;
    float k = m.mFractionalFramePosition;
    // Integer frame positions must still be exactly representable as floats.
    if (!m.mInternalTransforms || first >= m.mFrameCount || last >= m.mFrameCount ||
        first == last || !(k > 0 && k <= 1) || m.mFrameCount > (1UL << 24)) return false;
    auto start = [&](unsigned long i) {
        auto **frames = m.mVertexArrays;
        while (frames && i && frames[i] && frames[i - 1] == frames[i]) --i;
        return i;
    };
    if (first < last) {
        auto a = start(first), b = start(last);
        if (a >= b) { a = first; b = last; }
        float t = float(a) + k * float(b - a);
        first = std::min(b - 1, static_cast<unsigned long>(t));
        last = first + 1;
        k = t - float(first);
    }
    float from[16], to[16], mixed[16];
    static_assert(sizeof pose.mMatrix == sizeof mixed);
    std::memcpy(from, m.mInternalTransforms[first].mMatrix, sizeof from);
    std::memcpy(to, m.mInternalTransforms[last].mMatrix, sizeof to);
    if (std::memcmp(from, to, sizeof from) == 0) std::memcpy(mixed, from, sizeof mixed);
    else sBlendPose(from, to, k, mixed);
    for (float v : mixed) if (!std::isfinite(v)) return false;
    std::memcpy(pose.mMatrix, mixed, sizeof mixed);
    return true;
}
void GEModel::PrepareTransforms() {
    if (!sSmooth || !sSmooth()) return sNext_model_transforms(this);
    GETransformation pose(false), local(false), scaled(false);
    if (!frame_pose(*this, pose)) return sNext_model_transforms(this);
    pose.Apply(mGraphicsPreModelTransform, local);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) scaled.SetElement(r, c, local.GetElement(r, c) * mGraphicsScale);
        scaled.SetElement(r, 3, local.GetElement(r, 3));
    }
    for (int c = 0; c < 4; ++c) scaled.SetElement(3, c, c == 3 ? 1.0f : 0.0f);
    mGraphicsPostModelTransform.Apply(scaled, mGraphicsTransform);
    for (unsigned long i = 0; i < mSubModelCount; ++i) mSubModels[i]->PrepareTransforms();
}
