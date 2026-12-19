// Render-thread policies at the two host lifetime boundaries. See docs/handoffs/a2-render-fill.md.
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/TSCriticalSection.h"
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
#include "ee/EEUnitClassIDs.h"

// over: EERenderObject::PrepareRecordPools
// Store only the configured minimum. No vector, slot address or count
// crosses to the installer thread. Always honor stock growth first.
static uint32_t sMinimum;
extern "C" int patch_render_pools(uint32_t minimum) {
    if (minimum > 32768) return 0;
    sMinimum = minimum;
    return 1;
}
extern "C" void (*sNext_render_pools)(EERenderObject*, bool, bool) __asm__(EE_MOD_DECORATED("?PrepareRecordPools@EERenderObject@@QEAAX_N0@Z$next", AGE_NEXT_render_pools));
void EERenderObject::PrepareRecordPools(bool unitsFull, bool shadowsFull) {
    sNext_render_pools(this, unitsFull, shadowsFull);
    if (sMinimum) EERenderLists::sInstance.EnsureRecordPools(sMinimum, 3 * sMinimum);
}

// over: EERenderObject::FillGhostRecord
// The caller owns the constructed record and its one media acquisition.
// Only the named placement fields change. Containers stay constructed.
extern "C" { typedef int (*ghost_policy)(void); }
static ghost_policy sGhostPolicy;
extern "C" int patch_ghost_record(ghost_policy policy) {
    sGhostPolicy = policy;
    return policy != nullptr;
}
extern "C" void (*sNext_ghost_record)(EERenderObject*, EEGhostUnit*, EERenderUnitRecord&) __asm__(EE_MOD_DECORATED("?FillGhostRecord@EERenderObject@@QEAAXPEAVEEGhostUnit@@AEAUEERenderUnitRecord@@@Z$next", AGE_NEXT_ghost_record));
static void fill_placement(EEGhostUnit& ghost, EERenderUnitRecord& record) {
    auto& r = record.mUnit;
    auto& type = *ghost.mUnitClass;
    r.mFraction = 0.0f;
    r.mCurrentFrame = r.mNextFrame = ghost.mFrame;
    r.mAnimation = ghost.mAnimation;
    r.mSource2 = nullptr;
    r.mIsFogged = false;
    r.mScale = ghost.GetScale();
    r.mCanPlace = ghost.mCanPlace;
    r.mCategory = type.mCategory;
    r.mGridSize = type.mTileSize;
    r.mPlayerColor = ghost.mPlayer->mColor;
    r.mInfo = &type;
    r.mIsTinted = false;
    r.mHasSubModelOffset = false;
    record.mTileX = ghost.mTileX;
    record.mTileY = ghost.mTileY;
    static_assert(sizeof record.mCells == sizeof ghost.mFootprint);
    static_assert(sizeof record.mHeights == sizeof ghost.mHeights);
    std::memcpy(record.mCells, ghost.mFootprint, sizeof record.mCells);
    std::memcpy(record.mHeights, ghost.mHeights, sizeof record.mHeights);
    r.mTransformation = ghost.mTransformation;
    auto& pose = r.mTransformation;
    pose.SetZ(pose.GetZ() + 0.001f);
    auto id = type.GetUnitType();
    if (id == kUnitTypeSpaceTurret) pose.SetZ(pose.GetZ() + gSpaceTurretHeight);
    else if (id == kUnitTypeOrbitalSpaceStation) pose.SetZ(pose.GetZ() + gSpaceStationHeight);
}
void EERenderObject::FillGhostRecord(EEGhostUnit *ghost, EERenderUnitRecord& record) {
    if (sGhostPolicy && sGhostPolicy()) fill_placement(*ghost, record);
    else sNext_ghost_record(this, ghost, record);
}

// Frame selection is owned by FillRenderLists. The highlighted IDs are
// unsigned long, and the two hover outputs must be updated as a pair.
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUnitGoal.h"
extern EE_DATA std::vector<unsigned long> gU4E9230;
extern EE_DATA EERenderUnit *gU529044;
extern EE_DATA UWideString gU529030;
extern EE_DATA long sL52906C;

