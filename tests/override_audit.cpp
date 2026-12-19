// The actual host queue and chain operations over synthetic objects.
#include <cassert>
#include <deque>
#include <thread>
#include <vector>
#include "ee/EEModOverride.h"
#include "api/layer.h"

struct EEUnitGoal {
    virtual ~EEUnitGoal() = default;
    int mAction = -1, mKind = 0;
    void SetPathAttempts(int n) { assert(n == 0); }
};
constexpr int kGoalLocation = 1, kActionIdle = 5000;
struct EEUGLocation : EEUnitGoal { bool mIsAutoWaypoint = false; };
struct EECPUnitManager;
using EEPlayer = EECPUnitManager;
struct EECPCivilizationManager {
    EEPlayer* mPlayer;
    void RepairBuildings();
};
constexpr int kGoalBuildRepair = 4;
static int destroyed;
struct EEUGBuildRepair : EEUnitGoal {
    EEPlayer* mPlayer;
    EEUnitGoal* mTarget;
    EEUGBuildRepair(EEPlayer* p, EEUnitGoal* target) : mPlayer(p), mTarget(target) { mKind = kGoalBuildRepair; }
    ~EEUGBuildRepair() override { ++destroyed; }
};
struct Queue {
    std::deque<EEUnitGoal*> mGoals;
    EEUnitGoal* GetFront() { return mGoals.front(); }
    void PopFront() { mGoals.pop_front(); }
    void AddFront(EEUnitGoal* goal) { mGoals.push_front(goal); }
};
struct Action { int mType; } idle{kActionIdle}, moving{8000};

namespace host {
struct RTSUnit;
struct Node { RTSUnit *mNext, *mPrev; };
struct RTSUnit {
    Node* mTileNode = nullptr;
    bool mIsValid = false, mIsNodeFreed = false;
    void Unlink();
    void FreeNode();
};
struct RTSDummyUnit : RTSUnit { RTSUnit* mFirst = nullptr; } head;
RTSDummyUnit* RTSDummyHead(RTSUnit* u) { return u == &head ? &head : nullptr; }
struct EEComplexUnit {
    std::vector<Queue> mGoalQueues{1};
    EEUnitGoal *mActiveGoal = nullptr, *mGoalState = nullptr;
    Action* mCommand = nullptr;
    EEUnitGoal* GetQueuedGoal(long i) { return mGoalQueues[i].GetFront(); }
    void SetIsFiringHigh(bool) {}
    void SetGoal(EEUnitGoal*, bool, long);
};
#define ESVERIFY_AT(condition, line) assert(condition)
#include "host.inc"
}

struct RTSUnit : host::RTSUnit { void FreeNode(); };
struct EEComplexUnit : host::EEComplexUnit {
    EEPlayer* mPlayer = nullptr;
    int starts = 0;
    bool hasIdle = true;
    void StartAction(long action) {
        assert(action == kActionIdle);
        ++starts;
        if (hasIdle) mCommand = &idle;
    }
    void SetGoal(EEUnitGoal*, bool, long);
};
struct EECPUnitManager {
    bool vanilla = false, hasPlayer = true;
    int wanted = 0, calls = 0;
    void Update(unsigned long);
    long GetWantedCitizens();
} outer, inner;
struct GE2DPoint {} point;
struct RTSMiniMap { void Ping(const GE2DPoint&); } map;
struct EEUnit { void TakeHit(EEUnit*, long, unsigned long, long); } victim, attacker;
struct { long mCurrentPlayer = 3; } gWorld;
#include "adapters.inc"
volatile unsigned g_own_hits = 0;

// The citizen hook, with synthetic player and worker queries.
extern "C" ee_player* unit_mgr_get_player(const ee_unit_mgr* m) {
    if (!layer::obj<const EECPUnitManager>(m)->hasPlayer) return nullptr;
    return reinterpret_cast<ee_player*>(const_cast<ee_unit_mgr*>(m));
}
extern "C" int is_vanilla(ee_player* p) { return layer::obj<EECPUnitManager>(p)->vanilla; }
extern "C" int unit_mgr_citizens(ee_unit_mgr*) { return 4; }
extern "C" int hook_cit_wanted(ee_unit_mgr*);

