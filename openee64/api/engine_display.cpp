// Age of AI on OpenEE64: the names of his game/api/engine_display.c (and gen/engine_display.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include "gx/GX.h"
#include "lle/LowLevelEngine.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "dx7/DX7StandardVertexArray.h"
#include "gx/GX.h"
#include <cstddef>
#include "lle/GEVertexArray.h"
#include "lle/LowLevelEngineCore.h"
#include "lle/UString.h"
#include "lle/UWideString.h"
#include "lle/URandom.h"
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GE3DPoint.h"
#include "lle/GE3DLine.h"
#include "lle/GE3DPlane.h"
#include "lle/GEOrientation.h"
#include "lle/GETransformation.h"
#include "lle/TSScheduler.h"
#include "lle/UReferenceCounter.h"
#include "lle/FSFileSpec.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/U2DRectangle.h"
#include "lle/GERasterizer.h"
#include "lle/GE2DVertex.h"
#include "lle/GEBitmap.h"
#include "lle/GEBoundingBox.h"
#include "lle/GEFont.h"
#include "lle/GELight.h"
#include "lle/GELine.h"
#include "lle/GEPolygonGroup.h"
#include "lle/GEMaterial.h"
#include "lle/GEPolygon.h"
#include "lle/GEPolygonArray.h"
#include "lle/GEVertex.h"
#include "lle/GEModel.h"
#include "lle/GEModelManager.h"
#include "lle/GEMovie.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GEPoint.h"
#include "lle/GEQuaternion.h"
#include "lle/GERhombus.h"
#include "lle/GETextureSet.h"
#include "lle/U2DFractal.h"
#include "lle/GETerrainMesh.h"
#include "lle/GEText.h"
#include <math.h>
#include <stdint.h>
#include <float.h>
#include "dx7/DX7Rasterizer.h"
#include "dx7/DX7PolygonArray.h"
#include "dx7/DX7Surface.h"
#include "dx7/DX7Screen.h"
#include "dx7/DX7Movie.h"
#include <vector>
#include <algorithm>
#include "ee/EETileLocation.h"
#include "lle/FSFile.h"
#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/EEMiniMap.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEButtonObject.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEDoppelgangerManager.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/UReferenceContainer.h"
#include "ee/EEUserInterface.h"
#include "ee/EEPhysics.h"
#include "ee/EEAreaUtilities.h"
#include "lle/U2DPoint.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "lle/UResourceFile.h"
#include "ee/EEAIArea.h"
#include "ee/EETown.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEUnitClassImprovement.h"
#include "lle/NEMessage.h"
#include "ee/EESavedGroup.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEHerd.h"
#include "ee/EEVectorIO.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EETeam.h"
#include "ee/EEUUUnitFunctor.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIEHotKeyEvents.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include "ee/EEAnimal.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModEvents.h"
#include "ee/EEModProperties.h"
#include "lle/ISKeyCode.h"
#include "ee/EEModOverride.h"
#include <stdio.h>
#include <string.h>
#include <typeinfo>
#include "lle/UMemoryPool.h"
#include "lle/UList.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEAEManager.h"
#include "ee/EEAIContinent.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEAIRandom.h"
#include "ee/EEWheel.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEPathManager.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEGameSound.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUnitAction.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGAttackGround.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEUGGather.h"
#include "ee/EEAIPathSector.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPAttackCommander.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include "lle/ESChecksum.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEModOverride.h"
#include "lle/Input System.h"
#include "lle/ISEntity.h"
#include "lle/ISMouse.h"
#include "ee/EEMouse.h"
#include "ee/EEGraphics.h"
#include "ee/EERenderLists.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "lle/TMPoll.h"
#include "ee/EEAction.h"
#include "ee/EEAScroll.h"
#include <new>
#include "ee/EEModCamera.h"
#include <atomic>
#include <cmath>
#include "api/layer.h"

extern "C" ee_camera *game_camera(void)
{
    return layer::as<ee_camera *>(&gWorld.mCameraControl);
}

extern "C" float *camera_look_at(const ee_camera *cam)
{
    // The anchor adjusts the destination Z in place, independently of the start of the blend.
    static_assert(sizeof(GE3DPoint) == 3 * sizeof(float));
    return layer::as<float *>(&layer::obj<EECameraControl>(cam)->mEndFocus);
}

extern "C" void camera_pan(float dx, float dy)
{
    gWorld.mCameraControl.Scroll(dx, dy);
}

extern "C" float camera_yaw(void)
{
    return gRenderEnvironment.mCameraYaw;
}

extern "C" float scroll_speed(void)
{
    return gWorld.mCameraControl.GetZoom();
}

extern "C" float scroll_setting(void)
{
    return gGamePreferences.mSettings.GetSideScrollSpeed();
}

