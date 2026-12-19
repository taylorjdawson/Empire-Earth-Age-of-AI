// Run the host's actual opacity and transformation functions against a
// synthetic scene. Resource ownership and mod dispatch are local to the test.
#include <cassert>
#include <cmath>
#include <iterator>
#include <vector>
#include "api/layer.h"
#define LLE_API
#define LLE_EXE_HEADERS
#define __thiscall
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GE3DPoint.h"
class GEOrientation;
#include "lle/GETransformation.h"
#include "ee/EEUnitClassIDs.h"
#include "ee/EEResourceType.h"
#include "matrix.inc"

struct GEViewport {
    GETransformation inverse;
    const GETransformation& GetCameraInverse() const { return inverse; }
    float GetFrontClippingDistance() const { return 1; }
    float GetRearClippingDistance() const { return 17; }
} gViewport;
struct EEPlayer {
    unsigned long mEnemies[17]{};
    int mPlayerID = 1;
    bool mObserverMode = false;
    long GetEnemy(unsigned long i) const { return mEnemies[i]; }
};
struct ModelLocation {
    GETransformation matrix;
    float GetScale() const { return 1; }
    unsigned long GetFrame() const { return 0; }
    const GETransformation& GetLocation() const { return matrix; }
};
struct EEComplexUnit {
    int command = 0, mRottingAwayTime = 1;
    bool mIsCloakable = false;
    float mOpacity = 1;
    EEPlayer *mPlayer = nullptr;
    ModelLocation mPhysicalModel;
    int GetCommandType() const { return command; }
    int GetAnimation() const { return 0; }
};
struct GEModel {
    GE3DPoint GetCenterPoint() const { return GE3DPoint(0, 0, 0); }
    float GetBoundingRadius(unsigned long frame) const { assert(frame == 0); return .25f; }
};
struct Graphic { GEModel *mModels[1]; };
struct Type {
    bool mIsObstacle = false, building = false;
    int mRottingTime = 4;
    bool IsLandBuilding() const { return building; }
};
struct EEUnit {
    EEComplexUnit *mComplexUnit;
    Type *mUnitClass;
    Graphic *graphics;
    ModelLocation *mStats;
    int mHiddenFlags = 0, mTileX = 0;
    int resource = kResourceNone, amount = 0;
    int GetResourceType() const { return resource; }
    int GetResourceAmount() const { return amount; }
    bool hidden = false;
    bool UpdateHidden() const { return hidden; }
    Graphic *GetModel() const { return graphics; }
    int GetTileY() const { return 1; }
};
struct Mesh { float GetMeshZ(float, float) const { return 0; } };
struct Map { Mesh mTerrainMesh; } terrain;
struct World {
    EEPlayer viewer;
    bool mInCinematic = false;
    Map *mMap = &terrain;
    EEPlayer *GetCurrentPlayer() { return &viewer; }
} gWorld;
struct Environment { int mShowHiddenUnits = 0; } gRenderEnvironment;
static bool gFreeCamera, gOrthographicView;
static void *gModHandlers[1];
static constexpr int kModEventUnitOpacity = 0;
static int events;
static float EEModAskUnitOpacity(EEUnit *, float value) { events++; return value * .5f; }
struct EERenderObject { bool GetUnitOpacity(EEUnit *, float&); };
#include "opacity.inc"
struct EEUnitClass { int mResourceType; };
struct Ambient { int manager, mAnalyzer; } gAmbientSoundManager;
struct Mods {
    bool aoc = false;
    void *FindActive(const char *name) { assert(!strcmp(name, "unearthed.aoc")); return aoc ? this : nullptr; }
} gModManager;
#include "math.inc"

