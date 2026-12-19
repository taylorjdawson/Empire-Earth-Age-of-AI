// Age of AI on OpenEE64: the names of his game/api/setup.c (and gen/setup.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/UWideString.h"
#include "ee/EESMDialogMessage.h"
#include "lle/FSFile.h"
#include <vector>
#include "ee/EEAreaUtilities.h"
#include "ee/EEScenarioManager.h"
#include "ee/EESMCondition.h"
#include <algorithm>
#include <mbstring.h>
#include <stdlib.h>
#include "ee/EESMEffect.h"
#include "ee/EESMObject.h"
#include "ee/EESMArea.h"
#include "ee/EESMTrigger.h"
#include "ee/EEDeleteVectorContents.h"
#include "lle/UResourceFile.h"
#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEPhysics.h"
#include "ee/EEAIRandom.h"
#include "ee/EEDebugTrace.h"
#include "lle/SESoundManager.h"
#include "lle/FSFileSpec.h"
#include "GEWindow.h"
#include "ee/EECameraControl.h"
#include "ee/EEGraphics.h"
#include "ee/EEMouse.h"
#include "ee/EEUserInterface.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEBitmap.h"
#include "lle/GEVertexArray.h"
#include "lle/GERhombus.h"
#include "lle/ISEntity.h"
#include "lle/UIEntity.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GERasterizer.h"
#include "lle/UIManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEGameSound.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EECommunications.h"
#include "lle/TSScheduler.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEGameVariant.h"
#include "ee/EERandomMapGenerators.h"
#include "ee/EEGameOptions.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEModSaveLayout.h"
#include "ee/EEGameOptions.h"
#include "ee/EEStringIDs.h"
#include <string>
#include <list>
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/TMPoll.h"
#include "lle/TSCriticalSection.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/ISMouse.h"
#include "lle/UIButton.h"
#include "lle/GELine.h"
#include "lle/UITextLabel.h"
#include "lle/UIListBox.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UILBString.h"
#include "lle/UIFormManager.h"
#include "lle/UIEditBox.h"
#include "lle/UICheckBox.h"
#include "lle/UIRadioButton.h"
#include "lle/FSPath.h"
#include "lle/UIScrollBar.h"
#include "lle/UIFileListBox.h"
#include "lle/UIComboBox.h"
#include "lle/UIBlinkingButton.h"
#include "lle/UIBitmap.h"
#include "lle/NESynchronousServer.h"
#include "lle/FSRestorable.h"
#include "ee/EEAction.h"
#include "ee/EEARemovePlayer.h"
#include "ee/EEMessage.h"
#include "ee/EEServer.h"
#include "ee/EEWonNet.h"
#include "ee/EEGamePreferences.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEPSaveGameHeader.h"
#include "ee/EEUICPing.h"
#include "ee/EEUIELobbyEvents.h"
#include "ee/EEUIEPostGameSummaryEvents.h"
#include "ee/EEStartingResources.h"
#include "ee/EETechTreeTechID.h"
#include "ee/EEModOverride.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EEGameOptions::GetMapDimensions
// EEGameOptions::GetMapDimensions: his patch_map_dims
extern "C" { typedef void (*map_dims_hook)(ee_setup *, int *, int *); }
static map_dims_hook sHook_map_dims;
// his installer counts the game's three calls of the function: the one override stands for all of them
extern "C" int patch_map_dims(map_dims_hook h, int *of) { sHook_map_dims = h; if (of != NULL) *of += 3; return 3; }
extern "C" void (*sNext_map_dims)(EEGameOptions*, long&, long&) __asm__(EE_MOD_DECORATED("?GetMapDimensions@EEGameOptions@@QEAAXAEAJ0@Z$next", "_ZN13EEGameOptions16GetMapDimensionsERlS0_$next"));
void EEGameOptions::GetMapDimensions(long& outWidth, long& outHeight)
{
    if (sHook_map_dims == NULL) {
        sNext_map_dims(this, outWidth, outHeight);
        return;
    }
    // his sides are ints, ours longs (8 bytes on Linux and macOS): through values, never the same storage
    int theWidth = 0;
    int theHeight = 0;
    sHook_map_dims(layer::as<ee_setup *>(this), &theWidth, &theHeight);
    outWidth = theWidth;
    outHeight = theHeight;
}
extern "C" void setup_map_dims(ee_setup *setup, int *w, int *h)
{
    long theWidth = 0;
    long theHeight = 0;
    sNext_map_dims(layer::obj<EEGameOptions>(setup), theWidth, theHeight);
    *w = static_cast<int>(theWidth);
    *h = static_cast<int>(theHeight);
}