static int goals, frees, hits, alerts;
static void token() { assert(false); }
static void other() { assert(false); }
decltype(sNext_citizens_wanted) sNext_citizens_wanted = [](EECPUnitManager* m) {
    ++m->calls;
    return 17L;
};
decltype(sNext_citizen_update) sNext_citizen_update = [](EECPUnitManager* m, unsigned long t) {
    assert(t == 0x100000001ul);
    if (m == &outer)
        inner.Update(t);
    else
        assert(outer.GetWantedCitizens() == 17);
    m->wanted = m->GetWantedCitizens();
};
decltype(sNext_goalset_read) sNext_goalset_read = [](EEComplexUnit* u, EEUnitGoal* goal, bool keep, long i) {
    ++goals;
    u->host::EEComplexUnit::SetGoal(goal, keep, i);
};
decltype(sNext_unit_node_free) sNext_unit_node_free = [](RTSUnit* u) {
    ++frees;
    u->host::RTSUnit::FreeNode();
};
decltype(sNext_attack_alert) sNext_attack_alert = [](RTSMiniMap* m, const GE2DPoint& p) {
    assert(m == &map && &p == &point);
    ++alerts;
};
decltype(sNext_attack_hit) sNext_attack_hit = [](EEUnit* u, EEUnit* a, long damage, unsigned long player, long mode) {
    assert(u == &victim && a == &attacker && damage == 0x100000001L);
    ++hits;
    if (mode == 1) {
        assert(player == 3);
        u->TakeHit(a, damage, 4, 0);
        std::thread([] { map.Ping(point); }).join();
    }
    map.Ping(point);
};

extern "C" ee_player* unit_get_owner(const ee_unit* u) {
    return layer::as<ee_player*>(layer::obj<EEComplexUnit>(u)->mPlayer);
}
extern "C" {
void hook_repair_goal(ee_unit*, ee_goal*, int8_t, int);
extern unsigned g_repair_refused[16], g_repair_walking[16];
extern int raided, held;
extern ee_goal* other_order;
}
static EEComplexUnit worker;
static EEUnitGoal building;
static EEPlayer* orderPlayer = &outer;
static bool keep = true;
static long queueIndex;
decltype(sNext_repair_goal) sNext_repair_goal = [](EECPCivilizationManager*) {
    worker.SetGoal(new EEUGBuildRepair(orderPlayer, &building), keep, queueIndex);
};

static void repairs()
{
    EECPCivilizationManager manager{&outer};
    worker.mPlayer = &outer;
    raided = 1;
    auto accepted = [&] {
        int before = goals, deleted = destroyed;
        manager.RepairBuildings();
        auto& queue = worker.mGoalQueues[queueIndex].mGoals;
        assert(goals == before + 1 && destroyed == deleted && !queue.empty());
        assert(queue.front()->mKind == kGoalBuildRepair);
        delete queue.front();
        queue.pop_front();
        worker.mActiveGoal = worker.mGoalState = nullptr;
    };
    accepted(); // disabled
    assert(!patch_repair_goal(nullptr));
    assert(patch_repair_goal(hook_repair_goal) && patch_repair_goal(hook_repair_goal));
    assert(!patch_repair_goal([](ee_unit*, ee_goal*, int8_t, int) { assert(false); }));
    int before = goals, deleted = destroyed;
    manager.RepairBuildings();
    assert(destroyed == deleted + 1 && goals == before && g_repair_refused[3] == 1);
    assert(!worker.mActiveGoal && worker.mGoalQueues[0].mGoals.empty());
    held = 1;
    EEUGBuildRepair walking(&outer, &building);
    other_order = layer::as<ee_goal*>(&walking);
    manager.RepairBuildings();
    assert(destroyed == deleted + 2 && goals == before && g_repair_walking[3] == 1);
    other_order = nullptr;
    worker.mGoalQueues[0].AddFront(&walking);
    accepted(); // a covered site, re-enter the ordinary missing-command guard
    assert(worker.starts == 1 && walking.mAction == kActionIdle);
    worker.mGoalQueues[0].PopFront();
    held = 0;
    outer.vanilla = true;
    accepted();
    outer.vanilla = false;
    orderPlayer = &inner;
    accepted();
    orderPlayer = &outer;
    worker.mPlayer = &inner;
    accepted();
    worker.mPlayer = &outer;
    keep = false;
    accepted();
    keep = true;
    worker.mGoalQueues.resize(2);
    queueIndex = 1;
    accepted();
    worker.SetGoal(&walking, true, 0); // outside RepairBuildings
    assert(worker.mActiveGoal == &walking && g_repair_refused[3] == 1);
    worker.mGoalQueues[0].PopFront();
    worker.mActiveGoal = worker.mGoalState = nullptr;
}

