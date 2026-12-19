// Exercise the real decision code, native overrides and host ferry body with synthetic ships and goals.
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>
#include "ee/EEModOverride.h"
#include "api/layer.h"

struct EEUnit {
    long GetTileX() const { return 12; }
    long GetTileY() const { return 34; }
};
struct EEComplexUnit;
using Fleet = std::vector<EEComplexUnit*>;
struct EETileCoordinate {
    long mX, mY;
    long GetX() const { return mX; }
    long GetY() const { return mY; }
};
enum { unload, load, gather, kActionPrepareToMove };
struct EEUnitGoal {
    int mKind;
    explicit EEUnitGoal(int k) : mKind(k) {}
    virtual ~EEUnitGoal() = default;
    EEUnitGoal* Clone() { return new EEUnitGoal(mKind); }
};
static bool canUnload;
static int attempts;
constexpr int kGoalUnloadTransport = unload;
struct EEUGUnloadTransport : EEUnitGoal {
    EETileCoordinate mDestination;
    EEUGUnloadTransport(EEComplexUnit*, long x, long y, bool ai) : EEUnitGoal(unload), mDestination{x, y}
    {
        assert(x == 12 && y == 34 && ai);
        ++attempts;
    }
    bool CanUnloadAtDestination() { return canUnload; }
};
struct EEUGLoadTransport : EEUnitGoal {
    EEUGLoadTransport(EEComplexUnit*, Fleet& workers, bool ai) : EEUnitGoal(load)
    {
        assert(ai && workers.size() == 2);
    }
};
struct EEUGGather : EEUnitGoal {
    EEUGGather(EEUnit*, EEUnit*, bool ai) : EEUnitGoal(gather) { assert(ai); }
};
struct EEComplexUnit : EEUnit {
    EEUnitGoal* mActiveGoal = nullptr;
    bool mIsDetachedFromAI = false;
    int cargo = 0;
    int GetNumCargoUnits() const { return cargo; }
    int mTransportCapacity = 5, mWeight = 2, serial = 9, clears = 0, moves = 0;
    std::vector<std::unique_ptr<EEUnitGoal>> goals;
    EEComplexUnit* GetUnitClass() { return this; }
    void ActionChanged(EEComplexUnit* u) { assert(u == this); }
    void ClearGoalQueue(int slot) { assert(!slot); ++clears; goals.clear(); }
    void SetGoal(EEUnitGoal* g, int append, int slot)
    {
        assert(!slot && append == goals.size());
        goals.emplace_back(g);
    }
    void StartAction(int action) { assert(action == kActionPrepareToMove); ++moves; }
    void check(int first) const
    {
        assert(clears == 1 && moves == 1 && goals.size() == 2);
        assert(goals[0]->mKind == first && goals[1]->mKind == load);
    }
};

namespace host {
struct EECPResourceManager { bool FerryGatherers(Fleet&, EEComplexUnit*, EEUnit*); };
#include "ferry.inc"
}

struct EECPResourceManager : host::EECPResourceManager {
    bool FerryGatherers(Fleet&, EEComplexUnit*, EEUnit*);
    void TransportIdle(EEComplexUnit*);
};
struct EECPPersonnel { void UnloadTransport(EEComplexUnit*); };
#include "adapters.inc"

static EECPResourceManager manager;
static EECPPersonnel personnel;
static EEComplexUnit ship, a, b, c;
static EEUnit resource;
static Fleet workers{&a, &b, &c};
static int shores, ferries;
static bool original(EECPResourceManager* self, Fleet& units, EEComplexUnit* tr, EEUnit* dest)
{
    assert(self == &manager && &units == &workers && tr == &ship && dest == &resource);
    ++ferries;
    return self->host::EECPResourceManager::FerryGatherers(units, tr, dest);
}
static void idle(EECPPersonnel* self, EEComplexUnit* tr)
{
    assert(self == &personnel && tr == &ship);
    ++shores;
}
decltype(sNext_idle_unload) sNext_idle_unload = idle;
decltype(sNext_ferry_gatherers) sNext_ferry_gatherers = original;

