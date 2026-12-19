// Real C hook, C++ overrides and both editions' common switch cases over synthetic units.
#include <cassert>
#include <vector>
#include <climits>
#include "ee/EEModOverride.h"
#include "api/layer.h"
#include "actions.inc"

struct ee_player { int index; bool computer, vanilla, stock; ee_player* mComputerPlayer = nullptr; } owner;
struct EEUnitGoal {
    long mPathAttempts = 0, started = -1;
    long GetMaxPathAttempts() { return 1; }
    void SetStartTime(long time) { started = time; }
} replacement;
struct EEComplexUnit;
struct EEUnitClass {
    virtual void ActionChanged(EEComplexUnit*);
    void PathToGoal(EEComplexUnit*) { ++paths; }
    void dispatch(EEComplexUnit*);
    unsigned paths = 0, idle = 0, other = 0;
    bool replace = false;
} type;
struct EEComplexUnit {
    EEUnitClass* mUnitClass = &type;
    EEUnitGoal* mGoalState = nullptr;
    long action = kActionPostCalamityFlee, argument = -1;
    unsigned forwarded = 0, starts = 0, releases = 0;
    ee_player* player = &owner;
    ee_player* mPlayer = &owner;
    bool mIsDetachedFromAI = false;
    struct Queue { std::vector<int> mGoals; };
    std::vector<Queue> mGoalQueues;
    void StartAction(long id) { action = id; ++starts; }
    unsigned long GetCommandType() const { return action; }
    EEUnitClass* GetUnitClass() const { return mUnitClass; }
    void FleeAfterCalamity(long);
    void ReleaseHealEffect() { ++releases; }
};
static bool gWorldClearing;
static struct { long mGameTime = 555; } physics, *gPhysics = &physics;

#include "combat.inc"

void EEUnitClass::dispatch(EEComplexUnit* inUnit) {
    inUnit->ReleaseHealEffect();
    switch (inUnit->GetCommandType()) {
#include "cases.inc"
    case kActionIdle:
        ++idle;
        if (replace) inUnit->mGoalState = &replacement;
        break;
    default: ++other;
    }
}
static void originalCast(EEComplexUnit* unit, long flag) {
    ++unit->forwarded;
    unit->argument = flag;
}
static void originalAction(EEUnitClass* cls, EEComplexUnit* unit) { cls->dispatch(unit); }
decltype(sNext_cast_done) sNext_cast_done = originalCast;
decltype(sNext_action_changed) sNext_action_changed = originalAction;

extern "C" void install_cast();
extern "C" unsigned casts(int);
extern "C" ee_player* unit_get_owner(const ee_unit* unit) { return layer::obj<EEComplexUnit>(unit)->player; }
extern "C" int player_get_index(const ee_player* p) { return p->index; }
extern "C" ee_player* player_get_computer(const ee_player* p) { return p->computer ? &owner : nullptr; }
extern "C" int is_vanilla(ee_player* p) { return p->vanilla; }
extern "C" int GAME_AI(int i) { assert(i == owner.index); return owner.stock; }
static void token() { assert(false); }
static void otherToken() { assert(false); }

int main() {
    EEUnitGoal goal;
    EEComplexUnit caster;
    caster.mGoalState = &goal;
    owner = {2, true, false, false};
    type.ActionChanged(&caster);
    assert(caster.forwarded == 1 && !caster.starts);
    assert(!patch_cast_done(nullptr) && !patch_move_goal(nullptr));
    install_cast();
    assert(patch_move_goal(token) && patch_move_goal(token) && !patch_move_goal(otherToken));
    assert(!unit_after_cast(nullptr) && unit_after_cast(layer::as<ee_unit*>(&caster)));
    caster.FleeAfterCalamity(LONG_MAX);
    assert(caster.forwarded == 2 && caster.argument == LONG_MAX);
    type.ActionChanged(&caster);
    assert(casts(2) == 1 && caster.forwarded == 2 && caster.starts == 1 && type.idle == 1);
    assert(caster.mGoalState == &goal && !unit_after_cast(layer::as<ee_unit*>(&caster)));
    caster.action = kActionHealUnit;
    caster.FleeAfterCalamity(0);
    assert(caster.forwarded == 3 && caster.action == kActionHealUnit);
    ee_player passthrough[] = {{1, false}, {1, true, true}, {1, true, false, true}, {0, true}, {16, true}};
    for (auto p : passthrough) {
        owner = p;
        EEComplexUnit u;
        type.ActionChanged(&u);
        assert(u.forwarded == 1 && u.argument == 0 && !u.starts);
    }
    EEComplexUnit move;
    move.action = kActionPrepareToMove;
    move.mGoalState = &goal;
    type.ActionChanged(&move);
    assert(type.paths == 1 && !move.starts);
    goal.mPathAttempts = 2;
    type.ActionChanged(&move);
    assert(move.starts == 1 && move.action == kActionIdle && type.idle == 2);
    for (bool clearing : {false, true}) {
        gWorldClearing = clearing;
        replacement.started = -1;
        type.replace = true;
        EEComplexUnit empty;
        empty.action = kActionPrepareToMove;
        type.ActionChanged(&empty);
        assert(empty.releases == 2 && empty.starts == 1 && empty.action == kActionIdle);
        assert(type.paths == 1 && replacement.started == (clearing ? -1 : physics.mGameTime));
    }
}