extern "C" float grab_setting(void)
{
    return gGamePreferences.mSettings.GetGrabScrollSpeed();
}

// cmd_scrolltest owns one temporary action. Its native poll and pointers need the host's size.
extern "C" size_t native_scroll_size(void)
{
    return sizeof(EEAScroll);
}

extern "C" void scroll_action_init(ee_scroll *obj)
{
    ::new (static_cast<void *>(obj)) EEAScroll();
}

extern "C" void native_scroll_destroy(ee_scroll *obj)
{
    layer::obj<EEAScroll>(obj)->~EEAScroll();
}

// scroll_move consumes left, right, top (+Y), bottom (-Y), matching EEAScroll::Update.
static constexpr bool EEAScroll::*scrollKeys[] = {
    &EEAScroll::mScrollLeft, &EEAScroll::mScrollRight, &EEAScroll::mScrollUp, &EEAScroll::mScrollDown
};

extern "C" uint8_t scroll_get_key(const ee_scroll *s, int k)
{
    return layer::obj<EEAScroll>(s)->*scrollKeys[k];
}

extern "C" void scroll_set_key(ee_scroll *s, int k, uint8_t v)
{
    layer::obj<EEAScroll>(s)->*scrollKeys[k] = v != 0;
}

extern "C" int editor_is_on(void)
{
    return gFreeCamera;
}

extern "C" uint8_t *game_cinematic_at(void)
{
    return layer::as<uint8_t *>(&gWorld.mInCinematic);
}

extern "C" uint8_t *game_camera_fixed_at(void)
{
    return layer::as<uint8_t *>(&gOrthographicView);
}

extern "C" int camera_fixed_view(void)
{
    return gOrthographicView;
}

extern "C" uint8_t *game_screen_ready_at(void)
{
    return layer::as<uint8_t *>(&gZoomEnabled);
}

extern "C" int wheel_zoom_free(void)
{
    // EEUIEWheelZoom::ProcessEvent resets mode 3 outside cinematics.
    return gZoomEnabled && (gWorld.mInCinematic || gWorld.mCameraControl.mMode != 3);
}

extern "C" int ui_form_is_game(const ee_ui_form *f)
{
    const UIForm* form = layer::obj<UIForm>(f);
    return form && typeid(*form) == typeid(EEUIFMainGame);
}

extern "C" ee_mouse *game_mouse(void)
{
    return layer::as<ee_mouse *>(gMouse);
}

extern "C" ee_input_mouse *input_mouse(void)
{
    return layer::as<ee_input_mouse *>(gISMouse);
}

extern "C" int mouse_wheel_notches(void)
{
    ISEntity* theWheel = nullptr;
    if (gISMouse)
        gISMouse->GetEntity(kMouseZAxis, theWheel);
    return theWheel ? layer::as<int>(theWheel->GetNormalizedValue()) : 0;
}

extern "C" ee_window *game_window(void)
{
    return layer::as<ee_window *>(gGameWindow);
}

// The menu temporarily changes the logical size only. Resize would also resize the platform window.
extern "C" int window_get_width(const ee_window *o)
{
    return layer::as<int>(layer::obj<GEWindow>(o)->GetWidth());
}

extern "C" int window_get_height(const ee_window *o)
{
    return layer::as<int>(layer::obj<GEWindow>(o)->GetHeight());
}

extern "C" void window_set_width(ee_window *o, int v)
{
    layer::obj<GEWindow>(o)->mWidth = static_cast<uint32_t>(v);
}

extern "C" void window_set_height(ee_window *o, int v)
{
    layer::obj<GEWindow>(o)->mHeight = static_cast<uint32_t>(v);
}

// editor_key_size wants the Game Settings selection even after a windowed resize.
extern "C" int game_res_w(void)
{
    return layer::as<int>(gGamePreferences.mSettings.mGameWindowWidth);
}

extern "C" int game_res_h(void)
{
    return layer::as<int>(gGamePreferences.mSettings.mGameWindowHeight);
}

extern "C" int mesh_has_tile(const void *mesh, int x, int y)
{
    return layer::obj<GETerrainMesh>(mesh)->GetIsValidTile(x, y);
}

extern "C" float mesh_z(const void *mesh, float x, float y)
{
    return static_cast<float>(layer::obj<GETerrainMesh>(mesh)->GetMeshZ(x, y));
}

extern "C" float mesh_surface_z(const void *mesh, float x, float y)
{
    float z = mesh_z(mesh, x, y);
    if (!(z < 0) || !(x >= 0) || !(y >= 0) || !mesh_has_tile(mesh, (int)x, (int)y))
        return z;
    // Keep the seabed in AoC space, otherwise stop the camera at water level.
    return (layer::obj<GETerrainMesh>(mesh)->GetWaterInfo((int)x, (int)y) & kWaterInfoSpace) ? z : 0.0f;
}

