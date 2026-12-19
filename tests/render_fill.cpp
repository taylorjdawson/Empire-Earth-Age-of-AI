// Compile production C and C++ against real host lists and synthetic unit state.
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_set>
#include "api/layer.h"
#define LLE_API
#include "lle/GEColor.h"
#include "lle/GE2DPoint.h"
class GEVector {};
#include "lle/GE3DPoint.h"
#include <algorithm>
#include <cmath>
class GETransformation {
public:
    float z{};
    float GetZ() const { return z; }
    void SetZ(float v) { z = v; }
};
using UWideString = std::wstring;
#include "ee/EERenderLists.h"
EERenderLists EERenderLists::sInstance;
float gSpaceTurretHeight = 9.5f, gSpaceStationHeight = 15.0f;
bool battle = true, &gMusicFollowsBattle = battle, gFreeCamera;
long gCollisionSphereMode, sL52906C;
EERenderEnvironment gRenderEnvironment;
UWideString gU529030;
EERenderUnit *gU529044;
std::vector<unsigned long> gU4E9230;
enum { kUnitTypeSpaceTurret = 770, kUnitTypeOrbitalSpaceStation = 799 };
enum { kGoalAttackUnit, kGoalAttackGround, kGoalCastCalamity, idle };
class EEGraphicObject {};
struct EEPlayer {
    GEColor mColor;
    bool human;
    bool IsHuman() { return human; }
    UWideString mName;
    struct { UWideString mName; bool unchanged; bool GetUnchanged() { return unchanged; } } mCivilization;
};
struct EEUnitClass {
    long mCategory, mTileSize;
    int type;
    int GetUnitType() { return type; }
    virtual ~EEUnitClass() = default;
};
struct EEGhostUnit {
    EEUnitClass *mUnitClass;
    EEPlayer *mPlayer;
    long mTileX, mTileY, mFrame, mAnimation;
    bool mCanPlace, mFootprint[12][12];
    float mHeights[144];
    GETransformation mTransformation;
    float GetScale() { return 1.375f; }
};
struct EEUnit {};
struct EEComplexUnitWaypoint { GE3DPoint mLocation; };
struct Goal { int mKind; };
struct EEComplexUnit : EEUnit {
    EEUnitClass *mUnitClass;
    Goal *mActiveGoal;
    int hp;
    int GetHitPoints() { return hp; }
    EEComplexUnitWaypoint waypoint;
    bool FindWaypointAtTile(int x, int y, EEComplexUnitWaypoint *&p) {
        p = &waypoint;
        return x == 2 && y == 3;
    }
};
struct EEUCGate : EEUnitClass { bool IsSidePart(EEComplexUnit *u) { return u->hp == 5; } };
struct EESelectedGroup { EEComplexUnit *member; bool Contains(EEComplexUnit *u) { return u == member; } };
struct EEUnitPickerEntry { EEUnit *mUnit; };
struct EEUnitPicker {
    EEUnitPickerEntry *mEntries;
    unsigned long mCount, mCapacity;
    std::unordered_set<EEUnit *> mUnits;
    bool locked{};
    EEUnitPicker *GetLock() { return this; }
    bool TryEnter() { if (locked) return false; return locked = true; }
    void Leave() { assert(locked); locked = false; }
    bool Contains(EEUnit *u) { assert(locked); return mUnits.count(u); }
} gUnitPicker;
struct {
    EEPlayer *mPlayers[2];
    EEPlayer *GetCurrentPlayer() { return mPlayers[1]; }
    EEUnit *unit;
    EEUnit *GetUnit(uint32_t key) { return key == 0xff000012u ? unit : nullptr; }
} gWorld;
struct EEMap {
    struct {
        bool GetIsValidTile(int x, int y) { return x >= 0 && y >= 0 && x < 4 && y < 4; }
        bool GetIsWaterTile(int x, int y) { assert(GetIsValidTile(x, y)); return x == 2; }
    } mTerrainMesh;
    void GetGroundPoint(const GE3DPoint& p, GE3DPoint& out) { out = GE3DPoint(p.GetX(), p.GetY(), -1.5f); }
};
float UMArcCos(float x) { return std::acos(x); }
struct EERenderObject {
    void stock(EEGhostUnit*, EERenderUnitRecord&);
    void FillGhostRecord(EEGhostUnit*, EERenderUnitRecord&);
    void PrepareRecordPools(bool, bool);
};
#include "stock.inc"
static int stock_calls, growth_calls;
static void sNext_render_pools(EERenderObject *, bool a, bool b) {
    ++growth_calls;
    EERenderLists::sInstance.GrowFullPools(a, b);
}
static void sNext_ghost_record(EERenderObject *owner, EEGhostUnit *g, EERenderUnitRecord& r) {
    ++stock_calls;
    owner->stock(g, r);
}
#define internal static
static int g_uc_own, g_uc_during, g_uc_during_on, g_uc_drawn, g_uc_fill, g_uc_opacity, g_cp_on, g_cp_smooth;
static struct { bool on; } g_tl;
#include "mode.inc"
#include "policies.inc"