// over: LobbyUpdateForm
// LobbyUpdateForm: his patch_setup_screen_refresh
extern "C" { typedef void (*setup_screen_refresh_hook)(void); }
static setup_screen_refresh_hook sHook_setup_screen_refresh;
// his installer counts the game's two calls of the function (LobbyRefresh's and the lobby message's): the one override stands for both
extern "C" int patch_setup_screen_refresh(setup_screen_refresh_hook h, int *of) { sHook_setup_screen_refresh = h; if (of != NULL) *of += 2; return 2; }
extern "C" void (*sNext_setup_screen_refresh)() __asm__(EE_MOD_DECORATED("?LobbyUpdateForm@@YAXXZ$next", "_Z15LobbyUpdateFormv$next"));
void LobbyUpdateForm()
{
    if (sHook_setup_screen_refresh == NULL) {
        sNext_setup_screen_refresh();
        return;
    }
    sHook_setup_screen_refresh();
}
extern "C" void setup_screen_refresh(void) { sNext_setup_screen_refresh(); }

extern "C" ee_setup *setup_lobby_at(void)
{
    return layer::as<ee_setup *>(&gGameOptions);
}

extern "C" int setup_map_scale_text(void)
{
    return IDS_MAP_SIZE_FIRST;
}

extern "C" unsigned setup_map_scales(void)
{
    // Tiny .. Gigantic: the count our options copy and lobby list are written for
    return IDS_GIGANTIC - IDS_MAP_SIZE_FIRST + 1;
}

extern "C" int setup_reveal_map(const ee_setup *setup)
{
    return layer::obj<EEGameOptions>(setup)->mRevealMap ? 1 : 0;
}

extern "C" ee_setup_slot *setup_slot_at(const ee_setup *setup, int i)
{
    return layer::as<ee_setup_slot *>(&layer::obj<EEGameOptions>(setup)->mPlayers[i]);
}

extern "C" void setup_set_unknown_3fc(ee_setup *setup, int v)
{
    layer::obj<EEGameOptions>(setup)->mCampaignChecksum = static_cast<uint32_t>(v);
}

extern "C" void setup_set_flag(ee_setup *setup, int i, uint8_t v)
{
    auto *options = layer::obj<EEGameOptions>(setup);
    switch (i) {
    case 0: options->mVictory = v != 0; break;
    case 1: options->mLockTeams = v != 0; break;
    case 2: options->mLockSpeed = v != 0; break;
    case 3: options->mRevealMap = v != 0; break;
    }
}

extern "C" void setup_slot_set_unknown_4(ee_setup_slot *slot, int v)
{
    layer::obj<EEGameOptionsPlayer>(slot)->mLoadedType = v;
}

extern "C" void setup_slot_set_unknown_1c(ee_setup_slot *slot, int v)
{
    // The map rewrite clears the ping. Preserve the bit pattern of the retail store.
    auto& ping = layer::obj<EEGameOptionsPlayer>(slot)->mPing;
    static_assert(sizeof ping == sizeof v);
    memcpy(&ping, &v, sizeof ping);
}

