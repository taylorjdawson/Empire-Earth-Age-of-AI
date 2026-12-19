// Exercise the real decision code, native overrides and host ferry body with synthetic ships and goals.
#include <cassert>
#include <cstdio>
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
struct EETileCoordinate {};
enum { unload, load, gather, kActionPrepareToMove };
struct EEUnitGoal {
    int kind;
    explicit EEUnitGoal(int k) : kind(k) {}
    virtual ~EEUnitGoal() = default;
    EEUnitGoal* Clone() { return new EEUnitGoal(kind); }
};
static bool canUnload;
static int attempts;
struct EEUGUnloadTransport : EEUnitGoal {
    EEUGUnloadTransport(EEComplexUnit*, long x, long y, bool ai) : EEUnitGoal(unload)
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
        assert(goals[0]->kind == first && goals[1]->kind == load);
    }
};

namespace host {
struct EECPResourceManager { bool FerryGatherers(Fleet&, EEComplexUnit*, EEUnit*); };
#include "ferry.inc"
}

struct EECPResourceManager : host::EECPResourceManager { bool FerryGatherers(Fleet&, EEComplexUnit*, EEUnit*); };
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
static struct { int phase, nships; ee_unit* ships[2]; int ships_id[2]; } g_ld[16];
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

int main()
{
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
    puts("transport filters, dispatch and ferry goals passed");
}
