#include <cassert>
#include <deque>
#include <map>
#include <string>
#include <vector>
#include "lle/USort.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

struct Mods {
    bool expansion = false;
    Mods* FindActive(const std::string& id) {
        assert(id == "unearthed.aoc");
        return expansion ? this : nullptr;
    }
} gModManager;
struct EETown {
    long mTownID;
    EETown(void*, long id) : mTownID(id) {}
} home(nullptr, 21);
struct UnitClass {
    long mTechnology;
    bool land;
    bool IsBuilding() { return true; }
    bool IsLandBuilding() { return land; }
} product{42, true}, maker{10, true};
UnitClass* gUnitClassTable[] = {nullptr, &product, &maker};
constexpr unsigned long gUnitClassTableSize = 3;
static std::vector<int> queued;
struct ee_unit { int serial, x, y, visible; };
struct EEComplexUnit : ee_unit {
    bool mIsBuilt = true;
    int mCargoRoom = 1, depth = 0;
    EETown* FindNearestTown() { return &home; }
    UnitClass* GetUnitClass() { return &maker; }
    int GetBuildQueueSize() { return depth; }
    void QueueResearch(long id, bool flag) {
        assert(id == 42 && !flag && mIsBuilt);
        queued.push_back(serial);
        ++depth;
    }
};
struct Data { std::vector<long> mUnitClasses{2}; } data;
struct EETechTreeNode {
    Data* mData = &data;
    bool researched = false, available = false;
    long GetUnitClass(unsigned long i) { return mData->mUnitClasses.at(i); }
    long ResearchNode();
} node;
struct Tree { EETechTreeNode* Get(long tech) { return tech == 42 ? &node : nullptr; } } tree;
struct Player { Tree* mTechnologies = &tree; } player;
struct EECPUMRequest {
    unsigned long mUnitClass, mCount;
    long mTownID;
    unsigned short mContinent;
};
struct EECPUnitManager {
    Player* mPlayer = &player;
    std::deque<EEComplexUnit*> units;
    std::map<unsigned long, unsigned long> mWaitingCounts{{1, 5}};
    long mNumWaiting = 5, mNumInProduction = 0;
    auto* GetUnits(unsigned long type) { assert(type == 2); return &units; }
} manager;
static int regular, calls;
static bool sNext_train_units(EECPUnitManager* m, EECPUMRequest& r, long& made) {
    assert(m == &manager && r.mTownID == 21 && r.mContinent == 9);
    ++regular;
    made = 1;
    return true;
}
#include "native.inc"
decltype(sNext_tech_grant) sNext_tech_grant = [](EETechTreeNode* n) {
    assert(n == &node);
    ++calls;
    if (n->researched) return 2L;
    if (!n->available) return 9L;
    n->researched = true;
    return 0L;
};
extern "C" int tech_get_researched(ee_tech* n) { return layer::obj<EETechTreeNode>(n)->researched; }
extern "C" void install_hooks();
extern "C" int pinned(ee_unit_mgr*, int, unsigned, ee_unit*, int);
extern "C" ee_town* ordinary(ee_unit*);
extern "C" void check_log();
extern "C" void check_intel();

int main()
{
    auto* um = layer::as<ee_unit_mgr*>(&manager);
    EEComplexUnit a{{1, 3}}, b{{2, 4}}, c{{3, 3}}, unfinished{{4, 3}};
    unfinished.mIsBuilt = false;
    manager.units = {&a, &b, &c, &unfinished};
    a.depth = 3;
    assert(node.ResearchNode() == 9 && calls == 1);
    assert(pinned(um, 1, 3, nullptr, 1) == -1);
    install_hooks();
    assert(!patch_train_town(nullptr) && !patch_train_town([](ee_unit*) -> ee_town* { return nullptr; }));
    assert(ordinary(&a) == layer::as<ee_town*>(&home));
    int req[] = {1, 1, 21, 9};
    unsigned made = 0;
    assert(unit_mgr_train(um, req, reinterpret_cast<uintptr_t>(&made)) && made == 1);
    assert(pinned(um, 1, 3, nullptr, -1) == -1);
    assert(pinned(um, 1, 3, nullptr, 1) == 3);
    assert((queued == std::vector<int>{3, 1, 3}));
    assert(manager.mNumWaiting == 2 && manager.mWaitingCounts[1] == 2 && manager.mNumInProduction == 3);
    queued.clear();
    assert(pinned(um, 1, 3, &b, 1) == 3);
    assert((queued == std::vector<int>{2, 2, 2}));
    assert(manager.mNumWaiting == 2 && manager.mWaitingCounts[1] == 2 && manager.mNumInProduction == 6);
    queued.clear();
    assert(pinned(um, 1, 8, nullptr, 1) == 0);
    assert(pinned(um, -1, 3, nullptr, 1) == 0);
    gModManager.expansion = true;
    maker.land = false;
    a.mCargoRoom = c.mCargoRoom = 0;
    assert(pinned(um, 1, 3, nullptr, 1) == 0);
    assert(queued.empty() && manager.mNumInProduction == 6);
    a.mCargoRoom = 1;
    assert(pinned(um, 1, 3, nullptr, 1) == 3);
    assert((queued == std::vector<int>{1, 1, 1}));
    assert(ordinary(&b) == layer::as<ee_town*>(&home) && regular == 1);
    gModManager.expansion = false;
    assert(node.ResearchNode() == 9 && calls == 2);
    node.available = true;
    assert(node.ResearchNode() == 0 && calls == 3);
    assert(node.ResearchNode() == 2 && calls == 4);
    check_log();
    check_intel();
}