static void compare(const EERenderUnitRecord& stock, const EERenderUnitRecord& actual) {
    const auto& a = stock.mUnit;
    const auto& b = actual.mUnit;
    assert(stock.mTileX == actual.mTileX && stock.mTileY == actual.mTileY);
    assert(!memcmp(stock.mHeights, actual.mHeights, sizeof stock.mHeights));
    assert(!memcmp(stock.mCells, actual.mCells, sizeof stock.mCells));
    assert(a.mSource == b.mSource && a.mSource2 == b.mSource2 && a.mInfo == b.mInfo);
    assert(a.mScale == b.mScale && a.mCategory == b.mCategory && a.mGridSize == b.mGridSize);
    assert(a.mFraction == b.mFraction && a.mAnimation == b.mAnimation);
    assert(a.mCurrentFrame == b.mCurrentFrame && a.mNextFrame == b.mNextFrame);
    assert(a.mIsFogged == b.mIsFogged && a.mIsTinted == b.mIsTinted);
    assert(a.mHasSubModelOffset == b.mHasSubModelOffset && a.mCanPlace == b.mCanPlace);
    assert(a.mPlayerColor == b.mPlayerColor && a.mTransformation.GetZ() == b.mTransformation.GetZ());
}
int main() {
    EERenderObject ro;
    auto& list = EERenderLists::sInstance;
    list.mRenderUnits[0].mHealthBars = {0.75f, 0.25f};
    ro.PrepareRecordPools(false, false);
    assert(list.mRenderUnits.size() == 512 && list.mRenderShadows.size() == 1536);
    assert(patch_render_pools(777) && !patch_render_pools(32769));
    assert(list.mRenderUnits.size() == 512);
    ro.PrepareRecordPools(false, false);
    assert(list.mRenderUnits.size() == 777 && list.mRenderShadows.size() == 2331);
    assert(list.mRenderUnits.back().mHealthBars == std::vector<float>{0});
    assert(list.mRenderUnits[0].mHealthBars.size() == 2);
    ro.PrepareRecordPools(true, false);
    assert(list.mRenderUnits.size() == 1554 && list.mRenderShadows.size() == 2331);
    assert(patch_render_pools(0));
    ro.PrepareRecordPools(false, true);
    assert(growth_calls == 4 && list.mRenderUnits.size() == 1554 && list.mRenderShadows.size() == 4662);

    EEUnitClass type{};
    type.mTileSize = 7;
    type.mCategory = 4;
    EEPlayer owner{};
    owner.mColor = GEColor(0.8f, 0.3f, 0.1f);
    EEGhostUnit ghost{&type, &owner, -3, 77, 42, 7, true};
    ghost.mTransformation.SetZ(3.125f);
    ghost.mFootprint[11][11] = true;
    ghost.mHeights[143] = -1.125f;
    EEGraphicObject source;
    EERenderUnitRecord a{}, b{};
    a.mUnit.mSource = b.mUnit.mSource = &source;
    b.mUnit.mName = L"keep";
    b.mUnit.mTurretAngles = {1.0f};
    ro.FillGhostRecord(&ghost, b);
    assert(patch_ghost_record(uc_ghost_own));
    ro.FillGhostRecord(&ghost, b);
    g_uc_own = 1;
    for (int *flag : {&g_uc_during, &g_uc_during_on, &g_uc_drawn, &g_uc_fill, &g_uc_opacity, &g_cp_on, &g_cp_smooth}) {
        *flag = 1;
        ro.FillGhostRecord(&ghost, b);
        *flag = 0;
    }
    assert(stock_calls == 9);
    for (int id : {1, int(kUnitTypeSpaceTurret), int(kUnitTypeOrbitalSpaceStation)}) {
        type.type = id;
        ghost.mCanPlace = !ghost.mCanPlace;
        ++ghost.mFrame;
        ro.stock(&ghost, a);
        ro.FillGhostRecord(&ghost, b);
        compare(a, b);
        assert(b.mUnit.mName == L"keep" && b.mUnit.mTurretAngles.size() == 1 && stock_calls == 9);
    }

    EEPlayer local{}, neutral{};
    gWorld.mPlayers[0] = &neutral;
    gWorld.mPlayers[1] = &local;
    owner.mName = L"player";
    owner.mCivilization.mName = L"custom";
    native_hover_record(&a.mUnit, layer::as<ee_player *>(&owner));
    assert(list.mSelectedUnit == &a.mUnit && gU529044 == &a.mUnit && gU529030 == L"custom");
    owner.human = true;
    native_hover_record(&b.mUnit, layer::as<ee_player *>(&owner));
    assert(gU529030 == L"player");
    native_hover_record(&a.mUnit, layer::as<ee_player *>(&local));
    assert(gU529044 == &b.mUnit && list.mSelectedUnit == &a.mUnit);
    gU4E9230 = {0x100000005UL, 9};
    assert(native_bar_id(9) && !native_bar_id(5));
    gFreeCamera = true;
    assert(*game_free_camera_at());
    gFreeCamera = false;
    assert(!*game_free_camera_at());

    EEUCGate gate{};
    Goal goal{kGoalAttackUnit};
    EEComplexUnit unit{{}, &gate, &goal, 5, {GE3DPoint(4, 5, 6)}};
    auto *u = layer::as<ee_unit *>(&unit);
    assert(native_gate_side(u) && native_fighting(u));
    unit.hp = 0;
    assert(!native_gate_side(u) && !native_fighting(u));
    unit.hp = 3;
    goal.mKind = idle;
    assert(!native_gate_side(u) && !native_fighting(u));
    gWorld.unit = &unit;
    EESelectedGroup group{&unit};
    assert(world_unit(0xff000012u) == u && group_contains(&group, u));
    EEUnitPickerEntry entry{&unit};
    gUnitPicker = {&entry, 1, 1};
    auto *picker = layer::as<ee_pick_list *>(&gUnitPicker);
    assert(pick_entry_get_unit(pick_list_entry(picker, 0)) == u && !pick_list_entry(picker, 1));
    unsigned long entries = 0, unique = 0;
    gUnitPicker.locked = true;
    assert(native_picker_counts(&entries, &unique) == 0 && gUnitPicker.locked);
    gUnitPicker.locked = false;
    assert(native_picker_counts(&entries, &unique) == -1 && !gUnitPicker.locked);
    gUnitPicker.mUnits.insert(&unit);
    assert(native_picker_counts(&entries, &unique) == 1 && entries == 1 && unique == 1 && !gUnitPicker.locked);
    gUnitPicker.mCount = 2;
    assert(native_picker_counts(&entries, &unique) == -1 && !gUnitPicker.locked);
    EEMap map{};
    auto *m = layer::as<ee_map *>(&map);
    assert(map_tile_lit(m, 2, 1) && !map_tile_lit(m, -1, 0) && !map_tile_lit(m, 2, 4));
    float at[3]{};
    assert(native_marker_place(u, 2, 3, at) && at[2] == 6 && !native_marker_place(u, 3, 2, at));
    ground_point(m, at, at);
    assert(at[0] == 4 && at[1] == 5 && at[2] == -1.5f);
}
