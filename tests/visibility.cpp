// Production loop and policy over synthetic players, units, tiles and clock.
#include <cassert>
#include <vector>
#include "lle/USort.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

using std::min;
using std::max;
template<class T> struct U2DPoint {
    T mX, mY;
    U2DPoint(T x = 0, T y = 0) : mX(x), mY(y) {}
    T GetX() const { return mX; }
    T GetY() const { return mY; }
};
template<class T> struct Bounds {
    T mLeft, mTop, mRight, mBottom;
#include "bounds.inc"
};
using EETileCoordinate = U2DPoint<long>;
enum { kUnitCategoryLandCitizen = 1, kUnitCategoryNavalCitizen, kGoalGather,
       kMovementAir = 1, kMovementSea = 2, kMovementSpace = 4 };
struct EEUnitClass {
    int mFamily = 0, mCategory = 0, mAIKind = 1, mInfluence = 4;
    bool mIsWall = false, mHasCalamityPowers = false;
    int GetUnitType() { return mAIKind; }
    int GetCategory() { return mCategory; }
    int GetAttack() { return 1; }
    bool GetIsMedic() { return false; }
    float GetConversionRate() { return 0; }
    int GetDomains() { return 0; }
};
struct EEUnit;
struct EEPlayer {
    int id;
    EEUnit* mFirstUnit = nullptr;
    bool enemy = true;
    int GetPlayerID() { return id; }
};
struct EEComputerPlayer : EEPlayer {
    int GetMilitaryCountWeight() { return 2; }
    int GetWorkerCountWeight() { return 1; }
};
struct Goal { virtual ~Goal() = default; int mKind = kGoalGather; };
struct EEUGGather : Goal { EEUnit* mResource = nullptr; };
struct EEComplexUnit;
struct Stats { float mAttack = 3; } stats;
struct EEUnit {
    EEPlayer* owner;
    int id;
    long mTileX, mTileY;
    int mHitPoints = 10;
    EEUnit* mNext = nullptr;
    Stats* mStats = &stats;
    EEComplexUnit* mComplexUnit = nullptr;
    EEUnitClass type;
    bool foundation = false;
    uint16_t sight[16]{};
    EEUnitClass* GetUnitClass() { return &type; }
    EETileCoordinate GetTile() { return {mTileX, mTileY}; }
    int GetResourceType() { return 2; }
};
struct EEComplexUnit : EEUnit {
    EEComplexUnit* mContainer = nullptr;
    EETileCoordinate mLastMapPosition;
    Goal* mGoalState = nullptr;
};
long UMFloor(long n) { return n; }
struct Physics { unsigned long mGameTime = 10; } clockState, *gPhysics = &clockState;
struct Victory { bool GetWonderCountdown(unsigned long&) { return false; } };
struct Team { Victory* mVictoryCondition; bool ContainsPlayer(int) { return false; } };
struct World { Team mTeams[1]; int GetNumTeams() { return 0; } } gWorld;
struct Table { long GetLongValue(int) { return 1; } } gWorldTable;
struct EECPIFamilyCount { long mCount, mFamily; };
struct EECPIUnitTypeCount { long mCount, mFamily; unsigned long mUnitType; };
struct EECPIFamilyCountGreater {
    bool operator()(EECPIFamilyCount a, EECPIFamilyCount b) { return a.mCount > b.mCount; }
};
struct EEAIFOIntelligenceAIFamilyAndUnitTypeSorter {
    explicit EEAIFOIntelligenceAIFamilyAndUnitTypeSorter(void*) {}
    bool operator()(EECPIUnitTypeCount a, EECPIUnitTypeCount b) { return a.mUnitType < b.mUnitType; }
};
struct EECPIUnitIDLess { bool operator()(EEUnit* a, EEUnit* b) { return a->id < b->id; } };
struct EEAIArea { int hulls = 0; void UpdateHull() { ++hulls; } };
struct EECPIntelligencePlayerFile {
    EEPlayer *mOwner, *mPlayer;
    unsigned long mNextUpdate = 0;
    Bounds<long> mBounds;
    int mNumAirUnits, mNumLandUnits, mNumSeaUnits, mNumSpaceUnits, mNumBuildings, mNumGatherers;
    int mAirStrength, mLandStrength, mSeaStrength, mSpaceStrength, mTotalAttack, mStrength;
    int mL8C, mLB0, mVictoryPercent, mResources[7];
    std::vector<EECPIFamilyCount> mFamilies;
    std::vector<EECPIUnitTypeCount> mUnitTypes;
    std::vector<EEAIArea*> mArmies;
    EEAIArea army;
    void DeleteArmies() { mArmies.clear(); }
    void AddToArmies(EEComplexUnit*) { mArmies.push_back(&army); }
    void AddUnitType(EEUnit*);
    void AddUnitClass(EEUnit*);
    void AddFamily(EEUnit*);
    void Reset();
    bool StockCountUnit(EEComputerPlayer*, EEUnit*, bool);
    bool CountUnit(EEComputerPlayer*, EEUnit*, bool);
    void Update(EEComputerPlayer*, bool, bool);
};
#define CountUnit StockCountUnit
#include "predicate.inc"
#undef CountUnit
#include "methods.inc"
#include "adapter.inc"

