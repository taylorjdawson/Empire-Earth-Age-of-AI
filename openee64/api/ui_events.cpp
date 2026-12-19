// Age of AI on OpenEE64: the names of his game/api/ui_events.c (and gen/ui_events.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <mbstring.h>
#include <algorithm>
#include <list>
#include "lle/LowLevelEngine.h"
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
#include "lle/FSFileSpec.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/TMPoll.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/SESample.h"
#include "lle/SESMInstanceNode.h"
#include "lle/SESoundManager.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIButton.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/GELine.h"
#include "lle/UITextLabel.h"
#include "lle/UIEditBox.h"
#include "lle/UIListBox.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UILBString.h"
#include "lle/UIComboBox.h"
#include "lle/UIFileComboBox.h"
#include "lle/UIFormManager.h"
#include "lle/UResourceFile.h"
#include "ee/EmpireEarth.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUIManager.h"
#include "ee/EEWonNet.h"
#include "ee/EEUIEMainGameEvents.h"
#include "ee/EEUIEGameSettingsEvents.h"
#include "ee/EEUIESinglePlayerEvents.h"
#include "ee/EEUIEMainScreenEvents.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGameState.h"
#include "ee/EEModJoin.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEUIEMainScreenEvents.h"
#include <stdlib.h>
#include "lle/UICheckBox.h"
#include "lle/UIBitmap.h"
#include "ee/EECivilization.h"
#include "ee/RTSWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEWorld.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUIEDiplomacyEvents.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModOverride.h"
#include <string>
#include "lle/UIRadioButton.h"
#include "lle/UIScrollBar.h"
#include "lle/UIFileListBox.h"
#include "lle/UIBlinkingButton.h"
#include "lle/NESynchronousServer.h"
#include "lle/FSRestorable.h"
#include "ee/EEAction.h"
#include "ee/EESEACreateRandomMap.h"
#include <new>
#include "ee/EEARemovePlayer.h"
#include "ee/EEServer.h"
#include "ee/EEGamePreferences.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEPSaveGameHeader.h"
#include "ee/EEGameVariant.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EERandomMapGenerators.h"
#include "ee/EEUICPing.h"
#include "ee/EEUIELobbyEvents.h"
#include "ee/EEUIEPostGameSummaryEvents.h"
#include "ee/EEStartingResources.h"
#include "ee/EETechTreeTechID.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" uint32_t eeuiemse_multi_player_execute(eeuiemse_multi_player *eeuiemse_multi_player, ee_ui_form *form, uint32_t arg)
{
    // his 32-bit arg cannot hold our UIEntity pointer; this ProcessEvent never reads it
    (void)arg;
    return layer::as<uint32_t>(layer::obj<EEUIEMSEMultiPlayer>(eeuiemse_multi_player)->EEUIEMSEMultiPlayer::ProcessEvent(layer::as<UIForm *>(form), nullptr));
}

// over: EEUIEDSOpen::ProcessEvent
extern "C" { typedef uint32_t (*diplomacy_open_hook)(eeuieds_open *, ee_ui_form *, uint32_t); }
static diplomacy_open_hook sHook_diplomacy_open;
static thread_local UIEntity* sEntity_diplomacy_open;   // our second argument: a pointer does not fit his uint32_t
extern "C" int patch_diplomacy_open(diplomacy_open_hook h) { sHook_diplomacy_open = h; return 1; }
extern "C" long (*sNext_diplomacy_open)(EEUIEDSOpen*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIEDSOpen@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", "_ZN11EEUIEDSOpen12ProcessEventEP6UIFormP8UIEntity$next"));

// EEUIEDSOpen::ProcessEvent: his patch_diplomacy_open
long EEUIEDSOpen::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sHook_diplomacy_open == NULL)
        return sNext_diplomacy_open(this, inForm, inEntity);
    UIEntity* thePrevious = sEntity_diplomacy_open;
    sEntity_diplomacy_open = inEntity;
    uint32_t theResult = sHook_diplomacy_open(layer::as<eeuieds_open *>(this), layer::as<ee_ui_form *>(inForm), 0);
    sEntity_diplomacy_open = thePrevious;
    return static_cast<long>(static_cast<int32_t>(theResult));
}

// the original his hook calls: his arg is only passed through, the entity is the one of the call his hook runs in
extern "C" uint32_t eeuieds_open_execute(eeuieds_open *o, ee_ui_form *form, uint32_t arg)
{
    (void)arg;
    return static_cast<uint32_t>(sNext_diplomacy_open(layer::obj<EEUIEDSOpen>(o), layer::as<UIForm*>(form), sEntity_diplomacy_open));
}

