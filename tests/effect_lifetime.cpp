// The engine's Update, manager list operations, Release and Dereference run on these small objects.
#include <cassert>
#include <cmath>
#include <map>
#include <memory>
#include <vector>
#include "api/layer.h"
#include "api/effect_lifetime.h"
#define LLE_API
#include "lle/UReferenceCounter.h"

static unsigned deaths, freed, stepped, goals, stockCalls, created;
struct EEComplexUnit;
struct EEUnit;
struct EEGraphicEffect {} graphic;
struct RTSTile {};
struct EETile : RTSTile {};
struct EESoundObject { int mSampleID = 1, mLooping = 0; } sound;
struct Stats { EESoundObject* mDeathSound = &sound; } stats;
enum { kUnitTypeFarm, kUnitCategoryLandCitizen, kUnitCategoryNavalCitizen };
struct EEUnitClass {
    EEGraphicEffect* mDeathEffect = &graphic;
    int mUnitType = kUnitTypeFarm, mCategory = 1;
    void GetSoundParameters(EEUnit*, EESoundObject*, float* v, float* p, float* t) { *v = *p = *t = 1; }
} unitClass;
struct Player {
    int mPlayerID = 0, losses = 0;
    void RemoveOffMapUnit(EEUnit*) { assert(false); }
    void UnitTaken(EEUnit*, bool) { ++losses; }
} player;
struct {
    void* GetDoppelganger(EETile*, EEUnit*, int) { assert(false); }
    void TileShown(EETile*, int, int, Player*) { assert(false); }
} gDoppelgangerManager;
struct {
    struct {
        EEUnit *mUnitA = nullptr, *mUnitB = nullptr;
        void ClearUnitA() { mUnitA = nullptr; }
        void ClearUnitB() { mUnitB = nullptr; }
    } mCameraControl;
    Player* GetCurrentPlayer() { return &player; }
} gWorld;
struct {
    int moves = 0;
    void MoveUnit(EEUnit*, int, int, int x, int y) { assert(x == -10000 && y == -10000); ++moves; }
} miniMap, *gMiniMap = &miniMap;
struct {
    int plays = 0;
    void Play(int, float, float, float, int, void*) { ++plays; }
} sounds, *gSoundManager = &sounds;
static bool EEIsCloakedEnemyOf(EEUnit*, Player*) { return false; }
struct EEUnit : UReferenceCounter {
    void Kill(bool, bool, bool);
    EEComplexUnit* mComplexUnit = nullptr;
    RTSTile* mTile = nullptr;
    int mHitPoints = 1, mTileX = 2, mTileY = 3, mResourceAmount = 4;
    EEUnitClass* mUnitClass = &unitClass;
    Stats* mStats = &stats;
    Player* mPlayer = &player;
    bool IsFoundation() { return false; }
    bool sight = true;
    void SightOff(int, int) { assert(sight); sight = false; }
    void SightOn(int, int) { assert(!sight); sight = true; }
    int serial = 7;
    EEComplexUnit* GetComplexUnit() { return mComplexUnit; }
    virtual void LastDereference() { delete this; }
#include "dereference.inc"
};
struct EEComplexUnit : EEUnit {
    struct { struct { float mMatrix[4][4]; } mLocation; } mPhysicalModel;
    float original[4][4];
    EEComplexUnit() {
        mComplexUnit = this;
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 4; ++j) original[i][j] = i * 4 + j + 1;
        memcpy(mPhysicalModel.mLocation.mMatrix, original, sizeof original);
    }
    void restored() { assert(!memcmp(mPhysicalModel.mLocation.mMatrix, original, sizeof original)); }
    void posed(float x) {
        auto& m = mPhysicalModel.mLocation.mMatrix;
        assert(m[0][0] == 1 && m[1][1] == 1 && m[2][2] == 1 && m[0][3] == x);
        assert(!memcmp(m[3], original[3], sizeof m[3]));
    }
    void LastDereference() override {
        restored();
        assert(GetReferenceCount() == 1);
        ++deaths;
        delete this;
    }
};
struct EEEffectHandle { unsigned long mValue; };
static const EEEffectHandle kNoEffectHandle = {0};
static unsigned long sEffectManagerHandle;
struct EEEffect : UReferenceCounter {
    EEEffect *mNext = nullptr, *mPrevious = nullptr;
    EEEffectHandle mHandle{};
    EEComplexUnit* unit;
    explicit EEEffect(EEComplexUnit* u) : unit(u) { unit->Reference(); }
    ~EEEffect() override { ++freed; unit->Dereference(); }
    long Step() { ++stepped; unit->posed(10); return 7; }
#include "release.inc"
};
struct EEEffectManager {
    std::map<unsigned long, EEEffect*> mEffectsByHandle;
    std::vector<unsigned long> mDestroyedHandles;
    EEEffect* mEffects = nullptr;
    struct Goals { void Update() { ++goals; } } mGoals;
    void Update();
    void StockUpdate();
    void AddEffect(EEEffect*, bool);
    long DestroyQueued();
    long DestroyEffect(EEEffectHandle);
    void RemoveEffect(EEEffect*);
    void CreateUnitEffect(EEUnit* unit, EEGraphicEffect* effect, EEEffectHandle* handle, bool keep, long tag, long goal) {
        assert(unit && effect == &graphic && !handle && !keep && !tag && !goal);
        ++created;
    }
};
#include "stock.inc"
#include "adapter.inc"
static EEEffectManager* gEffectManager;
#include "kill.inc"