#define internal static
static FILE* g_log;
static struct landing {
    int phase, wst, nships, staged;
    ee_unit* ships[2];
    int ships_id[2];
    struct { int x, y; } unload[2], stage;
} g_ld[16];
static struct { int tr_crossings; } g_cen[16];
static unsigned g_foreign_unload[8], g_ld_mgr_refused;
static bool vanilla, outpost, own;
static int unit_get_serial(ee_unit* u) { return layer::obj<EEComplexUnit>(u)->serial; }
static int unit_owner_index(ee_unit*) { return 1; }
static int unit_get_owner(ee_unit* u) { return unit_owner_index(u); }
static bool is_vanilla(int) { return vanilla; }
static bool expand_ship(ee_unit*) { return outpost; }
static bool own_transport(ee_unit*) { return own && !vanilla; }
#include "filters.inc"

static void check(bool allowIdle, bool allowFerry)
{
    int s = shores, f = ferries, n = attempts;
    personnel.UnloadTransport(&ship);
    assert(manager.FerryGatherers(workers, &ship, &resource));
    assert(shores == s + allowIdle && ferries == f + allowFerry && attempts == n + allowFerry);
    assert(workers == Fleet({&a, &b, &c}));
}

#include "destination.inc"
static int delegated, queued, refused;
static void fallback(EECPResourceManager*, EEComplexUnit*) { ++delegated; }
decltype(sNext_unload_retry_give) sNext_unload_retry_give = fallback;
static bool expand_unload_ok(ee_unit*, int x, int y) { return x == 12 && y == 34; }
#define EE_MOD_NATIVE
static bool ld_same(ee_unit* u, int id) { return unit_get_serial(u) == id; }
static bool ld_alive(ee_unit*) { return true; }
static int unit_get_x(ee_unit*) { return 1; }
static int unit_get_y(ee_unit*) { return 2; }
static int unit_count_inside(ee_unit* u) { return layer::obj<EEComplexUnit>(u)->cargo; }
static uint32_t game_time() { return 1000; }
static bool goal_is_unload(ee_goal* g) { return layer::obj<EEUnitGoal>(g)->mKind == unload; }
#include "watch.inc"
static void unit_give_goal(ee_unit* u, ee_goal* g, int slot)
{
    assert(u == layer::as<ee_unit*>(&ship) && slot == 0);
    ++queued;
    delete layer::obj<EEUnitGoal>(g);
}
#define OBJ_DELETE(g) do { ++refused; delete layer::obj<EEUnitGoal>(g); } while (0)
#define __thiscall
#include "retry.inc"