// over: EEUIELEActivateMultiPlayerClient::ProcessEvent
// EEUIELEActivateMultiPlayerClient::ProcessEvent: his patch_le_activate_client
extern "C" { typedef uint32_t (*le_activate_client_hook)(eeuiele_activate_multi_player_client *, ee_ui_form *, uint32_t); }
static le_activate_client_hook sHook_le_activate_client;
// the entity of the call his hook is running in: his 32-bit arg cannot hold our pointer, so the original takes it from here
static thread_local UIEntity* sEntity_le_activate_client;
extern "C" int patch_le_activate_client(le_activate_client_hook h) { sHook_le_activate_client = h; return 1; }
extern "C" long (*sNext_le_activate_client)(EEUIELEActivateMultiPlayerClient*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIELEActivateMultiPlayerClient@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", "_ZN32EEUIELEActivateMultiPlayerClient12ProcessEventEP6UIFormP8UIEntity$next"));
long EEUIELEActivateMultiPlayerClient::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sHook_le_activate_client == NULL)
        return sNext_le_activate_client(this, inForm, inEntity);
    UIEntity* theOuter = sEntity_le_activate_client;
    sEntity_le_activate_client = inEntity;
    uint32_t theResult = sHook_le_activate_client(layer::as<eeuiele_activate_multi_player_client *>(this), layer::as<ee_ui_form *>(inForm), 0);
    sEntity_le_activate_client = theOuter;
    return static_cast<long>(static_cast<int32_t>(theResult));
}
extern "C" uint32_t eeuiele_activate_multi_player_client_execute(eeuiele_activate_multi_player_client *o, ee_ui_form *form, uint32_t arg)
{
    (void)arg;   // the entity is the one of the call his hook runs in (none outside a hook)
    return static_cast<uint32_t>(sNext_le_activate_client(layer::obj<EEUIELEActivateMultiPlayerClient>(o), layer::as<UIForm *>(form), sEntity_le_activate_client));
}

// over: EEUIELEActivateMultiPlayerServer::ProcessEvent
// EEUIELEActivateMultiPlayerServer::ProcessEvent: his patch_le_activate_host
extern "C" { typedef uint32_t (*le_activate_host_hook)(eeuiele_activate_multi_player_server *, ee_ui_form *, uint32_t); }
static le_activate_host_hook sHook_le_activate_host;
// the entity of the call his hook is running in: his 32-bit arg cannot hold our pointer, so the original takes it from here
static thread_local UIEntity* sEntity_le_activate_host;
extern "C" int patch_le_activate_host(le_activate_host_hook h) { sHook_le_activate_host = h; return 1; }
extern "C" long (*sNext_le_activate_host)(EEUIELEActivateMultiPlayerServer*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIELEActivateMultiPlayerServer@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", "_ZN32EEUIELEActivateMultiPlayerServer12ProcessEventEP6UIFormP8UIEntity$next"));
long EEUIELEActivateMultiPlayerServer::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sHook_le_activate_host == NULL)
        return sNext_le_activate_host(this, inForm, inEntity);
    UIEntity* theOuter = sEntity_le_activate_host;
    sEntity_le_activate_host = inEntity;
    uint32_t theResult = sHook_le_activate_host(layer::as<eeuiele_activate_multi_player_server *>(this), layer::as<ee_ui_form *>(inForm), 0);
    sEntity_le_activate_host = theOuter;
    return static_cast<long>(static_cast<int32_t>(theResult));
}
extern "C" uint32_t eeuiele_activate_multi_player_server_execute(eeuiele_activate_multi_player_server *o, ee_ui_form *form, uint32_t arg)
{
    (void)arg;   // the entity is the one of the call his hook runs in (none outside a hook)
    return static_cast<uint32_t>(sNext_le_activate_host(layer::obj<EEUIELEActivateMultiPlayerServer>(o), layer::as<UIForm *>(form), sEntity_le_activate_host));
}

// over: EEUIELEActivateSinglePlayer::ProcessEvent
// EEUIELEActivateSinglePlayer::ProcessEvent: his patch_le_activate_sp
extern "C" { typedef uint32_t (*le_activate_sp_hook)(eeuiele_activate_single_player *, ee_ui_form *, uint32_t); }
static le_activate_sp_hook sHook_le_activate_sp;
// the entity of the call his hook is running in: his 32-bit arg cannot hold our pointer, so the original takes it from here
static thread_local UIEntity* sEntity_le_activate_sp;
extern "C" int patch_le_activate_sp(le_activate_sp_hook h) { sHook_le_activate_sp = h; return 1; }
extern "C" long (*sNext_le_activate_sp)(EEUIELEActivateSinglePlayer*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIELEActivateSinglePlayer@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", "_ZN27EEUIELEActivateSinglePlayer12ProcessEventEP6UIFormP8UIEntity$next"));
long EEUIELEActivateSinglePlayer::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sHook_le_activate_sp == NULL)
        return sNext_le_activate_sp(this, inForm, inEntity);
    UIEntity* theOuter = sEntity_le_activate_sp;
    sEntity_le_activate_sp = inEntity;
    uint32_t theResult = sHook_le_activate_sp(layer::as<eeuiele_activate_single_player *>(this), layer::as<ee_ui_form *>(inForm), 0);
    sEntity_le_activate_sp = theOuter;
    return static_cast<long>(static_cast<int32_t>(theResult));
}
extern "C" uint32_t eeuiele_activate_single_player_execute(eeuiele_activate_single_player *o, ee_ui_form *form, uint32_t arg)
{
    (void)arg;   // the entity is the one of the call his hook runs in (none outside a hook)
    return static_cast<uint32_t>(sNext_le_activate_sp(layer::obj<EEUIELEActivateSinglePlayer>(o), layer::as<UIForm *>(form), sEntity_le_activate_sp));
}