extern "C" vec3 box_get_max(const ee_box *o)
{
    const GE3DPoint& thePoint = layer::obj<GEBoundingBox>(o)->mTopRightBack;
    vec3 theResult = { thePoint.mX, thePoint.mY, thePoint.mZ };
    return theResult;
}

extern "C" vec3 box_get_min(const ee_box *o)
{
    const GE3DPoint& thePoint = layer::obj<GEBoundingBox>(o)->mBottomLeftFront;
    vec3 theResult = { thePoint.mX, thePoint.mY, thePoint.mZ };
    return theResult;
}

extern "C" uint32_t display_vb_vertices(void)
{
    // the vertex buffer's room in the one exe (DX7Rasterizer.cpp:748 built without EE_AOC): no name of ours
    return 0x98a;
}

extern "C" void *ghost_units(void)
{
    return &gWorld.mGhostUnits;
}

extern "C" const char *model_texture_name(const ee_model *m, uint32_t k)
{
    const char* theText = layer::obj<GEModel>(m)->mTextureFilenames[k].mString;
    return theText ? theText : "";
}

extern "C" ee_unit_stats *player_stats_of(const ee_player *p, int type_id)
{
    return layer::as<ee_unit_stats *>(layer::obj<EEPlayer>(p)->mUnitClassUpgrades[layer::as<size_t>(type_id)]);
}

extern "C" void *vector_first(const void *v)
{
    // v is unit_inside_at(f) - 4: unit_inside_at's image is { begin, end, capacity }, so + 4 is its begin
    return *reinterpret_cast<void *const *>(static_cast<const uint8_t *>(v) + 4);
}

extern "C" ee_vertex *vertex_at(ee_vertex *data, uint32_t i)
{
    return layer::as<ee_vertex *>(layer::obj<GXVERTEX>(data) + i);
}

extern "C" float vertex_get_u(const ee_vertex *o)
{
    return layer::obj<GXVERTEX>(o)->tu;
}

extern "C" float vertex_get_v(const ee_vertex *o)
{
    return layer::obj<GXVERTEX>(o)->tv;
}

extern "C" vec3 *vertex_normal_at(const ee_vertex *o)
{
    static_assert(offsetof(GXVERTEX, nx) == 12 && offsetof(GXVERTEX, ny) == 16 && offsetof(GXVERTEX, nz) == 20, "nx, ny, nz are his vec3");
    static_assert(sizeof(vec3) == 12, "his vec3 is three floats");
    return reinterpret_cast<vec3 *>(&layer::obj<GXVERTEX>(o)->nx);
}

extern "C" vec3 *vertex_point_at(const ee_vertex *o)
{
    static_assert(offsetof(GXVERTEX, x) == 0 && offsetof(GXVERTEX, y) == 4 && offsetof(GXVERTEX, z) == 8, "x, y, z are his vec3");
    static_assert(sizeof(vec3) == 12 && sizeof(GXVERTEX) == 32, "his vertex is eight floats");
    return reinterpret_cast<vec3 *>(&layer::obj<GXVERTEX>(o)->x);
}

extern "C" void vertex_set_u(ee_vertex *o, float v)
{
    layer::obj<GXVERTEX>(o)->tu = v;
}

extern "C" void vertex_set_v(ee_vertex *o, float v)
{
    layer::obj<GXVERTEX>(o)->tv = v;
}

extern "C" uint32_t vertex_size(void)
{
    return layer::as<uint32_t>(sizeof(GXVERTEX));
}

extern "C" uint32_t vertices_get_count(const ee_vertices *o)
{
    return layer::as<uint32_t>(layer::obj<GEVertexArray>(o)->GetSize());
}

extern "C" ee_vertex *vertices_get_data(const ee_vertices *o)
{
    return layer::as<ee_vertex *>(layer::obj<DX7StandardVertexArray>(o)->mVertices);
}

extern "C" uint32_t vertices_get_type(ee_vertices *vertices)
{
    return layer::as<uint32_t>(layer::obj<GEVertexArray>(vertices)->GetType());
}
extern "C" void wstring_assign(void *to, const void *from)
{
    *layer::obj<UWideString>(to) = *static_cast<const UWideString*>(from);
}