#define EE_MOD_NATIVE
#define internal static
#define __thiscall
constexpr int UC_CORPSES = 4;
struct uc_corpse {
    bool ship = true, gone = false, heli = false, in_game = false;
    int serial = 7, fx_due = 0, pt_due = 0;
    void* ty = &graphic;
    float sp[4][3] = {{11,0,0},{9,0,0},{10,1,0},{10,-1,0}};
    float along[3] = {1,0,0}, across[3] = {0,1,0}, body[4][3] = {};
    float fx_at[3][3] = {}, pt_at[10][3] = {};
};
static uc_corpse g_kc[UC_CORPSES];
static unsigned g_kc_n = 1, g_us_alive_known, g_us_fx_made, placed, attached, terrain;
static int g_kc_cs_ok = 1, g_uc_own = 1, g_uc_fill = 2;
static struct { bool remains_sink, remains_physics; } g_set{true,true};
static int g_fx_remake_cs, g_kc_cs;
static void os_lock_enter(int* lock) { assert(++*lock == 1); }
static void os_lock_leave(int* lock) { assert(--*lock == 0); }
static void ground_effects_tell() { assert(g_fx_remake_cs); ++terrain; }
static EEComplexUnit* live;
static ee_unit* unit_by_id(unsigned id) {
    assert(id == 7);
    return layer::as<ee_unit*>(live);
}
static int unit_get_serial(ee_unit* unit) { return layer::obj<EEUnit>(unit)->serial; }
static float* unit_matrix_at(ee_unit* unit) {
    return layer::obj<EEComplexUnit>(unit)->mPhysicalModel.mLocation.mMatrix[0];
}
static void* unit_type_get_ground_gfx(void* ty) { return ty; }
static void* unit_type_get_impact_gfx(void* ty) { return ty; }
static void effect_mgr_add_at(ee_effect_mgr*, float*, void* fx, int*) { assert(fx); ++placed; }
static void effect_mgr_add_on_unit(ee_effect_mgr*, ee_unit* u, void* fx, int*, int, int, int) {
    assert(u && fx);
    layer::obj<EEComplexUnit>(u)->posed(10);
    ++attached;
}
enum { GFX_DUST, GFX_EXPLOSION_SMALL };
static void* gfx_kind(int) { return &graphic; }
static void sound_play_at(unsigned, float*, float) {}
#include "policy.inc"

static bool die;
static void update(EEEffectManager* manager)
{
    ++stockCalls;
    assert(!g_kc_cs && !g_fx_remake_cs);
    if (die) {
        live->posed(10);
        assert(live->GetReferenceCount() == 3); // world, effect, temporary pose
        gEffectManager = manager;
        live->Kill(true, false, false);
        assert(!live->mHitPoints && live->sight && live->GetReferenceCount() == 3);
        live->Dereference();
        live = nullptr;
    }
    manager->StockUpdate();
}