static EECPIntelligencePlayerFile* nested;
static EEUnit *trigger, *denied;
static int visits;
decltype(sNext_intel_file_hp) sNext_intel_file_hp = [](EECPIntelligencePlayerFile* file, EEComputerPlayer* viewer,
                                                       EEUnit* unit, bool first) {
    ++visits;
    if (nested && unit == trigger) {
        auto* other = nested;
        nested = nullptr;
        other->Update(static_cast<EEComputerPlayer*>(other->mOwner), true, true);
    }
    return file->StockCountUnit(viewer, unit, first) && unit != denied;
};

static bool mapped = true;
struct ee_unit_vis;
struct ee_unit_type;
extern "C" {
int player_get_index(ee_player* p) { return layer::obj<EEPlayer>(p)->id; }
int player_get_stance(ee_player* p, int) { return layer::obj<EEPlayer>(p)->enemy; }
ee_unit* player_get_units(ee_player* p) { return layer::as<ee_unit*>(layer::obj<EEPlayer>(p)->mFirstUnit); }
ee_player* unit_get_owner(ee_unit* u) { return layer::as<ee_player*>(layer::obj<EEUnit>(u)->owner); }
ee_unit_vis* unit_get_vis(ee_unit* u) { assert(mapped); return layer::as<ee_unit_vis*>(u); }
uint16_t* unit_vis_get_seen(ee_unit_vis* u) { return layer::obj<EEUnit>(u)->sight; }
ee_unit_type* unit_get_type_data(ee_unit* u) { return layer::as<ee_unit_type*>(layer::obj<EEUnit>(u)->GetUnitClass()); }
int unit_type_get_class_id(ee_unit_type* t) { return layer::obj<EEUnitClass>(t)->mCategory; }
ee_unit* unit_get_physics(ee_unit* u) { return u; }
int unit_get_foundation(ee_unit* u) { return layer::obj<EEUnit>(u)->foundation; }
int unit_get_serial(ee_unit* u) { return layer::obj<EEUnit>(u)->id; }
int unit_get_x(ee_unit* u) { return layer::obj<EEUnit>(u)->mTileX; }
int unit_get_y(ee_unit* u) { return layer::obj<EEUnit>(u)->mTileY; }
void* game_map() { return mapped ? &gWorld : nullptr; }
ee_player* intel_file_get_player(ee_intel_file* f) {
    return layer::as<ee_player*>(layer::obj<EECPIntelligencePlayerFile>(f)->mPlayer);
}
void intel_file_set_area_left(ee_intel_file* f, int x) { layer::obj<EECPIntelligencePlayerFile>(f)->mBounds.mLeft = x; }
void intel_file_set_area_right(ee_intel_file* f, int x) { layer::obj<EECPIntelligencePlayerFile>(f)->mBounds.mRight = x; }
void intel_file_set_area_top(ee_intel_file* f, int y) { layer::obj<EECPIntelligencePlayerFile>(f)->mBounds.mTop = y; }
void intel_file_set_area_bottom(ee_intel_file* f, int y) { layer::obj<EECPIntelligencePlayerFile>(f)->mBounds.mBottom = y; }
void observe(ee_player*, int, int);
void set_vanilla(ee_player*);
void install_vision(int);
void remember(int, int);
void check_counts(int, int, unsigned, unsigned);
}