// a material's triangles per level of detail (his material_lod_first / _count, set_): OpenEE64 keeps them as
// unsigned longs (8 bytes on Linux and macOS), which his uint32_t* cannot step through - one value at a time instead,
// the same names on the retail build (dll/game/api/engine_display.c)
extern "C" uint32_t material_lod_first(const ee_material *m, unsigned lod)
{
    return static_cast<uint32_t>(layer::obj<GEMaterial>(m)->mPolygonStartingIndices[lod]);
}
extern "C" uint32_t material_lod_count(const ee_material *m, unsigned lod)
{
    return static_cast<uint32_t>(layer::obj<GEMaterial>(m)->mPolygonRangeLengths[lod]);
}
extern "C" void material_set_lod_first(ee_material *m, unsigned lod, uint32_t v)
{
    layer::obj<GEMaterial>(m)->mPolygonStartingIndices[lod] = v;
}
extern "C" void material_set_lod_count(ee_material *m, unsigned lod, uint32_t v)
{
    layer::obj<GEMaterial>(m)->mPolygonRangeLengths[lod] = v;
}

// over: EEGetDamageTagPoints
// Both damage steps borrow the list for its count. The native callback only
// reports malformed media. Never expose a C++ map or a list address as an int.
static void (*sDamagePoints)(void);
extern "C" int patch_damage_points(void (*report)(void))
{
    if (!report || (sDamagePoints && sDamagePoints != report))
        return 0;
    sDamagePoints = report;
    return 1;
}

extern "C" EETagPointList* (*sNext_damage_points)(EEGraphicObject*, unsigned long, long)
    __asm__(EE_MOD_DECORATED("?EEGetDamageTagPoints@@YAPEAVEETagPointList@@PEAVEEGraphicObject@@KJ@Z$next", AGE_NEXT_damage_points));

EETagPointList* EEGetDamageTagPoints(EEGraphicObject* inObject, unsigned long inPart, long inKind)
{
    if (sDamagePoints) {
        bool invalid = !inObject || inPart >= sizeof(inObject->mModels) / sizeof(inObject->mModels[0]) ||
                       !inObject->mModels[inPart];
        if (!invalid) {
            const auto& kinds = inObject->mTagPointMaps;
            const auto kind = kinds.find(inKind);
            invalid = kind != kinds.end() && !kind->second;
        }
        if (invalid) {
            sDamagePoints();
            return nullptr;
        }
    }
    return sNext_damage_points(inObject, inPart, inKind);
}

// over: EEGetCameraRange
extern "C" float (*sNext_camera_range)(long)
    __asm__(EE_MOD_DECORATED("?EEGetCameraRange@@YAMJ@Z$next", AGE_NEXT_camera_range));

// camera.c writes the mod's working values. Only RenderTo's own thread uses the map range.
static thread_local bool mapCapture;
static float captureEye, captureRear;
extern "C" void native_camera_capture(float eye, float rear)
{
    if (std::isfinite(eye) && eye < 0 && std::isfinite(rear) && rear > 0) {
        captureEye = eye;
        captureRear = rear;
    }
}

// The renderer and camera use only the published values. Zero leaves a field to the next mod.
static float cameraEye, cameraRear, cameraFov;
static std::atomic<float> publishedEye{0}, publishedRear{0}, publishedLift{0}, publishedFov{0};

// The module installs during EEModMain, before the loader fills $next.
using CameraUpdate = void (*)();
static CameraUpdate cameraUpdate;
extern "C" int camera_shape_open(CameraUpdate update)
{
    if (!update || (cameraUpdate && cameraUpdate != update))
        return 0;
    cameraUpdate = update;
    return 1;
}

extern "C" float *camera_eye_far_at(void) { return &cameraEye; }
extern "C" float *camera_far_at(void) { return &cameraRear; }
extern "C" float *camera_fov_at(void) { return &cameraFov; }

extern "C" int camera_lift_reach_set(float tiles)
{
    if (!std::isfinite(tiles) || tiles <= 0)
        return 0;
    publishedLift.store(tiles);
    return 1;
}

extern "C" void native_camera_publish(void)
{
    publishedEye.store(std::isfinite(cameraEye) && cameraEye < 0 ? cameraEye : 0);
    publishedRear.store(std::isfinite(cameraRear) && cameraRear > 0 ? cameraRear : 0);
    publishedFov.store(cameraFov > 0 && cameraFov < 3.14159265f ? cameraFov : 0);
}

float EEGetCameraRange(long inKind)
{
    float value = 0;
    // RenderTo restores gOrthographicView *before* its last SetZoom / Update.
    if (mapCapture && gOrthographicView) {
        if (inKind == kCameraRangeEye) return captureEye;
        if (inKind == kCameraRangeRear) return captureRear;
    }
    switch (inKind) {
    case kCameraRangeEye: value = publishedEye.load(); break;
    case kCameraRangeRear: value = publishedRear.load(); break;
    case kCameraRangeLift: value = publishedLift.load(); break;
    case kCameraRangeFov:
        // EECameraControl::Update reads FOV after the blend advances and before rear clipping.
        if (cameraUpdate && !mapCapture)
            cameraUpdate();
        value = publishedFov.load();
        break;
    }
    return value != 0 ? value : sNext_camera_range(inKind);
}