extern "C" void setup_slot_set_unknown_30(ee_setup_slot *slot, int v)
{
    layer::obj<EEGameOptionsPlayer>(slot)->mTransferID = static_cast<uint32_t>(v);
}

// The retail word ends in padding. Never read it or overwrite a neighbour.
extern "C" uint32_t setup_slot_get_flags(const ee_setup_slot *slot)
{
    const auto *p = layer::obj<EEGameOptionsPlayer>(slot);
    return unsigned(p->mIsLocal) | (unsigned(p->mIsReady) << 8) | (unsigned(p->mB36) << 16);
}

extern "C" void setup_slot_set_flags(ee_setup_slot *slot, uint32_t v)
{
    auto *p = layer::obj<EEGameOptionsPlayer>(slot);
    p->mIsLocal = (v & 0xffu) != 0;
    p->mIsReady = (v & 0xff00u) != 0;
    p->mB36 = (v & 0xff0000u) != 0;
}

extern "C" ee_setup *setup_lobby_source_at(void)
{
    // The join action copies GetLastGameOptions() from these same settings.
    return layer::as<ee_setup *>(&gGamePreferences.GetSettings().mGameOptions);
}

extern "C" uint32_t server_get_seated(const ee_server *server)
{
    return server ? static_cast<uint32_t>(layer::obj<EEServer>(server)->mSendToSlots.size()) : 0;
}

#include "ee/EEAJoinOrHostAGame.h"
#include "ee/EEAUserPauseGame.h"

extern "C" ee_join_action *join_action_new(int mode, const char *player, const char *game)
{
    return layer::as<ee_join_action *>(new EEAJoinOrHostAGame(mode, UWideString(player), UWideString(game)));
}

// Retain the UI action queue and its reference counting. The native vtable
// has a different destructor layout and cannot be copied by the C harness.
class LobbyStep final : public EEAction {
public:
    explicit LobbyStep(void (*step)(void *)) : mStep(step) {}
    void Virtual4() override { mStep(this); }
    void Virtual8() override {}
private:
    void (*mStep)(void *);
};

extern "C" void *native_lobby_step(void (*step)(void *))
{
    return new LobbyStep(step);
}

extern "C" int native_pause_toggle(void)
{
    if (!gCommunications || !gUserInterface || !gCommunications->GetNumberOfCTsProcessedInPhysics()
        || !gCommunications->IsServer())
        return 0;
    auto *action = new EEAUserPauseGame;
    gUserInterface->PostAction(action);
    action->Dereference();
    return 1;
}

#if defined(__APPLE__)
extern "C" int native_lobby_start(void)
{
    // The formless test only knows how to start a random map. Preserve
    // the stock handler's checks, lock, seed, network message and settings.
    if (!gCommunications || !gCommunications->IsServer() || gGameOptions.mLoadType != 0)
        return -1;
    EEUIELEStart start;
    // ProcessEvent also returns kErrorOK when the lobby rejects a start.
    // A rejected attempt must let the next poll retry after the delay.
    auto *server = static_cast<EEServer *>(gCommunications);
    if (!server->mLoadState)
        start.ProcessEvent(nullptr, nullptr);
    return server->mLoadState ? 0 : -1;
}

// over: EEUIManager::DisplayMessage
static void (*sDialogObserver)(const void *);
extern "C" int native_observe_dialog(void (*observe)(const void *))
{
    sDialogObserver = observe;
    return observe != nullptr;
}
extern "C" void (*sNext_test_dialog)(EEUIManager*, const UWideString&, unsigned long, UIForm*,
                                     EEUIFErrorCallback, bool) __asm__(EE_MOD_DECORATED("", AGE_NEXT_test_dialog));

void EEUIManager::DisplayMessage(const UWideString& text, unsigned long alignment, UIForm* form,
                                 EEUIFErrorCallback callback, bool flag)
{
    if (sDialogObserver)
        sDialogObserver(&text);
    sNext_test_dialog(this, text, alignment, form, callback, flag);
}
#endif