int main()
{
    EEComputerPlayer one{{1}}, two{{2}};
    EEPlayer owner{3};
    auto* p1 = layer::as<ee_player*>(&one);
    observe(p1, 3, 1);
    observe(layer::as<ee_player*>(&two), 3, 1);
    EEComplexUnit dead{{&owner, 1, 98, 97, 0}}, hidden{{&owner, 2, 85, 80}}, visible{{&owner, 3, 7, 11}};
    EEComplexUnit worker{{&owner, 4, 20, 15}};
    owner.mFirstUnit = &dead;
    dead.mNext = &hidden;
    hidden.mNext = &visible;
    visible.mNext = &worker;
    EEUGGather gather;
    gather.mResource = &hidden;
    worker.type.mCategory = kUnitCategoryLandCitizen;
    worker.mGoalState = &gather;
    for (auto* unit : {&dead, &hidden, &visible, &worker}) {
        unit->mComplexUnit = unit;
        unit->type.mFamily = kUnitFamilyHuman;
        unit->sight[1] = unit->sight[2] = 1;
    }
    hidden.type.mAIKind = 2;
    hidden.sight[2] = visible.sight[1] = 2;
    EECPIntelligencePlayerFile file{&one, &owner}, other{&two, &owner};
    auto stock = [&] {
        file.Update(&one, true, true);
        assert(file.mTotalAttack == 9 && file.mBounds.mRight == 98 && file.mBounds.mBottom == 97);
        assert(file.mNumLandUnits == 2 && file.mNumGatherers == 1 && file.mResources[2] == 1);
    };
    stock(); // unregistered
    install_vision(0);
    stock();
    install_vision(1);
    assert(!patch_intel_file_hp(nullptr));
    assert(!patch_intel_file_hp([](ee_player*, ee_intel_file*, ee_unit*, int, int) { return 1; }));
    nested = &other;
    trigger = &visible;
    visits = 0;
    file.Update(&one, true, true);
    assert(!nested && visits == 8);
    check_counts(1, 3, 1, 3);
    check_counts(2, 3, 1, 3);
    assert(file.mBounds.mLeft == 7 && file.mBounds.mTop == 11 && file.mBounds.mRight == 7 && file.mBounds.mBottom == 11);
    assert(other.mBounds.mLeft == 85 && other.mBounds.mRight == 85 && other.mBounds.mTop == 80);
    assert(file.mTotalAttack == 3 && file.mLandStrength == 4 && file.mStrength == 2);
    assert(file.mFamilies.size() == 1 && file.mFamilies[0].mCount == 1 && file.mFamilies[0].mFamily == 1);
    assert(file.mUnitTypes.size() == 1 && file.mUnitTypes[0].mUnitType == 1 && other.mUnitTypes[0].mUnitType == 2);
    assert(file.mArmies.size() == 1 && !file.mResources[2] && !file.mNumGatherers);
    assert(file.mNextUpdate == 30010);
    gPhysics->mGameTime = file.mNextUpdate;
    file.Update(&one, false, false);
    assert(visits == 8 && file.mArmies.size() == 1);
    ++gPhysics->mGameTime;
    denied = &visible;
    file.Update(&one, false, false);
    denied = nullptr;
    assert(visits == 12 && !file.mTotalAttack && !file.mBounds.mLeft && !file.mBounds.mRight && !file.mBounds.mTop);
    assert(file.mArmies.empty() && file.mFamilies.empty() && file.mUnitTypes.empty());
    owner.mFirstUnit = &hidden; // living, unseen head
    file.Update(&one, true, false);
    assert(file.mBounds.mRight == 7 && file.mArmies.empty() && file.mNumLandUnits == 1);
    visible.type.mCategory = 9;
    visible.foundation = true;
    file.Update(&one, true, false);
    assert(!file.mTotalAttack && file.mFamilies.empty() && !file.mBounds.mRight);
    visible.foundation = false;
    visible.type.mCategory = 0;
    remember(1, worker.id);
    file.Update(&one, true, false);
    assert(file.mBounds.mRight == 20 && file.mNumGatherers == 1 && file.mResources[2] == 1);
    mapped = false;
    file.Update(&one, true, true);
    assert(!file.mStrength && !file.mBounds.mRight && !file.mTotalAttack && file.mArmies.empty());
    mapped = true;
    owner.mFirstUnit = nullptr;
    visits = 0;
    file.Update(&one, true, true);
    assert(!visits && !file.mBounds.mLeft && file.mFamilies.empty());
    owner.mFirstUnit = &dead;
    EEComputerPlayer replacement{{1}};
    observe(layer::as<ee_player*>(&replacement), 3, 1);
    stock(); // same numerical ID, different registered observer
    observe(p1, 3, 1);
    one.enemy = false;
    stock();
    one.enemy = true;
    set_vanilla(p1);
    stock();
    set_vanilla(nullptr);
    file.mOwner = &two;
    stock();
    file.mOwner = &one;
    install_vision(0);
    stock();
}