// over: EEGraphics::RenderTo
extern "C" void (*sNext_capture)(EEGraphics*, EEScreenCapture*)
    __asm__(EE_MOD_DECORATED("?RenderTo@EEGraphics@@UEAAXPEAUEEScreenCapture@@@Z$next", AGE_NEXT_capture));

void EEGraphics::RenderTo(EEScreenCapture* capture)
{
    // The requester owns the native long, surface and completion event. SaveScreenShot
    // still signals that event. A nested screen capture inherits its caller's view.
    struct Restore {
        bool previous = mapCapture;
        ~Restore() { mapCapture = previous; }
    } restore;
    if (capture && capture->mWidth != -1 && captureEye != 0)
        mapCapture = true;
    sNext_capture(this, capture);
}

// Render collection. The inputs include plain matrix buffers and copies of
// physical-model locations. Only call engine methods on live C++ objects.
#include "ee/RTSGraphics.h"
#include "ee/EERenderObject.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEModManager.h"
#include "ee/EEResourceType.h"
#include <iterator>

static_assert(sizeof(GETransformation::mMatrix) == 16 * sizeof(float));
static void read_matrix(GETransformation& value, const void *src) {
    std::memcpy(value.mMatrix, src, sizeof value.mMatrix);
}
static void write_matrix(void *dst, const GETransformation& value) {
    std::memcpy(dst, value.mMatrix, sizeof value.mMatrix);
}
extern "C" void transform_assign(void *t, const void *from) {
    std::memmove(t, from, sizeof(GETransformation::mMatrix));
}
extern "C" void transform_identity(void *t) {
    GETransformation value(false);
    value.MakeIdentity();
    write_matrix(t, value);
}
extern "C" void transform_set_position(void *t, float x, float y, float z) {
    GETransformation value(false);
    read_matrix(value, t);
    value.SetPosition(x, y, z);
    write_matrix(t, value);
}
extern "C" void transform_scale(void *t, float x, float y, float z) {
    GETransformation value(false);
    read_matrix(value, t);
    value.Scale(x, y, z);
    write_matrix(t, value);
}
template<class T>
static void render_apply(const void *t, const float *in, float *out) {
    GETransformation value(false);
    read_matrix(value, t);
    T input(in[0], in[1], in[2]), result;
    value.Apply(input, result);
    out[0] = result.mX;
    out[1] = result.mY;
    out[2] = result.mZ;
}
extern "C" void transform_apply(const void *t, const float *in, float *out) {
    render_apply<GE3DPoint>(t, in, out);
}
extern "C" void transform_apply_vector(const void *t, const float *v, float *out) {
    render_apply<GEVector>(t, v, out);
}
typedef void (__thiscall *transform_mul_fn)(const float *, const float *, float *);
static void __thiscall render_multiply(const float *t, const float *other, float *out) {
    GETransformation left(false), right(false), result(false);
    read_matrix(left, t);
    read_matrix(right, other);
    left.Apply(right, result);
    write_matrix(out, result);
}
extern "C" transform_mul_fn transform_mul_export(void) { return render_multiply; }

// Use the host method for stock opacity, including the mod event and its
// separate see-through decision. The optional copied walk needs its inputs.
extern "C" uint8_t ro_units_opacity(ee_ro_units *ro, ee_unit *u, float *opacity) {
    return layer::obj<EERenderObject>(ro)->GetUnitOpacity(layer::obj<EEUnit>(u), *opacity);
}
extern "C" void *opacity_viewport(void) { return &gViewport; }
extern "C" const void *opacity_view_inverse(void) { return gViewport.GetCameraInverse().mMatrix; }
extern "C" float viewport_near(const void *vp) { return layer::obj<GEViewport>(vp)->GetFrontClippingDistance(); }
extern "C" float viewport_far(const void *vp) { return layer::obj<GEViewport>(vp)->GetRearClippingDistance(); }

// GetUnitOpacity and FillObject in EERenderObject.cpp, including the float
// subtraction used for the cloak range in EECloakingUtilities.cpp.
struct opacity_consts { float hidden, one, cloaked, zero, front, half, range; };
extern "C" opacity_consts opacity_consts_now(void) {
    constexpr float cloak = 0.6f;
    return {0.35f, 1.0f, cloak, 0.0f, 0.5f, 0.5f, 1.0f - cloak};
}
extern "C" float tree_shift(void) { return 0.125f; }
extern "C" int unit_moved(const ee_unit *u) { return (layer::obj<EEUnit>(u)->mHiddenFlags & kHiddenFlagMoved) != 0; }
extern "C" int unit_dead(const ee_unit *u) { return layer::obj<EEComplexUnit>(u)->GetCommandType() == kActionDead; }
extern "C" int unit_rotting(const ee_unit *u) { return layer::obj<EEComplexUnit>(u)->GetCommandType() == kActionUnitRotting; }
extern "C" int32_t player_stance_to(const ee_player *p, int index) {
    auto *player = layer::obj<EEPlayer>(p);
    if (!player || size_t(index) >= std::size(player->mEnemies)) return -1;
    return static_cast<int32_t>(player->GetEnemy(index));
}