// over: EEUIELEGameType::ProcessEvent
// EEUIELEGameType::ProcessEvent: his patch_le_game_type
extern "C" { typedef uint32_t (*le_game_type_hook)(eeuiele_game_type *, ee_ui_form *, uint32_t); }
static le_game_type_hook sHook_le_game_type;
// the entity of the call his hook is running in: his 32-bit arg cannot hold our pointer, so the original takes it from here
static thread_local UIEntity* sEntity_le_game_type;
extern "C" int patch_le_game_type(le_game_type_hook h) { sHook_le_game_type = h; return 1; }
extern "C" long (*sNext_le_game_type)(EEUIELEGameType*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIELEGameType@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", "_ZN15EEUIELEGameType12ProcessEventEP6UIFormP8UIEntity$next"));
long EEUIELEGameType::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sHook_le_game_type == NULL)
        return sNext_le_game_type(this, inForm, inEntity);
    UIEntity* theOuter = sEntity_le_game_type;
    sEntity_le_game_type = inEntity;
    uint32_t theResult = sHook_le_game_type(layer::as<eeuiele_game_type *>(this), layer::as<ee_ui_form *>(inForm), 0);
    sEntity_le_game_type = theOuter;
    return static_cast<long>(static_cast<int32_t>(theResult));
}
extern "C" uint32_t eeuiele_game_type_execute(eeuiele_game_type *o, ee_ui_form *form, uint32_t arg)
{
    (void)arg;   // the entity is the one of the call his hook runs in (none outside a hook)
    return static_cast<uint32_t>(sNext_le_game_type(layer::obj<EEUIELEGameType>(o), layer::as<UIForm *>(form), sEntity_le_game_type));
}

// over: EEUIELEGameMapType::ProcessEvent
// EEUIELEGameMapType::ProcessEvent: his patch_le_map_type
extern "C" { typedef uint32_t (*le_map_type_hook)(eeuiele_game_map_type *, ee_ui_form *, uint32_t); }
static le_map_type_hook sHook_le_map_type;
// the entity of the call his hook is running in: his 32-bit arg cannot hold our pointer, so the original takes it from here
static thread_local UIEntity* sEntity_le_map_type;
extern "C" int patch_le_map_type(le_map_type_hook h) { sHook_le_map_type = h; return 1; }
extern "C" long (*sNext_le_map_type)(EEUIELEGameMapType*, UIForm*, UIEntity*) __asm__(EE_MOD_DECORATED("?ProcessEvent@EEUIELEGameMapType@@UEAAJPEAVUIForm@@PEAVUIEntity@@@Z$next", "_ZN18EEUIELEGameMapType12ProcessEventEP6UIFormP8UIEntity$next"));
long EEUIELEGameMapType::ProcessEvent(UIForm* inForm, UIEntity* inEntity)
{
    if (sHook_le_map_type == NULL)
        return sNext_le_map_type(this, inForm, inEntity);
    UIEntity* theOuter = sEntity_le_map_type;
    sEntity_le_map_type = inEntity;
    uint32_t theResult = sHook_le_map_type(layer::as<eeuiele_game_map_type *>(this), layer::as<ee_ui_form *>(inForm), 0);
    sEntity_le_map_type = theOuter;
    return static_cast<long>(static_cast<int32_t>(theResult));
}
extern "C" uint32_t eeuiele_game_map_type_execute(eeuiele_game_map_type *o, ee_ui_form *form, uint32_t arg)
{
    (void)arg;   // the entity is the one of the call his hook runs in (none outside a hook)
    return static_cast<uint32_t>(sNext_le_map_type(layer::obj<EEUIELEGameMapType>(o), layer::as<UIForm *>(form), sEntity_le_map_type));
}

// Construction posts the action to the editor. Never run it inline or
// release the queued object from the command handler.
extern "C" ee_se_random_map *se_random_map_new(uint32_t size, uint32_t type)
{
    return layer::as<ee_se_random_map *>(new (std::nothrow) EESEACreateRandomMap(size, type));
}