static void removal(bool queued, bool held)
{
    EEEffectManager manager;
    live = new EEComplexUnit;
    auto* effect = new EEEffect(live);
    manager.AddEffect(effect, true);
    if (queued) manager.DestroyEffect(effect->mHandle);
    if (held) effect->Reference(); // a frame still owns the effect
    auto before = deaths, effects = freed, steps = stepped, updates = goals;
    die = true;
    manager.Update();
    die = false;
    assert(!manager.mEffects && manager.mEffectsByHandle.empty() && manager.mDestroyedHandles.empty());
    assert(goals == updates + 1 && stepped == steps + !queued);
    if (held) {
        assert(deaths == before && freed == effects && effect->GetReferenceCount() == 1);
        effect->unit->restored();
        effect->Release();
    }
    assert(deaths == before + 1 && freed == effects + 1);
}

int main()
{
    EEEffectManager manager;
    EEUnit simple;
    gEffectManager = &manager;
    sNext_effects_step = update;
    sNext_unit_remove_effect = StockDeath;
    manager.Update();
    EECreateUnitDeathEffect(&manager, &simple, &graphic);
    assert(stockCalls == 1 && goals == 1 && !terrain && created == 1);
    assert(patch_effects_step(us_hook_effects_step));
    assert(patch_unit_remove_effect(us_hook_remove_effect));
    gWorld.mCameraControl.mUnitA = &simple;
    simple.Kill(true, false, false);
    simple.Kill(true, false, false);
    assert(created == 1 && !simple.mHitPoints && !simple.mResourceAmount && simple.sight);
    assert(!gWorld.mCameraControl.mUnitA && player.losses == 1 && miniMap.moves == 1 && sounds.plays == 1);
    simple.serial++;
    EECreateUnitDeathEffect(&manager, &simple, &graphic);
    simple.serial--;
    g_kc[0].ship = false;
    EECreateUnitDeathEffect(&manager, &simple, &graphic);
    g_kc[0].ship = true;
    g_uc_own = 0;
    EECreateUnitDeathEffect(&manager, &simple, &graphic);
    manager.Update();
    assert(created == 4 && terrain == 1 && goals == 2 && !g_us_alive_known);
    g_uc_own = 1;
    for (bool queued : {false, true})
        for (bool held : {false, true}) removal(queued, held);
    assert(terrain == 5 && goals == 6 && stockCalls == 6 && g_us_alive_known);
    assert(created == 4 && sounds.plays == 1 && player.losses == 1 && miniMap.moves == 5);
    gEffectManager = &manager;

    live = new EEComplexUnit;
    g_kc[0].fx_due = US_FX_SPLASH | US_FX_CRASH | US_FX_BOOM;
    manager.Update();
    live->restored();
    assert(!g_kc[0].fx_due && placed == 2 && attached == 1 && live->GetReferenceCount() == 1);
    g_kc[0].heli = true;
    g_kc[0].fx_due = US_FX_CRASH;
    manager.Update();
    g_kc[0].heli = false;
    g_kc[0].gone = true;
    g_kc[0].fx_due = US_FX_CRASH;
    manager.Update();
    assert(placed == 4 && attached == 1 && !g_kc[0].in_game);
    g_kc[0].gone = false;
    g_kc_n = 2;
    for (auto& p : g_kc[1].sp) p[0] += 1;
    sNext_effects_step = [](EEEffectManager* m) {
        live->posed(11);
        assert(live->GetReferenceCount() == 3);
        m->StockUpdate();
    };
    manager.Update();
    live->restored();
    assert(live->GetReferenceCount() == 1);
    live->Dereference();
    patch_effects_step(nullptr);
    patch_unit_remove_effect(nullptr);
    sNext_effects_step = update;
    auto before = terrain;
    EECreateUnitDeathEffect(&manager, &simple, &graphic);
    manager.Update();
    assert(created == 5 && terrain == before);
}