extern "C" int unit_holds_food(const ee_unit *u) {
    const auto *unit = layer::obj<EEUnit>(u);
    return unit->GetResourceType() == kResourceFood && unit->GetResourceAmount() > 0;
}
// The generated CountTree and CountUnit calls consume the analyzer, not its manager.
extern "C" uint8_t *engine_display_ambient_sounds_at(void) {
    return reinterpret_cast<uint8_t *>(&gAmbientSoundManager.mAnalyzer);
}
extern "C" int tree_has_ambient(const ee_unit_type *t) {
    return layer::obj<EEUnitClass>(t)->mResourceType == kResourceWood || gModManager.FindActive("unearthed.aoc") != nullptr;
}

// Physical placements. A copied pose is just sixteen floats. The model
// pointer is usable under the read lock, or for matching a slot at capture.
extern "C" ee_dmg_model *unit_graphics(ee_unit *unit) {
    return layer::as<ee_dmg_model *>(layer::obj<EEUnit>(unit)->GetModel());
}
extern "C" ee_model *native_copy_pose(const ee_unit *cu, float *pose) {
    const auto& physical = layer::obj<EEComplexUnit>(cu)->mPhysicalModel;
    write_matrix(pose, physical.GetLocation());
    return layer::as<ee_model *>(physical.GetModel());
}
extern "C" uint32_t native_turret_count(const ee_unit *cu, const ee_dmg_model *graphics) {
    const auto *unit = layer::obj<EEComplexUnit>(cu);
    if (!graphics || !unit->mTurretAngles || unit->mNumTurretAngles <= 0) return 0;
    auto n = layer::obj<EEGraphicObject>(graphics)->GetNumParts();
    return static_cast<uint32_t>(std::min(n, static_cast<unsigned long>(unit->mNumTurretAngles)));
}

// Model references are not atomic. The supplying table (or locked world)
// owns this borrow throughout Intersects. Detach it before the base destructor.
class RenderBorrow final : public GEPhysicalModel {
public:
    explicit RenderBorrow(GEModel *model) { mModel = model; }
    RenderBorrow(const RenderBorrow&) = delete;
    RenderBorrow& operator=(const RenderBorrow&) = delete;
    ~RenderBorrow() { mModel = nullptr; }
};
extern "C" int native_model_visible(const float *pose, ee_model *model, uint32_t frame, float scale) {
    auto *source = layer::obj<GEModel>(model);
    if (!source || frame >= source->GetFrameCount()) return 0;
    RenderBorrow physical(source);
    read_matrix(physical.mLocation, pose);
    physical.SetScale(scale);
    physical.SetFrame(frame);
    return physical.Intersects(gViewport, gOrthographicView);
}

// over: EECameraGroundZ
extern "C" double (*sNext_camera_ground)(const GETerrainMesh*, float, float)
    __asm__(EE_MOD_DECORATED("?EECameraGroundZ@@YANPEBVGETerrainMesh@@MM@Z$next", AGE_NEXT_camera_ground));
// over: EECursorGroundZ
extern "C" double (*sNext_cursor_ground)(const GETerrainMesh*, float, float)
    __asm__(EE_MOD_DECORATED("?EECursorGroundZ@@YANPEBVGETerrainMesh@@MM@Z$next", AGE_NEXT_cursor_ground));

using GroundSample = float (__thiscall *)(const void*, float, float);
static GroundSample cameraGround, cursorGround;

extern "C" int patch_camera_lift_z(GroundSample sample)
{
    if (!sample || (cameraGround && cameraGround != sample)) return 0;
    cameraGround = sample;
    return 2;   // GetGroundPoint and SetLocation, both through EECameraGroundZ
}

extern "C" int patch_cursor_ground_z(GroundSample sample)
{
    if (!sample || (cursorGround && cursorGround != sample)) return 0;
    cursorGround = sample;
    return 1;
}

double EECameraGroundZ(const GETerrainMesh* mesh, float x, float y)
{
    return cameraGround ? cameraGround(mesh, x, y) : sNext_camera_ground(mesh, x, y);
}

double EECursorGroundZ(const GETerrainMesh* mesh, float x, float y)
{
    // Preserve the unrounded height and earlier mods on every valid tile.
    if (!cursorGround || (std::fabs(x) < 65536 && std::fabs(y) < 65536 &&
                          mesh_has_tile(mesh, int(std::floor(x)), int(std::floor(y)))))
        return sNext_cursor_ground(mesh, x, y);
    return cursorGround(mesh, x, y);
}