extern "C" int native_bar_id(uint32_t id) {
    return std::find(gU4E9230.begin(), gU4E9230.end(), id) != gU4E9230.end();
}
extern "C" int native_circle_mode(void) {
    return sL52906C == 0 || sL52906C == 1 || sL52906C == 2 ? int(sL52906C) : -1;
}
extern "C" int native_show_labels(void) { return gCollisionSphereMode != 0; }
// Both C consumers only read the byte. No borrowed copy can go stale.
extern "C" uint8_t *game_free_camera_at(void) {
    static_assert(sizeof gFreeCamera == 1 && std::is_same_v<uint8_t, unsigned char>);
    return reinterpret_cast<uint8_t *>(&gFreeCamera);
}
extern "C" void native_hover_record(void *record, ee_player *owner) {
    auto *unit = layer::obj<EERenderUnit>(record);
    EERenderLists::sInstance.mSelectedUnit = unit;
    auto *player = layer::obj<EEPlayer>(owner);
    if (player == gWorld.mPlayers[0] || player == gWorld.GetCurrentPlayer()) return;
    gU529044 = unit;
    if (!player->IsHuman() && !player->mCivilization.GetUnchanged()) gU529030 = player->mCivilization.mName;
    else gU529030 = player->mName;
}
extern "C" int native_fighting(ee_unit *cu) {
    auto *unit = layer::obj<EEComplexUnit>(cu);
    if (!gMusicFollowsBattle || !unit->GetHitPoints() || !unit->mActiveGoal) return 0;
    auto kind = unit->mActiveGoal->mKind;
    return kind == kGoalAttackUnit || kind == kGoalAttackGround || kind == kGoalCastCalamity;
}
extern "C" int native_gate_side(ee_unit *cu) {
    auto *unit = layer::obj<EEComplexUnit>(cu);
    auto *gate = dynamic_cast<EEUCGate *>(unit->mUnitClass);
    return gate && unit->GetHitPoints() > 0 && gate->IsSidePart(unit);
}
extern "C" int group_contains(void *group, ee_unit *unit) {
    return layer::obj<EESelectedGroup>(group)->Contains(layer::obj<EEComplexUnit>(unit));
}
extern "C" ee_unit *world_unit(uint32_t id) {
    return layer::as<ee_unit *>(gWorld.GetUnit(id));
}
extern "C" int native_marker_place(ee_unit *target, int x, int y, float *out) {
    EEComplexUnitWaypoint *waypoint = nullptr;
    if (!layer::obj<EEComplexUnit>(target)->FindWaypointAtTile(x, y, waypoint) || !waypoint) return 0;
    out[0] = waypoint->mLocation.GetX();
    out[1] = waypoint->mLocation.GetY();
    out[2] = waypoint->mLocation.GetZ();
    return 1;
}
extern "C" int map_tile_lit(const ee_map *map, int x, int y) {
    if (x < 0 || y < 0) return 0;
    auto& mesh = layer::obj<EEMap>(map)->mTerrainMesh;
    return mesh.GetIsValidTile(x, y) && mesh.GetIsWaterTile(x, y);
}
extern "C" void ground_point(void *map, float *position, float *out) {
    GE3DPoint p(position[0], position[1], position[2]), ground;
    layer::obj<EEMap>(map)->GetGroundPoint(p, ground);
    out[0] = ground.GetX();
    out[1] = ground.GetY();
    out[2] = ground.GetZ();
}
extern "C" long double arc_cos(float angle) { return UMArcCos(angle); }
struct fill_consts { float tint_alpha, bar_full, marker_step, tilt_offset, marker_min_z, sink_302, sink_31f; };
extern "C" fill_consts fill_consts_now(void) {
    return {0.6f, -1.0f, 0.2f, 1.5707964f, gRenderEnvironment.mSeaLevel, gSpaceTurretHeight, gSpaceStationHeight};
}
extern "C" uint8_t *engine_display_pick_list_at(void) {
    return layer::as<uint8_t *>(&gUnitPicker);
}
extern "C" ee_pick_entry *pick_list_entry(ee_pick_list *list, uint32_t index) {
    const auto& picker = *layer::obj<EEUnitPicker>(list);
    if (!picker.mEntries || index >= picker.mCount || index >= picker.mCapacity) return nullptr;
    return layer::as<ee_pick_entry *>(&picker.mEntries[index]);
}
extern "C" ee_unit *pick_entry_get_unit(const ee_pick_entry *entry) {
    return entry ? layer::as<ee_unit *>(layer::obj<EEUnitPickerEntry>(entry)->mUnit) : nullptr;
}

// drawcount hash runs outside the walk. Never block it behind another
// picker user or carry a borrowed entry into the logger.
extern "C" int native_picker_counts(unsigned long *entries, unsigned long *unique) {
    auto& picker = gUnitPicker;
    auto *lock = picker.GetLock();
    if (!lock || !lock->TryEnter()) return 0;
    const auto n = picker.mCount;
    const auto keys = picker.mUnits.size();
    bool valid = n <= picker.mCapacity && n <= UINT32_MAX && keys <= n;
    auto *list = layer::as<ee_pick_list *>(&picker);
    for (unsigned long i = 0; valid && i < n; ++i) {
        auto *unit = pick_entry_get_unit(pick_list_entry(list, uint32_t(i)));
        valid = unit && picker.Contains(layer::obj<EEUnit>(unit));
    }
    lock->Leave();
    if (!valid) return -1;
    *entries = n;
    *unique = keys;
    return 1;
}
