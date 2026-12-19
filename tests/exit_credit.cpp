// Exercise the host's actual exit question, guards, credit branch, defaults and native overrides.
#include <cassert>
#include <cstdio>
#include <string>
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" {
void install();
int recorded(int killer, int victim, int series);
extern int g_victory_off, claim, vassals, defeated, resignations;
}

static std::string events;
static int exits, warnings;
static void EEExitGame() { ++exits; }
struct EEUnit;
namespace stock {
struct EEPlayer {
    struct {
        int totals[4]{};
        void Reset(long series, int n) { assert(n == 1); ++totals[series]; events += 'S'; }
    } mSavedGroups;
    void CreditKill(EEUnit*, long);
};
#include "stock.inc"
}

struct EEPlayer : stock::EEPlayer {
    int mPlayerID;
    void CreditKill(EEUnit*, long);
};
static EEPlayer players[4];
static struct { EEPlayer* mPlayers[4]; } gWorld;
enum { kUnitCategoryBuilding, kUnitCategoryBuilding19, kUnitCategoryGate, kUnitCategoryMiningBuilding, soldier };
struct UnitClass { long mCategory; };
struct EEUnit {
    EEPlayer* mPlayer;
    UnitClass* mUnitClass;
    char name;
    void Kill(bool a, bool b, bool c) { assert(a && !b && !c); events += name; }
    void lethalHit(int inPlayerNumber, bool complex = true) {
        EEUnit* theComplex = complex ? this : nullptr;
#include "hit.inc"
    }
};

struct Session { bool server, blocked; bool IsServer() { return server; } };
struct NESynchronousServer : Session { bool IsMigrating() { return blocked; } } server;
struct NESynchronousClient : Session { bool IsPlaybackRecordingSession() { return blocked; } } client;
static Session* gCommunications = &client;
enum { kErrorOK, IDS_DO_YOU_WISH_TO_QUIT, IDS_YOU_CANNOT_EXIT_GAME_WHILE };
using UWideString = int;
static struct { void GetString(int id, int& out) { out = id; } } resources, *gResource = &resources;
struct UIForm;
struct EEUIManager {
    using Callback = void (*)(UIForm*);
    Callback accepted, declined;
    void DisplayQuestion(int question, unsigned long, UIForm* form, Callback yes, Callback no) {
        assert(question == IDS_DO_YOU_WISH_TO_QUIT && !form && yes && !no);
        accepted = yes;
        declined = no;
    }
    void DisplayMessage(int id, bool, void*, int, bool) {
        assert(id == IDS_YOU_CANNOT_EXIT_GAME_WHILE);
        ++warnings;
    }
} manager, *gUIManager = &manager;
struct UIForm { EEUIManager* GetManager() { return &manager; } };
struct UIEntity;
struct EEUIEMGOEExitGame { long ProcessEvent(UIForm*, UIEntity*); };
#include "overrides.inc"
#include "menu.inc"

static void credit(EEPlayer* player, EEUnit* unit, long series)
{
    player->stock::EEPlayer::CreditKill(unit, series);
}
decltype(sNext_kill_credit) sNext_kill_credit = credit;
decltype(sNext_exit_confirm) sNext_exit_confirm = stock::EEExitAfterConfirmation;

static void answer(bool yes)
{
    UIForm form;
    manager.accepted = nullptr;
    assert(EEUIEMGOEExitGame().ProcessEvent(&form, nullptr) == kErrorOK && manager.accepted);
    if (auto callback = yes ? manager.accepted : manager.declined) callback(&form);
}

extern "C" ee_player* unit_get_owner(ee_unit* unit)
{
    return layer::as<ee_player*>(layer::obj<EEUnit>(unit)->mPlayer);
}
extern "C" int pidx(void* player) { return layer::obj<EEPlayer>(player)->mPlayerID; }

static UnitClass gate{kUnitCategoryGate}, army{soldier};
static EEUnit outer{players + 2, &army, 'A'}, inner{players + 1, &gate, 'B'};
extern "C" void fleet_kill(int killer, ee_unit* unit, int series)
{
    EEUnit* dead = layer::obj<EEUnit>(unit);
    assert(recorded(killer, dead->mPlayer->mPlayerID, series) == 1);
    if (dead == &outer) {
        assert(killer == 1 && series == 3);
        events += 'a';
        inner.lethalHit(3);
    } else {
        assert(dead == &inner && killer == 3 && series == 2);
        events += 'b';
    }
}
extern "C" void rt_death(ee_unit* unit, int killer)
{
    assert(layer::obj<EEUnit>(unit) == (killer == 1 ? &outer : &inner));
    events += killer == 1 ? 'x' : 'y';
}

int main()
{
    for (int i = 0; i < 4; ++i) {
        players[i].mPlayerID = i;
        gWorld.mPlayers[i] = players + i;
    }
    assert(!patch_exit_confirm(nullptr) && !patch_kill_stat(nullptr));
    answer(true);
    EEUnit first{players + 2, &army, 'F'};
    first.lethalHit(3);
    assert(exits == 1 && !resignations && events == "SF" && !recorded(3, 2, 3));
    assert(players[3].mSavedGroups.totals[3] == 1);

    install();
    install();  // same observers do not stack
    assert(!patch_exit_confirm(EEExitGame));
    assert(!patch_kill_stat([](ee_player*, ee_unit*, int, int) {}));
    answer(true);
    assert(exits == 2 && !resignations);
    vassals = 1;
    answer(false);
    assert(exits == 2 && !resignations && !warnings);
    client.blocked = true;
    answer(true);
    gCommunications = &server;
    server.server = server.blocked = true;
    answer(true);
    assert(warnings == 2 && exits == 2 && !resignations);
    server.blocked = false;
    answer(true);
    assert(resignations == 1 && exits == 2);
    g_victory_off = 1;
    answer(true);
    assert(resignations == 1 && exits == 3);
    claim = 1;
    answer(true);
    defeated = 1;
    answer(true);
    assert(resignations == 2 && exits == 4 && warnings == 2);

    events.clear();
    EEUnit neutral{players, &army, 'N'};
    neutral.lethalHit(1);
    first.lethalHit(2);
    first.lethalHit(1, false);
    assert(events == "NFF");
    events.clear();
    outer.lethalHit(1);
    // Observer starts (a,b), observer ends (y,x), stock writes (S), actual deaths (B,A).
    assert(events == "abySBxSA");
    assert(players[1].mSavedGroups.totals[3] == 1 && players[3].mSavedGroups.totals[2] == 1);
    assert(recorded(1, 2, 3) == 1 && recorded(3, 1, 2) == 1);
    puts("PASS confirmed exit, cancellation, session guards, resignation, credit attribution and nested order");
}