// over: EEApplyQuakeCamera
extern "C" void (*sNext_quake_camera)(EECameraControl*, const GE3DPoint&, const GE3DPoint&)
    __asm__(EE_MOD_DECORATED("?EEApplyQuakeCamera@@YAXPEAVEECameraControl@@AEBVGE3DPoint@@1@Z$next", AGE_NEXT_quake_camera));

using QuakeOffset = int (*)(float, float);
static QuakeOffset quakeOffset;
extern "C" void native_quake_camera(QuakeOffset offset)
{
    quakeOffset = offset;
}

void EEApplyQuakeCamera(EECameraControl* camera, const GE3DPoint& origin, const GE3DPoint& target)
{
    if (!quakeOffset || !quakeOffset(target.mX - origin.mX, target.mY - origin.mY))
        sNext_quake_camera(camera, origin, target);
}

// over: RTSFrameIdleDelay
extern "C" unsigned long (*sNext_frame_idle)(double)
    __asm__(EE_MOD_DECORATED("?RTSFrameIdleDelay@@YAKN@Z$next", AGE_NEXT_frame_idle));
static int idleMode;
extern "C" void native_frame_wait(int mode)
{
    idleMode = mode;
}

unsigned long RTSFrameIdleDelay(double elapsed)
{
    if (idleMode == 1 || (idleMode == 2 && elapsed >= 0 && elapsed < 0.1))
        return 0;
    return sNext_frame_idle(elapsed);
}

// over: EEAScroll::Update
extern "C" bool (*sNext_edge_update)(EEAScroll*, const GE2DPoint&)
    __asm__(EE_MOD_DECORATED("?Update@EEAScroll@@QEAA_NAEBVGE2DPoint@@@Z$next", AGE_NEXT_edge_update));
// over: EEScrollEdges
extern "C" void (*sNext_edge_frame)(float)
    __asm__(EE_MOD_DECORATED("?EEScrollEdges@@YAXM@Z$next", AGE_NEXT_edge_frame));
// over: EEAScroll::Virtual4
extern "C" void (*sNext_edge_action)(EEAScroll*)
    __asm__(EE_MOD_DECORATED("?Virtual4@EEAScroll@@UEAAXXZ$next", AGE_NEXT_edge_action));

// The base and expansion own the full-screen, frozen mouse and grab checks. Copy only
// their accepted directions, never the UI action, which can die before the next frame.
using EdgeMove = void (*)(float, int);
using EdgeClock = uint32_t (*)();
static EdgeMove edgeMove;
static EdgeClock edgeClock;
static std::atomic<uint64_t> edgeReport{0};

extern "C" void native_edge_scroll(EdgeMove move, EdgeClock clock)
{
    edgeClock = clock;
    edgeMove = clock ? move : nullptr;
    edgeReport.store(0);
}

static unsigned edgeMask(const EEAScroll& scroll)
{
    return scroll.mScrollLeft | scroll.mScrollRight << 1 | scroll.mScrollUp << 2 | scroll.mScrollDown << 3;
}

bool EEAScroll::Update(const GE2DPoint& point)
{
    bool active = sNext_edge_update(this, point);
    if (edgeMove)
        edgeReport.store(active ? (uint64_t(edgeClock()) << 32) | edgeMask(*this) : 0);
    return active;
}

void EEScrollEdges(float seconds)
{
    if (!edgeMove)
        return sNext_edge_frame(seconds);
    uint64_t report = edgeReport.load();
    unsigned mask = report & 15;
    if (mask && uint32_t(edgeClock() - uint32_t(report >> 32)) > 100)
        mask = 0;
    edgeMove(seconds * 1000.0f, mask);
}

void EEAScroll::Virtual4()
{
    if (!edgeMove)
        return sNext_edge_action(this);
    edgeMove(float(mElapsed) * 10.0f, edgeMask(*this));
}

