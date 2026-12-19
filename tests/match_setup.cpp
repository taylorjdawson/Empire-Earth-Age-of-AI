// Use the actual option fields with inert strings and no files, network or UI.
#include <cassert>
#include <cstdio>
#include <cstring>
#include "ee/EEModOverride.h"
#include "api/layer.h"
struct UWideString { unsigned long value = 0; };
#include "ee/EEGameOptions.h"
EEGameOptionsPlayer::EEGameOptionsPlayer() = default;
EEGameOptions::EEGameOptions() = default;
EEGameOptions::~EEGameOptions() = default;
EEGameOptions options;
EEGameOptions& gGameOptions = options;
struct EEAction {
    virtual ~EEAction() = default;
    virtual void Virtual4() = 0;
    virtual void Virtual8() = 0;
    void Dereference() { delete this; }
};
struct EEAUserPauseGame : EEAction {
    void Virtual4() override {}
    void Virtual8() override {}
};
struct TestServer {
    bool host = false, accept = false, mLoadState = false;
    int ticks = 0, posted = 0, starts = 0;
    bool IsServer() { return host; }
    unsigned long GetNumberOfCTsProcessedInPhysics() { return ticks; }
    void PostAction(EEAction*) { ++posted; }
} server, *gCommunications = &server, *gUserInterface = &server;
using EEServer = TestServer;
struct EEUIELEStart {
    long ProcessEvent(void *form, void *entity) {
        assert(!form && !entity);
        ++server.starts;
        server.mLoadState = server.accept;
        return 0;
    }
};
using EEUIFErrorCallback = void (*)(void *);
struct UIForm {};
struct EEUIManager {
    void DisplayMessage(const UWideString&, unsigned long, UIForm*, EEUIFErrorCallback, bool);
};
struct EEWorld {
    long mPlayerPopulationLimit = 0;
    unsigned long total = 0, count = 0;
    void SetNumPlayers(unsigned long n) { count = n; }
    void SetPopulationLimit(unsigned long n) { total = n; }
    void UpdatePlayerPopulationLimit(bool all) { assert(!all); mPlayerPopulationLimit = total / count; }
    long CheckGameOver();
};
struct GEColor { GEColor(float, float, float) {} };
struct EEPlayer {
    void SetColor(const GEColor&) {}
    void EpochReached(long) {}
    void SetDiplomaticStance(EEPlayer*, long, void*) {}
};
struct EEComputerPlayer : EEPlayer {
    long mExtraResources = 31;
    void RefreshResourceCenters() {}
};
bool gLoadingSavedGame;
#include "setup.inc"
decltype(sNext_victory_check) sNext_victory_check;
decltype(sNext_test_dialog) sNext_test_dialog;
#define internal static
#define __thiscall
static ee_setup *setup_lobby_at() { return layer::as<ee_setup *>(&options); }
struct { int seat; } g_net;
#include "seats.inc"
int g_ho_human, objects, checked, dialogs;
ee_player *game_player(int) { static EEPlayer player; return layer::as<ee_player *>(&player); }
int player_get_objects(ee_player*) { return objects; }
void player_set_objects(ee_player*, int n) { objects = n; }
#include "handover.inc"

int main()
{
    auto *setup = setup_lobby_at();
    setup_set_speed(setup, 1);
    setup_set_start_epoch(setup, 3);
    setup_set_end_epoch(setup, 14);
    setup_set_variant(setup, 2);
    setup_set_resources(setup, 4);
    setup_set_unit_limit(setup, 1200);
    setup_set_difficulty(setup, 2);
    setup_set_wonders(setup, 3);
    setup_set_unknown_3fc(setup, 0);
    assert(options.GetGameSpeed() == 1 && options.GetEpochStart() == 3 && options.GetEpochEnd() == 14);
    assert(options.GetVariant() == 2 && options.GetResources() == 4 && options.GetUnitLimit() == 1200);
    assert(options.GetWondersForVictory() == 3 && options.GetDifficulty() == 2 && !options.mCampaignChecksum);
    for (unsigned mask = 0; mask < 16; ++mask) {
        for (int i = 0; i < 4; ++i) setup_set_flag(setup, i, mask & (1 << i));
        assert((options.mVictory | options.mLockTeams << 1 | options.mLockSpeed << 2 | options.mRevealMap << 3) == mask);
    }
    for (int i = 0; i < 16; ++i) {
        auto *slot = setup_slot_at(setup, i);
        setup_slot_set_index(slot, i);
        setup_slot_set_unknown_4(slot, 3);
        setup_slot_set_unknown_1c(slot, 0);
        setup_slot_set_unknown_30(slot, 0);
        setup_slot_set_citizens(slot, i + 1);
        setup_slot_set_flags(slot, i % 2 ? 0x75010100 : 0x77010000);
    }
    for (g_net.seat = 0; g_net.seat < 16; ++g_net.seat) {
        mp_local_seat();
        for (int i = 0; i < 16; ++i) {
            const auto& p = options.GetPlayer(i);
            assert(p.mIsLocal == (i == g_net.seat) && p.mIsReady == i % 2 && p.mB36);
            assert(p.mSlot == i && p.mStartingCitizens == i + 1 && p.mLoadedType == 3 && !p.mTransferID && !p.mPing);
        }
    }
    int steps = 0;
    static int *counter = &steps;
    auto *step = static_cast<EEAction*>(native_lobby_step([](void*) { ++*counter; }));
    step->Virtual8();
    step->Virtual4();
    step->Dereference();
    assert(steps == 1);
    assert(!native_pause_toggle() && native_lobby_start() != 0);
    server.host = true;
    options.mLoadType = 2;
    assert(!native_pause_toggle() && native_lobby_start() != 0);
    options.mLoadType = 0;
    server.ticks = 1;
    assert(native_pause_toggle() && server.posted == 1 && native_lobby_start() != 0 && server.starts == 1);
    server.accept = true;
    assert(!native_lobby_start() && !native_lobby_start() && server.starts == 2);
    EEWorld world;
    auto *w = layer::as<ee_world *>(&world);
    world_set_player_count(w, 4);
    world_change_pop_total(w, 1200);
    world_recount(w, 0);
    assert(world_get_pop_each(w) == 300);
    EEComputerPlayer ai;
    player_set_extra_gold_iron(layer::as<ee_player *>(&ai), 0);
    assert(ai.mExtraResources == 0);
    sNext_victory_check = [](EEWorld*) -> long { ++checked; return objects; };
    assert(!world.CheckGameOver());
    assert(patch_victory_check(hook_victory_check));
    assert(!world.CheckGameOver());
    g_ho_human = 1;
    assert(world.CheckGameOver() == 1 && !objects);
    objects = 12;
    assert(world.CheckGameOver() == 12 && objects == 12 && checked == 4);
    EEUIManager manager;
    static UIForm form;
    static UWideString message;
    sNext_test_dialog = [](EEUIManager*, const UWideString& text, unsigned long align, UIForm *f,
                           EEUIFErrorCallback cb, bool flag) {
        assert(&text == &message && f == &form && align == (1UL << 35) && flag && !cb);
        ++dialogs;
    };
    native_observe_dialog([](const void *text) { assert(text == &message); ++dialogs; });
    manager.DisplayMessage(message, 1UL << 35, &form, nullptr, true);
    assert(dialogs == 2);
    puts("PASS native seat flags, setup, queue, dialog, population and handover");
}
