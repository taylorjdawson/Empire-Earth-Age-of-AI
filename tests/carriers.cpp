// Exercise both native idle tails and the actual host goal completion with synthetic managers.
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include "ee/EEModOverride.h"
#include "api/layer.h"

enum { kActionPrepareToMove = 8000, kActionIdle = 5000, kGoalLoadTransport = 1, kUnitAINoHeading = -1,
       kMovementSea = 1, kMovementSeaOrSpace = 3, kUnitCategoryLandCitizen = CLS_LAND_CITIZEN,
       kUnitCategoryNavalCitizen = CLS_NAVAL_CITIZEN };
struct EEComplexUnit;
struct EEComputerPlayer;
struct EEPlayer {
    EEComputerPlayer* mComputerPlayer = nullptr;
    virtual void UnitGoalDone(EEComplexUnit*);
};
struct EEUnitClass {
    int mCategory, mDomains;
    bool IsTransport() { return mCategory == CLS_NAVAL_TRANSPORT || mCategory == CLS_SPACE_TRANSPORT; }
    int GetCategory() { return mCategory; }
    void ActionChanged(EEComplexUnit*);
    void base(EEComplexUnit*);
    void aoc(EEComplexUnit*);
};
static std::string events;
struct Group { void RemoveUnit(EEComplexUnit*) { events += 'G'; } };
struct Command { int mType; };
struct Goal { void SetStartTime(long) {} int GetKind() { return kGoalLoadTransport; } };
struct Queue { std::vector<int> mGoals; };
struct EEComplexUnit {
    EEPlayer* mPlayer;
    EEUnitClass* mUnitClass;
    Command* mCommand;
    bool mIsDetachedFromAI;
    std::vector<Queue> mGoalQueues{1};
    Group group;
    Goal* mGoalState = nullptr;
    int mInitialContactHeading = 0;
    void* mContainer = nullptr;
    int GetCommandType() { return mCommand ? mCommand->mType : 0; }
    void StartAction(int type) { assert(type == kActionIdle); mCommand->mType = type; events += 'S'; }
    void ReleaseHealEffect() { events += 'R'; }
    EEUnitClass* GetUnitClass() { return mUnitClass; }
    EEUnitClass* GetClass() { return mUnitClass; }
    bool GetIsDetachedFromAI() { return mIsDetachedFromAI; }
    Group* GetActiveGroup() { return &group; }
    bool IsRepairable() { return true; }
    int GetNumCargoUnits() { return 0; }
    Goal* GetGoalState() { return mGoalState; }
    void ClearGoalQueue(int) { events += 'Q'; mGoalQueues[0].mGoals.clear(); }
    void ClearGoals(int) { events += 'C'; }
    auto& GetQueueGoals(int i) { return mGoalQueues[i].mGoals; }
    void DropPath() { events += 'P'; }
    void UpdateWaterState(bool) { events += 'W'; }
};
struct Paths { void CancelPaths(EEComplexUnit*, bool) { events += 'X'; } } gPathManager;
struct EEComputerPlayer : EEPlayer {
    EEComputerPlayer() { mComputerPlayer = this; }
    EEComputerPlayer* GetCombatManager() { return this; }
    EEComputerPlayer* GetCivilizationManager() { return this; }
    EEComputerPlayer* GetResourceManager() { return this; }
    void UnitAdded(EEComplexUnit* u) { assert(!u->mIsDetachedFromAI); events += 'A'; }
    void AddIdleGatherer(EEComplexUnit*) { events += 'I'; }
    void TransportIdle(EEComplexUnit* u) { assert(u->mIsDetachedFromAI); events += 'T'; }
    void SendToNearestBase(EEComplexUnit*) { events += 'B'; }
    void UnitGoalDone(EEComplexUnit*) override;
};
void EEPlayer::UnitGoalDone(EEComplexUnit* u) { assert(u->mIsDetachedFromAI); events += 'H'; }
#include "done.inc"
void EEUnitClass::base(EEComplexUnit* inUnit) {
#include "base.inc"
}
void EEUnitClass::aoc(EEComplexUnit* inUnit) {
#include "aoc.inc"
}
static bool gWorldClearing;
static struct { long mGameTime = 5; } physics, *gPhysics = &physics;
#include "native.inc"
static bool expansion, enabled = true, landing, vanilla;
static FILE* g_log;
static void nextAction(EEUnitClass* cls, EEComplexUnit* u)
{
    assert(cls == u->mUnitClass);
    events += 'N';
    if (!u->mCommand || u->mCommand->mType != kActionIdle) {
        assert(u->mIsDetachedFromAI);
        return;
    }
    if (expansion) cls->aoc(u);
    else cls->base(u);
}
decltype(sNext_action_changed) sNext_action_changed = nextAction;