int main()
{
    outer.Update(0x100000001ul);
    assert(outer.wanted == 17 && inner.wanted == 17);
    assert(!patch_citizens_wanted(nullptr));
    assert(patch_citizens_wanted(hook_cit_wanted) == 1);
    assert(!patch_citizens_wanted([](ee_unit_mgr*) { return -1; }));
    assert(outer.GetWantedCitizens() == 17); // opening demand
    outer.Update(0x100000001ul);
    assert(outer.wanted == 4 && inner.wanted == 4 && outer.calls == 5 && inner.calls == 2);
    assert(outer.GetWantedCitizens() == 17);
    outer.vanilla = true;
    outer.Update(0x100000001ul);
    assert(outer.wanted == 17);
    outer.vanilla = false;
    outer.hasPlayer = false;
    outer.Update(0x100000001ul);
    assert(outer.wanted == 17);

    EEComplexUnit u;
    EEUnitGoal first, second, third;
    u.SetGoal(&first, true, 0);
    assert(u.starts == 0 && u.mActiveGoal == &first);
    assert(!patch_goalset_read(nullptr));
    assert(patch_goalset_read(token) && !patch_goalset_read(other));
    u.SetGoal(&second, true, -1);
    u.SetGoal(&second, true, 1);
    assert(u.starts == 0);
    u.SetGoal(&second, true, 0);
    assert(u.starts == 1 && first.mAction == kActionIdle && u.mActiveGoal == &second);
    u.mCommand = &moving;
    u.SetGoal(&third, true, 0);
    assert(second.mAction == 8000 && u.starts == 1);
    u.mCommand = nullptr;
    u.hasIdle = false;
    u.SetGoal(&second, false, 0);
    assert(u.starts == 1);
    u.SetGoal(&third, true, 0);
    assert(u.starts == 2 && u.mActiveGoal == &third && goals == 7);

    repairs();

    RTSUnit a, b, c, empty;
    empty.FreeNode();
    a.mTileNode = new host::Node{nullptr, &host::head};
    host::head.mFirst = &a;
    a.FreeNode();
    assert(host::head.mFirst == &a && !a.mTileNode); // no guard until installed
    assert(!patch_unit_node_free(nullptr, nullptr));
    int sites = 2;
    assert(patch_unit_node_free(token, &sites) == 2 && sites == 4);
    assert(!patch_unit_node_free(other, nullptr));
    host::head.mFirst = &a;
    a.mTileNode = new host::Node{&b, &host::head};
    b.mTileNode = new host::Node{&c, &a};
    c.mTileNode = new host::Node{nullptr, &b};
    b.FreeNode();
    assert(!b.mTileNode && b.mIsNodeFreed && a.mTileNode->mNext == &c && c.mTileNode->mPrev == &a);
    a.FreeNode();
    assert(host::head.mFirst == &c && c.mTileNode->mPrev == &host::head);
    c.FreeNode();
    empty.FreeNode();
    assert(!host::head.mFirst && frees == 6);

    victim.TakeHit(&attacker, 0x100000001L, 3, 0);
    assert(alerts == 1 && hits == 1 && !g_own_hits);
    assert(!patch_attack_alert(nullptr));
    assert(patch_attack_alert(token) && !patch_attack_alert(other));
    victim.TakeHit(&attacker, 0x100000001L, 3, 1);
    assert(alerts == 3 && hits == 3 && g_own_hits == 1);
    map.Ping(point);
    assert(alerts == 4);
}