// Wall geometry requires standard CPU vertices and triangle indices.
// Validate the arrays and all material ranges before allocating replacements.
extern "C" int native_wall_buffers(ee_model *model)
{
    auto *m = layer::obj<GEModel>(model);
    if (!m || !m->mFrameCount || m->mFrameCount > 256 || !m->mLODCount || m->mLODCount > 16 ||
        !m->mMaterialCount || m->mMaterialCount > 256 || !m->mVertexCount || m->mVertexCount > UINT32_MAX ||
        !m->mVertexArrays || !m->mPolygonArrays || !m->mPolygonArrays[0] || !m->mMaterials)
        return 0;
    // GEModel deletes each non-shared frame and every populated LOD.
    // Refuse ambiguous owners before constructing replacement arrays.
    for (unsigned long i = 0; i < m->mFrameCount; ++i) {
        auto shared = m->mSharedFrames.find(i);
        if (shared != m->mSharedFrames.end()) {
            const auto delta = shared->second;
            if (delta < -long(i) || delta >= long(m->mFrameCount - i)) return 0;
            const auto owner = static_cast<unsigned long>(long(i) + delta);
            if (m->mSharedFrames.count(owner) || m->mVertexArrays[owner] != m->mVertexArrays[i]) return 0;
        } else {
            for (unsigned long j = 0; j < i; ++j)
                if (m->mVertexArrays[j] == m->mVertexArrays[i] && !m->mSharedFrames.count(j)) return 0;
        }
        auto *v = dynamic_cast<DX7StandardVertexArray*>(m->mVertexArrays[i]);
        if (!v || !v->mVertices || v->GetType() != 0 || v->GetSize() < m->mVertexCount)
            return 0;
    }
    for (unsigned long i = 0; i < m->mLODCount; ++i) {
        auto *p = dynamic_cast<DX7PolygonArray*>(m->mPolygonArrays[i]);
        if (m->mPolygonArrays[i] && (!p || !p->mIndices || p->GetSize() > UINT32_MAX / 3 ||
                                     p->mIndexCount / 3 < p->GetSize()))
            return 0;
        for (unsigned long j = 0; j < i; ++j)
            if (p && m->mPolygonArrays[j] == p) return 0;
        for (unsigned long k = 0; k < m->mMaterialCount; ++k) {
            auto *mat = m->mMaterials[k];
            if (!mat || i >= mat->mLODCount || !mat->mPolygonStartingIndices || !mat->mPolygonRangeLengths ||
                mat->mVertexStartingIndex > m->mVertexCount ||
                mat->mVertexRangeLength > m->mVertexCount - mat->mVertexStartingIndex)
                return 0;
            auto first = mat->mPolygonStartingIndices[i], count = mat->mPolygonRangeLengths[i];
            if (p ? first > p->GetSize() || count > p->GetSize() - first : count != 0)
                return 0;
            if (!count) continue;
            for (unsigned long index = first * 3; index < (first + count) * 3; ++index)
                if (p->mIndices[index] >= mat->mVertexRangeLength) return 0;
        }
    }
    return 1;
}

// A successful factory call may still lack writable CPU storage.
extern "C" int native_wall_vertices(ee_vertices *vertices, uint32_t count) {
    auto *v = dynamic_cast<DX7StandardVertexArray *>(layer::obj<GEVertexArray>(vertices));
    return v && v->mVertices && v->GetType() == 0 && v->GetSize() == count;
}
extern "C" int native_wall_indices(ee_polygons *indices, uint32_t count) {
    auto *p = dynamic_cast<DX7PolygonArray *>(layer::obj<GEPolygonArray>(indices));
    return p && p->mIndices && p->GetSize() == count && p->mIndexCount / 3 >= count;
}

// Called only by the two builders after native_wall_buffers, with private
// arrays created by the rasterizer. Preserve the shared-frame topology.
// On failure the old model remains intact and we own only the partial build.
template<class T, class Opaque>
static bool compatible_arrays(T **old, Opaque **fresh, unsigned long n) {
    for (unsigned long i = 0; i < n; ++i) {
        if (bool(old[i]) != bool(fresh[i])) return false;
        for (unsigned long j = 0; j < i; ++j)
            if ((old[i] == old[j]) != (fresh[i] == fresh[j])) return false;
    }
    return true;
}
template<class T, class Opaque>
static void finish_arrays(T **old, Opaque **fresh, unsigned long n, bool commit) {
    for (unsigned long i = 0; i < n; ++i) {
        auto *value = layer::obj<T>(fresh[i]);
        if (commit) {
            fresh[i] = layer::as<Opaque *>(old[i]);
            old[i] = value;
        }
    }
    for (unsigned long i = 0; i < n; ++i) {
        if (!fresh[i]) continue;
        for (unsigned long j = i + 1; j < n; ++j)
            if (fresh[j] == fresh[i]) fresh[j] = nullptr;
        delete layer::obj<T>(fresh[i]);
        fresh[i] = nullptr;
    }
}
extern "C" int native_wall_finish(ee_model *model, ee_vertices **vertices, ee_polygons **indices, int commit) {
    auto *m = layer::obj<GEModel>(model);
    const bool install = commit && compatible_arrays(m->mVertexArrays, vertices, m->mFrameCount) &&
                         compatible_arrays(m->mPolygonArrays, indices, m->mLODCount);
    finish_arrays(m->mVertexArrays, vertices, m->mFrameCount, install);
    finish_arrays(m->mPolygonArrays, indices, m->mLODCount, install);
    return install;
}