#define internal static
#define EE_MOD_NATIVE
#define CARRIERS(i) (enabled && (i) == 1)
static int player_get_index(ee_player*) { return 1; }
static bool is_vanilla(ee_player*) { return vanilla; }
static bool landing_has_unit(ee_player*, ee_unit*) { return landing; }
static bool unit_get_ai_held(ee_unit* u) { return layer::obj<EEComplexUnit>(u)->mIsDetachedFromAI; }
static ee_player* unit_get_owner(ee_unit* u) { return layer::as<ee_player*>(layer::obj<EEComplexUnit>(u)->mPlayer); }
static ee_unit_type* unit_get_type_data(ee_unit* u) { return layer::as<ee_unit_type*>(layer::obj<EEComplexUnit>(u)->mUnitClass); }
static int unit_type_get_class_id(ee_unit_type* t) { return layer::obj<EEUnitClass>(t)->mCategory; }
static int unit_type_get_id(ee_unit_type*) { return 0; }
static bool is_transport(int) { return false; }
static bool is_fishing_boat(int) { return false; }
static int unit_type_get_attack(ee_unit_type*) { return 1; }
#include "kind.inc"
#include "policy.inc"

// Drive the retail wrapper at the virtual call itself as an independent reference
// for the wider native guard. Compare observable manager actions and final ownership.
static void unit_set_ai_held(ee_unit* u, int held) { layer::obj<EEComplexUnit>(u)->mIsDetachedFromAI = held; }
static void ee_computer_player_goal_done(ee_player* p, ee_unit* u)
{
    layer::obj<EEComputerPlayer>(p)->EEComputerPlayer::UnitGoalDone(layer::obj<EEComplexUnit>(u));
}
#define __thiscall
#include "retail.inc"
struct RetailPlayer : EEComputerPlayer {
    void UnitGoalDone(EEComplexUnit* u) override
    {
        hook_cp_goal_done(layer::as<ee_player*>(this), layer::as<ee_unit*>(u));
    }
};

static EEComputerPlayer cp;
static Command idle{kActionIdle}, moving{1};
static EEPlayer human;
static void run(int category, int goals, bool finalHeld, const char* expected, bool held = true,
                Command* command = &idle, EEPlayer* owner = &cp, Goal* current = nullptr)
{
    EEUnitClass cls{category, expansion ? 2 : 1};
    EEComplexUnit u{owner, &cls, command, held};
    u.mGoalQueues[0].mGoals.resize(goals);
    u.mGoalState = current;
    if (owner == &cp && sKeepCarrier && u.GetCommandType() != kActionPrepareToMove) {
        RetailPlayer retail;
        auto reference = u;
        reference.mPlayer = &retail;
        events.clear();
        nextAction(&cls, &reference);
        assert(events == expected && reference.mIsDetachedFromAI == finalHeld);
    }
    events.clear();
    cls.ActionChanged(&u);
    assert(events == expected && u.mIsDetachedFromAI == finalHeld);
}

int main()
{
    run(CLS_NAVAL_BUILDING, 1, false, "NPWAGCX"); // no installation
    carriers_install();
    assert(!patch_carrier_idle(nullptr) && patch_carrier_idle(ca_keep_held));
    assert(!patch_carrier_idle([](ee_player*, ee_unit*) { return 0; }));
    assert(patch_move_goal([]() { assert(false); }));
    for (bool aoc : {false, true}) {
        expansion = aoc;
        int ship = aoc ? CLS_SPACE_BUILDING : CLS_NAVAL_BUILDING;
        Command orphan{kActionPrepareToMove};
        run(ship, 1, true, "RSNPWGCX", true, &orphan);
        assert(orphan.mType == kActionIdle);
        run(ship, 0, true, "NPWGCX");
        run(ship, 1, true, "NPWGCX");
        run(ship, 2, true, "NPWCX");
        run(ship, 1, false, "NPWGCX", false);
        run(ship, 1, true, "N", true, &moving);
        run(ship, 1, true, "N", true, nullptr);
        run(ship, 1, true, "NPWHCX", true, &idle, &human);
        enabled = false;
        run(ship, 1, false, "NPWAGCX");
        enabled = true;
        vanilla = true;
        run(ship, 1, false, "NPWAGCX");
        vanilla = false;
        landing = true;
        run(ship, 1, false, "NPWAGCX");
        landing = false;
        run(CLS_NAVAL, 1, false, "NPWAGCX");
        run(CLS_NAVAL_CITIZEN, 1, false, "NPWAIGCX");
        Goal load;
        run(aoc ? CLS_SPACE_TRANSPORT : CLS_NAVAL_TRANSPORT, 1, false, "NPWTBQAGC", true, &idle, &cp, &load);
    }
    puts("PASS carrier arrival, base and expansion completion, queued orders, transport, citizen and group handling");
}
