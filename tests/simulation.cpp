// Real host methods and C adapters, synthetic file, players and map list.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "api/layer.h"
#include "ee/EEUnitClassIDs.h"

struct FSFile {
    int fail, calls = 0;
    unsigned long target = 0;
    long Write(unsigned long value) {
        if (++calls == 1) target = value;
        return calls == fail ? 37 : 0;
    }
};
struct EEUnitGoal {
    long Save(unsigned long major, unsigned long minor, FSFile& file) {
        assert(major == 10 && minor == 76);
        return file.fail == 0 ? 29 : 0;
    }
};
struct EEUnit { unsigned long GetUnitID() { return 812; } };
struct EEUGBuildRepair : EEUnitGoal {
    EEUnit* mTarget;
    bool mWorkerCountIncremented{}, mFirstTickAdjusted{}, mIsRepair{};
    long mFirstTickAmount{};
    long Save(unsigned long, unsigned long, FSFile&);
};
struct EEGameOptions {
    long GetEpochStart() const { return 14; }
    long GetVariant() const { return 3; }
};
struct Name : std::string {
    using std::string::operator=;
    operator const char*() const { return c_str(); }
};
struct EERMGenerator { Name mName; std::string mDisplayName, mModuleName; };
struct EERandomMap { static inline std::vector<EERMGenerator> sRandomMapGenerators; };

static unsigned long EERMGetNumberOfGenerators() { return EERandomMap::sRandomMapGenerators.size(); }

struct EEComplexUnit;
struct EEWUnitsOffMapInfo { int mReason{}; };
struct Group { bool Contains(EEComplexUnit*) { return false; } };
struct Player {
    Group* mActiveGroup;
    EEWUnitsOffMapInfo info;
    EEWUnitsOffMapInfo* GetOffMapInfo(EEComplexUnit*) { return &info; }
} player;
static struct { Player* GetCurrentPlayer() { return nullptr; } } gWorld;
struct UI { void PostMessage424Once() { assert(false); } } *gUserInterface;
struct UnitClass {
    int mWeight = 2, additions = 0;
    bool IsTransport() { return true; }
    int GetUnitType() { return 0; }
    void CargoAdded(EEComplexUnit*, EEComplexUnit*, bool flag) { assert(!flag); ++additions; }
} type;
struct EEComplexUnit {
    UnitClass* mUnitClass = &type;
    Player* mPlayer = &player;
    EEComplexUnit* mContainer{};
    int mHitPoints = 1, mCargoRoom = 1, refs = 0;
    bool offMap = false;
    std::vector<EEComplexUnit*> mCargo;
    struct { float yaw; void SetYaw(float angle) { yaw = angle; } } mOrientation;
    UnitClass* GetUnitClass() { return mUnitClass; }
    void Reference() { ++refs; }
    void TakeOffMap() { offMap = true; }
    long LoadCargo(EEComplexUnit*, bool, bool);
};
enum { kModEventCargoLoaded };
static int handler, announcements;
static int* gModHandlers[] = { &handler };
static void EEModAnnounceCargoLoaded(EEComplexUnit*, EEComplexUnit*) { ++announcements; }

struct GETransformation {
    float mMatrix[4][4];
    explicit GETransformation(bool) {}
    void SetOrientationYPR(float, float, float);
};
#define UMCos std::cos
#define UMSin std::sin
#include "stock.inc"
#include "native.inc"
static char title[] = "Localized";
static int g_mapgen_added;
static FILE* g_log;
#define MG_NAME "Age of AI"
#define internal static
static const char* word(const char*) { return title; }
#define os_strcmp strcmp
#define log_locked(...) ((void)0)
#include "registration.inc"
#include "simulation_ground.h"

static void saves()
{
    EEUnit target;
    EEUGBuildRepair goal;
    for (EEUnit* unit : { &target, static_cast<EEUnit*>(nullptr) }) {
        goal.mTarget = unit;
        for (int fail = 0; fail <= 6; ++fail) {
            FSFile file{fail};
            assert(goal.Save(10, 76, file) == (fail == 0 ? 29 : fail <= 5 ? 37 : 0));
            assert(file.calls == (fail <= 5 ? fail : 5) && goal.mTarget == unit);
            if (fail) assert(file.target == (unit ? unit->GetUnitID() : ~0UL));
        }
    }
}

int main()
{
    saves();
    ground();
    EEGameOptions options;
    auto setup = layer::as<ee_setup*>(&options);
    assert(setup_get_start_epoch(setup) == 14 && setup_get_variant(setup) == 3);
    auto& types = EERandomMap::sRandomMapGenerators;
    mapgen_types_add();
    assert(types.empty() && !g_mapgen_added);
    map_types_add("stock", "Stock", "Original");
    mapgen_types_add();
    mapgen_types_add();
    title[0] = '?';
    assert(types.size() == 2 && types[0].mName == "stock");
    assert(!map_types_at(2) && !strcmp(map_type_name_text(map_types_at(1)), MG_NAME));
    assert(types[1].mName == "Age of AI" && types[1].mDisplayName == "Localized" && types[1].mModuleName == "Default");

    EEComplexUnit ship, cargo;
    auto h = layer::as<ee_unit*>(&ship), c = layer::as<ee_unit*>(&cargo);
    assert(unit_board(h, c, 0) == 7);
    cargo.mHitPoints = 0;
    assert(unit_board(h, c, 1) == 7 && ship.mCargo.empty() && !cargo.offMap);
    cargo.mHitPoints = 1;
    assert(unit_board(h, c, 1) == 0 && cargo.offMap && cargo.mContainer == &ship);
    assert(ship.mCargo.size() == 1 && ship.mCargo[0] == &cargo && ship.mCargoRoom == -1);
    assert(ship.refs == 1 && cargo.refs == 1 && type.additions == 1 && announcements == 1 && player.info.mReason == 1);

    float matrix[4][4] = {{0,0,0,11}, {0,0,0,12}, {0,0,0,13}, {14,15,16,17}};
    transform_orient(matrix, 0.75f, 0.0f, 0.0f);
    unit_set_yaw(c, 0.75f);
    assert(matrix[0][0] == std::cos(cargo.mOrientation.yaw) && matrix[1][0] == std::sin(0.75f));
    assert(matrix[0][1] == -matrix[1][0] && matrix[2][2] == 1.0f);
    for (int i = 0; i < 4; ++i) assert(matrix[3][i] == i + 14);
    for (int i = 0; i < 3; ++i) assert(matrix[i][3] == i + 11);
    puts("PASS build save target IDs and errors, map list, setup, cargo and rotation");
}