static void retries()
{
    assert(patch_unload_retry_give(hook_unload_retry_give));
    manager.TransportIdle(&ship); // no active goal
    assert(delegated == 1);
    ship.mActiveGoal = ship.goals[0].get();
    manager.TransportIdle(&ship); // no cargo
    ship.cargo = 1;
    manager.TransportIdle(&ship); // still attached
    assert(!queued && !refused && delegated == 1);
    ship.mIsDetachedFromAI = true;
    auto& l = g_ld[15];
    l.ships_id[1] = ship.serial;
    l.unload[1] = {15, 31};
    ee_unit* u = layer::as<ee_unit*>(&ship);
    ee_goal* goal = layer::as<ee_goal*>(ship.mActiveGoal);
    ld_fu_native(u, goal, LD_FU_SUBGROUP);
    assert(!g_fu[0].sh); // logging off
    g_log = tmpfile();
    assert(g_log);
    ld_fu_native(u, layer::as<ee_goal*>(ship.goals[1].get()), LD_FU_SUBGROUP);
    assert(!g_fu[0].sh); // a load
    ld_fu_native(u, goal, LD_FU_SUBGROUP);
    assert(g_fu[0].sh == u && g_fu[0].x == 12 && g_fu[0].y == 34);
    ld_fu_given(goal, 0);
    assert(!g_fu[0].sh);
    l.phase = 2;
    manager.TransportIdle(&ship); // boarding
    l.phase = 3;
    manager.TransportIdle(&ship); // unloading, within three tiles on both axes
    l.phase = 4;
    l.wst = 2;
    manager.TransportIdle(&ship); // wave boarding
    l.wst = 3;
    manager.TransportIdle(&ship); // wave at sea
    l.unload[1].x = 16;
    manager.TransportIdle(&ship); // wrong destination
    rewind(g_log);
    char line[512];
    assert(fgets(line, sizeof line, g_log) && strstr(line, "P15 subgroup") && strstr(line, "refused"));
    int refusals = 0;
    while (fgets(line, sizeof line, g_log))
        if (strstr(line, "# ldforeign: P15 TransportIdle") && strstr(line, "refused")) ++refusals;
    assert(refusals == 3);
    fclose(g_log);
    g_log = nullptr;
    assert(queued == 2 && refused == 3 && g_ld_retry_refused == 3 && delegated == 1);
}

struct EETile { long mTerrainType; };
struct EEMap { int mSize; EETile* mTiles[9]; };
#include "docks.inc"

static void docks()
{
    EETile water{1}, land{0}, space{12}, cliff{9}, shallow{10};
    EEMap map{3, {&land, &water, &shallow, &land, &land, &cliff, &space, nullptr, &water}};
    auto* m = layer::as<ee_map*>(&map);
    assert(!dock_shore_ok(m, 1, 1, 1)); // the center is outside the shore count
    map.mTiles[8] = &land;
    assert(dock_shore_ok(m, 1, 1, 1)); // third land tile, in the corner
    assert(!dock_shore_ok(m, 0, 0, 1));
    for (int mask = 0; mask < 16; ++mask) {
        int count = 0;
        for (int i = 0; i < 4; ++i) {
            bool isSpace = mask & (1 << i);
            map.mTiles[(i / 2) * 3 + i % 2] = isSpace ? &space : &land;
            count += isSpace;
        }
        assert(space_dock_ok(m, 0, 0, 2) == (count == 1 || count == 3));
    }
    assert(!space_dock_ok(m, -1, 0, 2) && !space_dock_ok(m, 1, 1, 2));
}

int main()
{
    docks();
    auto& landing = g_ld[15];
    landing.phase = 1;
    landing.nships = 2;
    landing.ships[1] = layer::as<ee_unit*>(&ship);
    landing.ships_id[1] = ship.serial;
    check(true, true); // landing setting off, destination invalid
    assert(patch_idle_unload(ld_block_idle_unload));
    assert(patch_ferry_gatherers(ld_block_ferry));
    canUnload = true;
    check(false, false);
    assert(g_ld_mgr_refused == 1 && g_foreign_unload[2] == 1);
    own = outpost = true;
    check(false, false);
    assert(g_cen[1].tr_crossings == 0);
    outpost = false;
    landing.phase = 0;
    check(true, false); // the mod's economy reserves crossings only
    assert(g_cen[1].tr_crossings == 1);
    assert(!ship.clears && !a.clears && !b.clears && !c.clears);
    canUnload = false;
    own = false;
    check(true, true);
    landing.phase = 3;
    vanilla = true;
    check(true, true);
    vanilla = false;
    check(false, false);
    ++ship.serial; // address reused, legal ferry with room for two
    canUnload = true;
    check(true, true);
    ship.check(unload);
    a.check(gather);
    b.check(gather);
    assert(!c.clears && !c.moves && c.goals.empty());
    retries();
    puts("dock placement, transport filters, dispatch, ferry goals and landing retries passed");
}