static void matrices() {
    float a[16], b[16], dst[16];
    transform_identity(a);
    transform_set_position(a, 5, 6, 7);
    transform_assign(b, a);
    transform_assign(b, b);
    assert(!memcmp(a, b, sizeof a));
    transform_scale(a, 2, 3, 4);
    assert(a[3] == 10 && a[7] == 18 && a[11] == 28);
    float point[] = {2, 3, 1}, direction[] = {2, 3, 1};
    transform_apply(a, point, point);
    transform_apply_vector(a, direction, direction);
    assert(point[0] == 14 && point[1] == 27 && point[2] == 32);
    assert(direction[0] == 4 && direction[1] == 9 && direction[2] == 4);
    b[12] = .125f;
    transform_mul_export()(a, b, dst);
    assert(dst[3] == 20 && dst[7] == 36 && dst[11] == 56 && dst[12] == .125f);
    transform_mul_export()(a, b, a);
    assert(!memcmp(a, dst, sizeof dst));
    // A copied matrix need not be aligned or contain a live engine object.
    alignas(float) unsigned char buf[sizeof a + 2]{};
    transform_assign(buf + 1, b);
    transform_set_position(buf + 1, 1, 2, 3);
    transform_assign(a, buf + 1);
    assert(a[3] == 1 && a[7] == 2 && a[11] == 3 && a[12] == .125f);
    assert(buf[0] == 0 && buf[sizeof buf - 1] == 0);
}

int main() {
    matrices();
    EERenderObject object;
    GEModel model;
    Graphic graphics{{&model}};
    EEPlayer owner;
    EEComplexUnit complex;
    complex.mPlayer = &owner;
    Type type;
    EEUnit unit{&complex, &type, &graphics, &complex.mPhysicalModel};
    auto *ro = layer::as<ee_ro_units *>(&object);
    auto *u = layer::as<ee_unit *>(&unit);
    auto *cu = layer::as<ee_unit *>(&complex);
    auto *player = layer::as<ee_player *>(&owner);
    assert(reinterpret_cast<void *>(engine_display_ambient_sounds_at()) == &gAmbientSoundManager.mAnalyzer);
    EEUnitClass tree{kResourceWood};
    auto *ty = layer::as<ee_unit_type *>(&tree);
    assert(tree_has_ambient(ty));
    tree.mResourceType = kResourceNone;
    assert(!tree_has_ambient(ty));
    gModManager.aoc = true;
    assert(tree_has_ambient(ty));
    unit.resource = kResourceFood;
    assert(!unit_holds_food(u));
    unit.amount = 3;
    assert(unit_holds_food(u));
    unit.resource = kResourceWood;
    assert(!unit_holds_food(u));
    float opacity = -1;
    auto see = [&]() { return ro_units_opacity(ro, u, &opacity); };
    auto constants = opacity_consts_now();
    assert(constants.range == kCloakedOpacityRange && constants.cloaked == kCloakedOpacity);
    assert(constants.hidden == kEERenderObject_F441350 && constants.front == kEERenderObject_F44136C);
    assert(constants.one == 1 && constants.zero == 0 && constants.half == .5f && tree_shift() == .125f);
    assert(!see() && opacity == 1 && !unit_moved(u));
    gRenderEnvironment.mShowHiddenUnits = 1;
    unit.mHiddenFlags = kHiddenFlagMoved;
    unit.hidden = true;
    assert(unit_moved(u) && see() && opacity == constants.hidden);
    gRenderEnvironment.mShowHiddenUnits = 0;
    complex.command = kActionDead;
    assert(unit_dead(cu) && !unit_rotting(cu));
    complex.command = kActionUnitRotting;
    assert(unit_rotting(cu) && !unit_dead(cu));
    assert(!see() && opacity == .25f);
    type.mRottingTime = 0;
    assert(!see() && opacity == 0);
    complex.command = 0;
    complex.mIsCloakable = true;
    complex.mOpacity = .8f;
    assert(!player_stance_to(player, 1) && see() && opacity == .8f);
    owner.mEnemies[1] = 1;
    assert(player_stance_to(player, 1) && see() && std::abs(opacity - .3f) < .00001f);
    assert(player_stance_to(player, -1) && player_stance_to(player, 17));
    gWorld.viewer.mObserverMode = true;
    assert(see() && opacity == .8f);
    gFreeCamera = true;
    assert(!see() && opacity == 1);
    complex.mIsCloakable = gFreeCamera = false;
    type.building = true;
    assert(opacity_viewport() == &gViewport);
    assert(viewport_near(opacity_viewport()) == 1 && viewport_far(opacity_viewport()) == 17);
    gViewport.inverse.SetY(.5f);
    complex.mPhysicalModel.matrix.SetY(1);
    float center[] = {0, 1, 0};
    transform_apply(opacity_view_inverse(), center, center);
    assert(center[1] == 1.5f && see() && opacity == .5f);
    gWorld.mInCinematic = true;
    assert(!see() && opacity == 1);
    gModHandlers[0] = &object;
    assert(see() && opacity == .5f && events == 1);
}
