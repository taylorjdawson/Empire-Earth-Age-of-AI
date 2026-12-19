// Age of AI on OpenEE64: the names of his game/api/game.c (and gen/game.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include "platform/PlatFile.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "lle/LowLevelEngineCore.h"
#include "lle/UWideString.h"
#include "lle/UString.h"
#include "lle/FSMemoryFile.h"
#include "lle/UDataCompression.h"
#include <mbstring.h>
#include <algorithm>
#include <string>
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
#include "lle/UIBFull.h"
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
#include "lle/UIAnchor.h"
#include "lle/UIButton.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIAnchorRules.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEAreaUtilities.h"
#include "lle/UResourceFile.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UIScrollBar.h"
#include "lle/UITextLabel.h"
#include "lle/UITLScrolling.h"
#include "lle/UIEditBox.h"
#include "lle/UIListBox.h"
#include "lle/UILBString.h"
#include "ee/EmpireEarth.h"
#include "lle/GETerrainMesh.h"
#include "ee/EEMap.h"
#include "ee/EEGameSound.h"
#include "ee/EEGraphics.h"
#include "ee/EETileCoordinate.h"
#include "lle/NESynchronousServer.h"
#include "ee/EEServer.h"
#include "ee/EEUserInterface.h"
#include "ee/EEPhysics.h"
#include "ee/EEMouse.h"
#include "ee/EEAction.h"
#include "ee/EEUIBSavedGroup.h"
#include "ee/EESMMediaStrings.h"
#include "ee/EEUIFMGMainGroup.h"
#include <locale.h>
#include "lle/UICheckBox.h"
#include "lle/UIStatusBar.h"
#include "lle/UIBlinkingButton.h"
#include "lle/SECD.h"
#include "lle/SEConductor.h"
#include "lle/NESynchronousClient.h"
#include "ee/EEClient.h"
#include "ee/EEWonNet.h"
#include "ee/EERenderObject.h"
#include "ee/EEROUserInterface.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "ee/EEGameState.h"
#include "ee/EEGameStateLoader.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEMusicManager.h"
#include "ee/EEAmbientSoundManager.h"
#include "ee/EEPathManager.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEArtificialIntelligence.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEMiniMap.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EEPSaveGameHeader.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EESaveLoad.h"
#include "ee/EESMDialogMessage.h"
#include "lle/UIFormManager.h"
#include "ee/EEUIEChatLogEvents.h"
#include "ee/EECBUIListBox.h"
#include "ee/EECivilizationManager.h"
#include "ee/EEUIEPDCSEvents.h"
#include "ee/EEUIEWonNetServerSelectEvents.h"
#include "ee/EEUIFError.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEABootClientFromCanceledGame.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/RTSMousePointer.h"
#include "ee/EEStatisticsRecord.h"
#include "ee/EESETSEffectControls.h"
#include "ee/EEUIECameraEvents.h"
#include "ee/EEUIECampaignEditorEvents.h"
#include "ee/EEUIECampaignSelectScreenEvents.h"
#include "ee/EEUIEChatEvents.h"
#include "ee/EEUIEChooseCustomCampaignEvents.h"
#include "ee/EEUIECivilizationBuilderEvents.h"
#include "ee/EEUIEDiplomacyEvents.h"
#include "ee/EEUIEEmpireEarthEditorsEvents.h"
#include "ee/EEUIEFormationChange.h"
#include "ee/EEUIEGameSettingsEvents.h"
#include "ee/EEUIEGrabScroll.h"
#include "ee/EEUIEHotKeyEvents.h"
#include "ee/EEUIEHotKeyZoom.h"
#include "ee/EEUIEKeyboardScroll.h"
#include "ee/EEUIELobbyEvents.h"
#include "ee/EEUIEMainGameEvents.h"
#include "ee/EEUIEMainGameOptionsEvents.h"
#include "ee/EEUIEMainScreenEvents.h"
#include "ee/EEUIEPlayCampaignEvents.h"
#include "ee/EEUIEPostGameSummaryEvents.h"
#include "ee/EEUIEProcessTimerExpired.h"
#include "ee/EEUIESLLoadScreen.h"
#include "ee/EEUIESLSaveScreen.h"
#include "ee/EEUIESaveLoadEvents.h"
#include "ee/EEUIEScenarioIntroEvents.h"
#include "ee/EEUIEScenarioLoadEvents.h"
#include "ee/EEUIESinglePlayerEvents.h"
#include "ee/EEUIESinglePlayerLoadEvents.h"
#include "ee/EEUIEWheelZoom.h"
#include "ee/EEUIEWonNetArenaGameEvents.h"
#include "ee/EEUIEWonNetArenaRoomEvents.h"
#include "ee/EEUIEWonNetModifyUserAccountEvents.h"
#include "ee/EEUIEWonNetStatsEvents.h"
#include "ee/EEUIECivilizationBuilderEvents.h"
#include "ee/EEDSUIEvents.h"
#include "lle/UIBitmap.h"
#include "lle/UIBitmapBackground.h"
#include "ee/EEUIFMGUnitHack.h"
#include "ee/EEUIBGenericBackground.h"
#include "ee/EEUIManagerEvents.h"
#include "ee/EEFormEventID.h"
#include "ee/EEControlEventID.h"
#include "ee/EEAUserPauseGame.h"
#include "ee/EEUISCIFormManager.h"
#include "ee/EEStringIDs.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GE3DPlane.h"
#include "ee/EEDoppelgangerManager.h"
#include "ee/EEEffectManager.h"
#include "ee/EECameraControl.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EESoundObject.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include <math.h>
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "ee/EEAIContinent.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAIForest.h"
#include "ee/EEEffectKindIDs.h"
#include "ee/EEModEvents.h"
#include "ee/EEModOverride.h"
#include <new>
#include <vector>
#include <deque>
#include <map>
#include "lle/GE3DLine.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/FSFile.h"
#include "lle/USingleton.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEWheel.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPWallManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPResearchManager.h"
#include "ee/EECPBehavior.h"
#include "ee/EEModOwnNumbers.h"
#include "ee/EEUCBasicPriest.h"
#include "lle/UIComboBox.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEButtonObject.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEAScroll.h"
#include "ee/EEAMouseClick.h"
#include "ee/EEALasso.h"
#include "ee/EEABuild.h"
#include "ee/EEACalamity.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include "ee/EELocationCalamityClass.h"
#include "ee/EECCVolcano.h"
#include "ee/EEUICChatLine.h"
#include "ee/EEUICUnitIconBar.h"
#include "ee/EEUIFMGErrorLog.h"
#include "ee/EEUIFMGGChat.h"
#include "ee/EEUIFMGGCivBuilder.h"
#include "ee/EEUIFMGGDiplomacy.h"
#include "ee/EEUIFMGGOptions.h"
#include "ee/EEUIFMGGStatistics.h"
#include "lle/GELine.h"
#include "ee/EETileLocation.h"
#include "ee/EEPPlayerEvent.h"
#include "ee/EEAPlayerEvent.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/UReferenceContainer.h"
#include "lle/U2DPoint.h"
#include "ee/EEAIArea.h"
#include "ee/EETown.h"
#include "ee/EEUnitClassImprovement.h"
#include "ee/EESavedGroup.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEHerd.h"
#include "ee/EEVectorIO.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EETeam.h"
#include "ee/EEUUUnitFunctor.h"
#include "lle/U2DRectangle.h"
#include "ee/EEAnimal.h"
#include "ee/EEModProperties.h"
#include "lle/ISKeyCode.h"
#include <set>
#include "lle/GERectangle.h"
#include "lle/FSRestorable.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEAIPathSubSector.h"
#include "ee/EEAIPathArea.h"
#include "ee/EEAIPathGoalModifierBase.h"
#include "ee/EEAIBoundedPathGoalModifierBase.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEAIPathGoalModifiers.h"
#include "ee/EEUGGather.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEModData.h"
#include "ee/EETechTreeTechID.h"
#include "ee/EEEvent.h"
#include "ee/EEGameVariant.h"
#include "ee/EEModCivilizations.h"
#include "ee/EEGlobalConstants.h"
#include "lle/GEModelManager.h"
#include "lle/ESChecksum.h"
#include "lle/FSPersistent.h"
#include "ee/EEHumanPlayer.h"
#include "ee/EEVictoryCondition.h"
#include "ee/EEVCWonder.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEPCalamityHelper.h"
#include "ee/RTSGraphics.h"
#include "ee/EECampaignProgress.h"
#include "ee/EECBEditableCivilization.h"
#include "ee/EECivilization.h"
#include "ee/EEColorTable.h"
#include "ee/EEStartingResources.h"
#include "ee/EERenderLists.h"
#include "ee/EEUIMiniMap.h"
#include "ee/EEAEManager.h"
#include "ee/EEE2DLightGlow.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" void action_release(void *act)
{
    layer::obj<UReferenceCounter>(act)->Dereference();
}

extern "C" void build_wall(void *wall_mgr, int *a, int *b, int type)
{
    U2DPoint<long> theFrom(layer::as<long>(a[0]), layer::as<long>(a[1]));
    U2DPoint<long> theTo(layer::as<long>(b[0]), layer::as<long>(b[1]));
    layer::obj<EECPWallManager>(wall_mgr)->BuildWall(theFrom, theTo, layer::as<long>(type), false);
}

class EECheatCodes;
extern EE_DATA EECheatCodes* gCheatCodes;

extern "C" void *cheat_parser(void)
{
    return gCheatCodes;
}

extern "C" char cheats_on(void)
{
    return gWorld.mCheatsEnabled ? 1 : 0;
}

extern "C" float *damage_table(void)
{
    return &gWeaponToHitFactors[0][0];
}

extern "C" int *difficulty_var(void)
{
    // a long of 8 bytes on Linux and macOS: his int is its low half (little-endian), the values small and not
    // negative, so a read sees the value and a write leaves the high half 0
    static_assert(sizeof(gWorld.mGameOptions.mDifficulty) == sizeof(int) || __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,
                  "his int is the low half of ours");
    return reinterpret_cast<int *>(&gWorld.mGameOptions.mDifficulty);
}

extern "C" int end_epoch(void)
{
    return layer::as<int>(gWorld.mGameOptions.mEpochEnd);
}

// morale_houses needs the requested variant even before the world has adopted a new map's options.
extern "C" ee_game_variant *game_variant_by(int i)
{
    if (i < 0 || static_cast<size_t>(i) >= gGameVariants.size())
        return NULL;
    return layer::as<ee_game_variant *>(gGameVariants[i]);
}

extern "C" int game_variant_index(void)
{
    return layer::as<int>(gWorld.mGameOptions.mVariant);
}

extern "C" int game_variant_get_morale_houses(const ee_game_variant *variant)
{
    return layer::as<int>(layer::obj<EEGameVariant>(variant)->mMoraleBonus);
}

extern "C" int epoch_lists(void)
{
    return layer::as<int>(gEpochCount);
}

extern "C" ee_epoch_techs *epoch_tech_list(int e)
{
    // an id outside our table reads as an event without effects (retail: a fixed table, never NULL)
    alignas(EEEvent) static unsigned char sNone[sizeof(EEEvent)];
    EEEvent* theEvent = EEEvent::Get(layer::as<long>(e));
    return theEvent != NULL ? layer::as<ee_epoch_techs *>(theEvent) : layer::as<ee_epoch_techs *>(&sNone[0]);
}

extern "C" void error_box(void *parent, void *text, int a, int b, void *on_ok, int c) {
    // his b is an int: it can only carry no form (his call passes 0)
    UIForm* theForm = reinterpret_cast<UIForm*>(static_cast<intptr_t>(b));
    layer::obj<EEUIManager>(parent)->DisplayMessage(*layer::obj<UWideString>(text), layer::as<unsigned long>(a), theForm,
                                                    layer::as<EEUIFErrorCallback>(on_ok), c != 0);
}

#if defined(__APPLE__)
// Observe both sides of startup without exporting arguments to the log.
// A save request may nest inside the parser. Always dispatch exactly once.
static void (*sStartupObserver)(int, int, long);
extern "C" void native_startup_install(void (*observe)(int, int, long))
{
    sStartupObserver = observe;
}

extern "C" bool (*sNext_parse_cmdline)(const char*) __asm__(EE_MOD_DECORATED("", AGE_NEXT_parse_cmdline));
extern "C" long (*sNext_load_saved)(const UString&) __asm__(EE_MOD_DECORATED("", AGE_NEXT_load_saved));

// over: EEParseCommandLine
bool EEParseCommandLine(const char* inCommandLine)
{
    auto observe = sStartupObserver;
    if (observe) observe(0, 0, 0);
    bool result = sNext_parse_cmdline(inCommandLine);
    if (observe) observe(0, 1, result);
    return result;
}

// over: EELoadGameFromCommandLine
long EELoadGameFromCommandLine(const UString& inName)
{
    auto observe = sStartupObserver;
    if (observe) observe(1, 0, 0);
    long result = sNext_load_saved(inName);
    if (observe) observe(1, 1, result);
    return result;
}
#endif

// over: EEExitAfterConfirmation
static void (*sExitConfirm)(void);
extern "C" int patch_exit_confirm(void (*hook)(void))
{
    if (!hook || (sExitConfirm && sExitConfirm != hook))
        return 0;
    sExitConfirm = hook;
    return 1;
}

extern "C" void (*sNext_exit_confirm)(void) __asm__(EE_MOD_DECORATED("?EEExitAfterConfirmation@@YAXXZ$next", AGE_NEXT_exit_confirm));

void EEExitAfterConfirmation()
{
    if (sExitConfirm)
        sExitConfirm();
    else
        sNext_exit_confirm();
}

// The diplo exit command can call the hook without first showing the question.
// Keep the original session checks on that path as well.
extern "C" void exit_confirm(void) {
    UWideString theMessage;
    if (!(gCommunications->IsServer() ? static_cast<NESynchronousServer*>(gCommunications)->IsMigrating()
                                      : static_cast<NESynchronousClient*>(gCommunications)->IsPlaybackRecordingSession()))
        sNext_exit_confirm();
    else {
        gResource->GetString(IDS_YOU_CANNOT_EXIT_GAME_WHILE, theMessage);
        gUIManager->DisplayMessage(theMessage, true, NULL, 0, true);
    }
}

extern "C" int fs_file_get_length(ee_fs_file *fs_file, uint32_t *n)
{
    unsigned long theLength = *n;
    long theResult = layer::obj<FSFileSpec>(fs_file)->GetLength(theLength);
    *n = static_cast<uint32_t>(theLength);
    return static_cast<int>(theResult);
}

extern "C" int fs_file_get_position(ee_fs_file *fs_file, int *at)
{
    long thePosition = *at;
    long theResult = layer::obj<FSFileSpec>(fs_file)->GetPosition(thePosition);
    *at = static_cast<int>(thePosition);
    return static_cast<int>(theResult);
}

extern "C" int fs_file_read(ee_fs_file *fs_file, uint8_t *buf, uint32_t n, uint32_t *got)
{
    unsigned long theRead = *got;
    long theResult = layer::obj<FSFile>(fs_file)->Read(static_cast<unsigned char*>(buf), static_cast<unsigned long>(n), theRead);
    *got = static_cast<uint32_t>(theRead);
    return static_cast<int>(theResult);
}

extern "C" int fs_file_set_position(ee_fs_file *fs_file, int offset, uint32_t origin, int8_t p3)
{
    return static_cast<int>(layer::obj<FSFileSpec>(fs_file)->SetPosition(static_cast<long>(offset), static_cast<unsigned long>(origin), p3 != 0));
}

extern "C" int fs_file_write(ee_fs_file *fs_file, uint8_t *buf, uint32_t n, uint32_t *put)
{
    unsigned long theWritten = *put;
    long theResult = layer::obj<FSFile>(fs_file)->Write(static_cast<const unsigned char*>(buf), static_cast<unsigned long>(n), theWritten);
    *put = static_cast<uint32_t>(theWritten);
    return static_cast<int>(theResult);
}

extern "C" float game_cos(float a)
{
    return UMCos(a);
}

extern "C" ee_game_data *game_data(void)
{
    // his pointer is the table's first entry: NULL until the table is loaded
    if (gWorldTable.mEntries.empty())
        return nullptr;
    return layer::as<ee_game_data *>(&gWorldTable);
}

extern "C" ee_ui *game_get_ui(void)
{
    return layer::as<ee_ui *>(gUserInterface);
}

extern "C" float game_hour(void)
{
    return fmodf(gWorld.mTimeOfDay * 24 + 6, 24);
}

extern "C" uint8_t *game_improvements_allowed_at(void)
{
    static_assert(sizeof(gWorld.mUnitImprovementsAllowed) == sizeof(uint8_t), "his byte and ours differ in size");
    return reinterpret_cast<uint8_t *>(&gWorld.mUnitImprovementsAllowed);
}

extern "C" ee_map *game_map(void)
{
    return layer::as<ee_map *>(gWorld.mMap);
}

extern "C" uint8_t *game_minimap_at(void)
{
    return reinterpret_cast<uint8_t *>(&gMiniMap);
}

extern "C" int game_mode(void)
{
    return layer::as<int>(gWorld.mGameOptions.mDifficulty);
}

extern "C" void *game_new(uintptr_t n) {
    return ::operator new(layer::as<size_t>(n));
}

extern "C" uint8_t game_paused(void)
{
    return gWorld.mUserPaused ? 1 : 0;
}

extern "C" ee_physics *game_physics(void)
{
    return layer::as<ee_physics *>(gPhysics);
}


extern "C" unsigned game_player_count(void)
{
    return layer::as<unsigned>(gWorld.mNumPlayers);
}

extern "C" void game_player_out(int flag, int index)
{
    gWorld.RemovePlayerFromGame(flag != 0, layer::as<unsigned long>(index));
}

extern "C" ee_player **game_players(void)
{
    return layer::first<ee_player *>(gWorld.mPlayers);
}

extern "C" ee_server *game_server(void)
{
    return layer::as<ee_server *>(gCommunications);
}

extern "C" void game_set_hour(float hour)
{
    gWorld.SetTimeOfDay(fmodf(hour + 18, 24) / 24);
}

extern "C" void game_set_stance(int from, int to, int stance)
{
    gWorld.SetDiplomaticStance(layer::as<unsigned long>(from), layer::as<long>(to), layer::as<long>(stance));
}

extern "C" float *game_speed_var(void)
{
    return &gWorld.mGameSpeed;
}

extern "C" ee_world *game_state(void)
{
    return layer::as<ee_world *>(&gWorld);
}

// his game type (0 random map, 1 scenario, 2 saved game): the options' load type
extern "C" int *game_type_var(void)
{
    // a long of 8 bytes on Linux and macOS: his int is its low half (little-endian), the values small and not
    // negative, so a read sees the value and a write leaves the high half 0
    static_assert(sizeof(gWorld.mGameOptions.mLoadType) == sizeof(int) || __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,
                  "his int is the low half of ours");
    return reinterpret_cast<int *>(&gWorld.mGameOptions.mLoadType);
}

extern "C" int highest_human_epoch(void) {
    // EECPCivilizationManager::GetMaxEpoch's body: a member that never uses its object
    long theMax = 0;
    for (unsigned long i = 1; i < gWorld.mNumPlayers; i++) {
        EEPlayer* thePlayer = gWorld.mPlayers[i];
        if (!thePlayer->IsHuman())
            continue;
        EETechTree* theTree = thePlayer->mTechnologies;
        if (theTree == NULL)
            continue;
        long theEpoch = theTree->mCurrentEpoch;
        if (theMax > theEpoch)
            theEpoch = theMax;
        theMax = theEpoch;
    }
    return layer::as<int>(theMax);
}

extern EE_DATA float** gU4E870C;

// the units' behaviours (stances) by index: his unit_stance / unit_set_stance read rows 0..5 (game/api/unit.c)
extern "C" void **behaviour_table(void)
{
    return EEUnitBehavior::sTable.size() < 6 ? NULL : reinterpret_cast<void **>(EEUnitBehavior::sTable.data());
}

// his hit table (navy.c nv_f): the damage factors by [family][weapon kind], a row pointer per family
extern "C" uint8_t *hit_table(void)
{
    return reinterpret_cast<uint8_t *>(gU4E8708);
}

extern "C" void *hit_table_a(void)
{
    return gU4E870C;
}

extern EE_DATA float** gDamageTableScaled2;

extern "C" void *hit_table_b(void)
{
    return gDamageTableScaled2;
}

extern "C" unsigned local_player_index(void)
{
    return layer::as<unsigned>(gWorld.mCurrentPlayer);
}

// its address: godmode.c's play-as switch and its save write it
extern "C" uintptr_t local_player_index_at(void)
{
    // a long of 8 bytes on Linux and macOS: his unsigned is its low half (little-endian), the values small and not
    // negative, so a read sees the value and a write leaves the high half 0
    static_assert(sizeof(gWorld.mCurrentPlayer) == sizeof(unsigned) || __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__,
                  "his unsigned is the low half of ours");
    return reinterpret_cast<uintptr_t>(&gWorld.mCurrentPlayer);
}

extern "C" int net_hosting(void)
{
    return gCommunications != NULL && gCommunications->IsServer() ? 1 : 0;
}

extern "C" int net_joined(void)
{
    return gCommunications != NULL && !gCommunications->IsServer() ? 1 : 0;
}

extern "C" ee_unit *object_by_id(unsigned id)
{
    unsigned long thePlayer = id >> 24;
    if (thePlayer >= gWorld.mNumPlayers || gWorld.mPlayers[thePlayer] == NULL)
        return NULL;
    EEUnit* theUnit = gWorld.GetUnit(layer::as<unsigned long>(id));
    if (theUnit == NULL)
        return NULL;
    return theUnit->mComplexUnit != NULL ? layer::as<ee_unit *>(theUnit->mComplexUnit) : layer::as<ee_unit *>(theUnit);
}

extern EE_DATA unsigned long gCollisionPeriod;

extern "C" int phys_substeps(void)
{
    return layer::as<int>(gCollisionPeriod);
}

extern "C" int pop_limit_setting(void)
{
    return layer::as<int>(gWorld.mPlayerPopulationLimit);
}

extern "C" void resign_send(void) {
    gCommunications->ProcessLocalUserInput(new EEMResign, kSlotNone);
    gUserInterface->CloseForm(NULL);
}

extern "C" int resource_string(void *res, int id, void *s)
{
    return layer::as<int>(layer::obj<UResourceFile>(res)->GetString(layer::as<long>(id), *layer::obj<UWideString>(s)));
}

// SaveGame: his patch_save_game (hook_save_game, dll/persist.c:140), against the hook type proposed for him: file and
// folder both pointers to the game's UString
extern "C" { typedef int (*save_game_hook)(void *file, int a, int b, void *folder); }
static save_game_hook sHook_save_game;
// his installer gives the number of call sites redirected: the game has four callers
extern "C" int patch_save_game(save_game_hook h) { sHook_save_game = h; return 4; }
extern "C" long (*sNext_save_game)(const UString&, unsigned long, bool, UString) __asm__(EE_MOD_DECORATED("?SaveGame@@YAJAEBVUString@@K_NV1@@Z$next", "_Z8SaveGameRK7UStringmbS_$next"));
long SaveGame(const UString& inFileName, unsigned long inTime, bool inFlag, UString inDescription)
{
    if (sHook_save_game == NULL)
        return sNext_save_game(inFileName, inTime, inFlag, inDescription);
    return sHook_save_game(const_cast<UString*>(&inFileName), static_cast<int>(inTime), inFlag ? 1 : 0, &inDescription);
}
// the original his hook calls: the function underneath, handed its own copy of the folder
extern "C" int save_game(void *file, int a, int b, void *folder)
{
    return static_cast<int>(sNext_save_game(*layer::obj<UString>(file), static_cast<unsigned long>(static_cast<uint32_t>(a)), b != 0, UString(*layer::obj<UString>(folder))));
}

// over: WriteSaveGame
// Append map records to the chunks stream. SaveGameToFile still owns compression and the outer mod block.
extern "C" {
typedef int (*map_append_hook)(ee_fs_file*);
typedef void (*map_read_hook)(ee_fs_file*);
}
static map_append_hook sAppendRecords;
static map_read_hook sReadRecords;
extern "C" void native_map_records(map_append_hook append, map_read_hook read)
{
    sAppendRecords = append;
    sReadRecords = read;
}
extern "C" long (*sNext_save_write)(const UString&, unsigned long, FSFile&, FSFile&) __asm__(EE_MOD_DECORATED("?WriteSaveGame@@YAJAEBVUString@@KAEAVFSFile@@1@Z$next", AGE_NEXT_save_write));
long WriteSaveGame(const UString& inName, unsigned long inTime, FSFile& inFile, FSFile& inOther)
{
    // Both the timestamp and the return status are host longs. Only a successful file crosses the C bridge.
    long result = sNext_save_write(inName, inTime, inFile, inOther);
    if (result == kErrorOK && sAppendRecords && !sAppendRecords(layer::obj<ee_fs_file>(&inOther)))
        return kErrorNotWritable;
    return result;
}

// Direct calls through the legacy C API cannot return a wide error. Never narrow a failure to success.
extern "C" int save_write(void *objects, uint32_t time, ee_fs_file *header, ee_fs_file *file)
{
    long result = sNext_save_write(*layer::obj<UString>(objects), time, *layer::obj<FSFile>(header),
                                   *layer::obj<FSFile>(file));
    int status = static_cast<int>(result);
    return result == status ? status : kErrorNativeError;
}

// over: EEGameStateLoader::Load
extern "C" { typedef uint8_t (*load_file_hook)(void*, ee_fs_file*); }
static load_file_hook sHook_load_file;
extern "C" int patch_load_file(load_file_hook hook, int *of)
{
    if (of) ++*of;
    sHook_load_file = hook;
    return hook != nullptr;
}
extern "C" bool (*sNext_load_file)(EEGameStateLoader*, FSFile&) __asm__(EE_MOD_DECORATED("?Load@EEGameStateLoader@@QEAA_NAEAVFSFile@@@Z$next", AGE_NEXT_load_file));
bool EEGameStateLoader::Load(FSFile& inFile)
{
    if (!sHook_load_file)
        return sNext_load_file(this, inFile);
    return sHook_load_file(this, layer::obj<ee_fs_file>(&inFile)) != 0;
}

extern "C" uint8_t load_file(void *self, ee_fs_file *file)
{
    return sNext_load_file(layer::obj<EEGameStateLoader>(self), *layer::obj<FSFile>(file));
}

// over: EELoadGameStateMemory
// Only the outer game load needs this callback. Preview and nested chunk reads use FSMemoryFile directly.
extern "C" long (*sNext_memfile_load)(FSMemoryFile&, FSFile&) __asm__(EE_MOD_DECORATED("?EELoadGameStateMemory@@YAJAEAVFSMemoryFile@@AEAVFSFile@@@Z$next", AGE_NEXT_memfile_load));
long EELoadGameStateMemory(FSMemoryFile& ioMemory, FSFile& inFile)
{
    long result = sNext_memfile_load(ioMemory, inFile);
    if (result == kErrorOK && sReadRecords)
        sReadRecords(layer::obj<ee_fs_file>(&ioMemory));
    return result;
}

// over: EEMSelectUnits::PackUnits
// The C packer works on a fixed-width copy. The native lasso owns continuations and will only send them
// after an accepted first message, including the original add vs toggle choice.
extern "C" {
typedef uint8_t (*selection_pack_hook)(uint32_t*, unsigned, uint32_t, uint8_t*, unsigned*, int);
typedef void (*selection_quiet_hook)();
}
static selection_pack_hook sPackSelection;
static selection_quiet_hook sQuietSelection;
extern "C" void native_selection_install(selection_pack_hook pack, selection_quiet_hook quiet)
{
    sPackSelection = pack;
    sQuietSelection = quiet;
}
extern "C" void (*sNext_selection_pack)(EEMSelectUnits*, std::vector<unsigned long>&, unsigned long) __asm__(EE_MOD_DECORATED("?PackUnits@EEMSelectUnits@@QEAAXAEAV?$vector@KV?$allocator@K@std@@@std@@K@Z$next", AGE_NEXT_selection_pack));
void EEMSelectUnits::PackUnits(std::vector<unsigned long>& inUnits, unsigned long inOwner)
{
    if (!sPackSelection) {
        sNext_selection_pack(this, inUnits, inOwner);
        return;
    }
    std::vector<uint32_t> ids(inUnits.begin(), inUnits.end());
    unsigned packed = 0;
    this->mBufferSize = sPackSelection(ids.data(), static_cast<unsigned>(ids.size()), static_cast<uint32_t>(inOwner),
                                       this->mBuffer, &packed, this->mContinuesSelection);
    this->mUnitsLeftOver.assign(ids.begin() + packed, ids.end());
}

// over: EEPlayer::ExecuteLocalSelection
// A continuation is marked locally, never on the wire. Keep the host's single execution and selection locks.
extern "C" void (*sNext_selection_local)(EEPlayer*, NEMessage*, bool) __asm__(EE_MOD_DECORATED("?ExecuteLocalSelection@EEPlayer@@QEAAXPEAVNEMessage@@_N@Z$next", AGE_NEXT_selection_local));
void EEPlayer::ExecuteLocalSelection(NEMessage* inMessage, bool inAudible)
{
    if (sQuietSelection && inAudible && inMessage->GetContinuesPlayerInput()) {
        sQuietSelection();
        inAudible = false;
    }
    sNext_selection_local(this, inMessage, inAudible);
}

// seltest uses the same viewport as EEUICSelectUnits and a real message with owned vectors. No network send.
extern "C" int native_selection_test(ee_player *player, float *rect, int useView, int type, unsigned *found,
                                       unsigned *packed, unsigned *bytes)
{
    // seltest can change the local group directly. It must never bypass synchronized input on a live peer.
    if (!player || (gCommunications && gCommunications->GetIsMultiplayerSession())) return 0;
    GERectangle box;
    if (useView) {
        box = gU4E8F08.GetViewRectangle();
        rect[0] = box.GetBottom();
        rect[1] = box.GetLeft();
        rect[2] = box.GetRight();
        rect[3] = box.GetTop();
    } else {
        box.SetBottom(rect[0]);
        box.SetLeft(rect[1]);
        box.SetRight(rect[2]);
        box.SetTop(rect[3]);
    }
    EEMSelectUnits message(box, type, 0x4e);
    *packed = static_cast<unsigned>(message.mUnitIDs.size());
    *found = *packed + static_cast<unsigned>(message.mUnitsLeftOver.size());
    *bytes = message.mBufferSize;
    layer::obj<EEPlayer>(player)->SelectUnits(message.mUnitIDs);
    return 1;
}
// End map persistence and box selection.


extern "C" uint8_t *scenario_flag_var(void)
{
    static_assert(sizeof(gWorld.mGameOptions.mIsScenarioGame) == sizeof(uint8_t), "his byte and ours differ in size");
    return reinterpret_cast<uint8_t *>(&gWorld.mGameOptions.mIsScenarioGame);
}

extern "C" void *string_resources(void)
{
    return gResource;
}

extern "C" unsigned table_value(int key)
{
    return layer::as<unsigned>(gWorldTable.GetLongValue(layer::as<long>(key)));
}

extern "C" uint8_t *teams_locked_var(void)
{
    static_assert(sizeof(gWorld.mTeamsLocked) == sizeof(uint8_t), "his byte and ours differ in size");
    return reinterpret_cast<uint8_t *>(&gWorld.mTeamsLocked);
}

extern "C" ee_effect *tech_effect(int id)
{
    return id < 0 ? NULL : layer::as<ee_effect *>(EEEvent::GetEventEffect(layer::as<unsigned long>(id)));
}

extern "C" ee_unit_type **type_table(void)
{
    return layer::as<ee_unit_type **>(gUnitClassTable);
}

extern "C" int type_table_count(void)
{
    return layer::as<int>(gUnitClassTableSize);
}

extern "C" void *ui_form(uint32_t id)
{
    return gUIManager != NULL ? gUIManager->GetFormByID(layer::as<unsigned long>(id)) : NULL;
}

extern "C" void *ui_manager(void)
{
    return gUIManager;
}

extern "C" ee_unit *unit_by_id(unsigned id)
{
    unsigned long thePlayer = id >> 24;
    if (thePlayer >= gWorld.mNumPlayers || gWorld.mPlayers[thePlayer] == NULL)
        return NULL;
    EEUnit* theUnit = gWorld.GetUnit(layer::as<unsigned long>(id));
    return theUnit != NULL ? layer::as<ee_unit *>(theUnit->mComplexUnit) : NULL;
}

extern "C" void ustring_free(void *s)
{
    layer::obj<UString>(s)->~UString();
}

extern "C" void ustring_init(void *s)
{
    new (s) UString();
}

extern "C" void *ustring_set(void *s, const char *text)
{
    *layer::obj<UString>(s) = text;
    return s;
}

extern "C" void *wstring_copy(void *s, const void *from)
{
    return new (s) UWideString(*static_cast<const UWideString*>(from));
}

// his wstring_format (a macro over the import on retail, dll/game/api/game.c): OpenEE64's sprintf has no va_list form,
// so the text is made here and set
extern "C" int wstring_format(void *s, const char *fmt, ...)
{
    va_list theArgs;
    va_start(theArgs, fmt);
    int theLength = vsnprintf(NULL, 0, fmt, theArgs);
    va_end(theArgs);
    std::string theText(theLength > 0 ? static_cast<size_t>(theLength) : 0, ' ');
    va_start(theArgs, fmt);
    vsnprintf(&theText[0], theText.size() + 1, fmt, theArgs);
    va_end(theArgs);
    return static_cast<int>(sprintf(*layer::obj<UWideString>(s), "%s", theText.c_str()));
}

extern "C" void wstring_free(void *s)
{
    layer::obj<UWideString>(s)->~UWideString();
}

// his C keeps a string in a buffer of his own, as the game's code gives it: 32 bytes for a UWideString
// (dll/game/api/types.h), which on x64 takes all of them; on Linux and macOS 40 (its lengths are 8-byte longs)
static_assert(sizeof(UWideString) <= (sizeof(long) == 4 ? 32 : 40), "his UWideString buffers are GAME_STRING_ROOM");
extern "C" void wstring_init(void *s)
{
    new (s) UWideString();
}

extern "C" void wstring_init_text(void *s, const char *text)
{
    new (s) UWideString(text);
}

extern "C" void wstring_reserve(void *s, unsigned long n)
{
    new (s) UWideString(n);
}

extern "C" void *wstring_set(void *s, const char *text)
{
    *layer::obj<UWideString>(s) = text;
    return s;
}

extern "C" const char *wstring_text(const void *s)
{
    return layer::obj<UWideString>(s)->mString;
}

// his colour table (voice/persona.c color_rgb): entry c's rgb floats at the entry's +4, retail's EEColorTable after its
// 4-byte vtable pointer. Ours has an 8-byte one, and EEColorTable::sTable is not exported, so the table is built from
// EEGetPlayerColor on each call, each entry the colour's address less 4. It ends where EEGetPlayerColor gives back the
// default colour, its answer past the table's end
static_assert(sizeof(GEColor) == 3 * sizeof(float), "his rgb is three floats");
extern "C" uint8_t **color_table(uint8_t ***end)
{
    static thread_local std::vector<uint8_t *> tEntries;
    const GEColor* theDefault = &EEGetPlayerColor(0xffffffffUL);
    tEntries.clear();
    for (unsigned long i = 0; i < 256; i++) {
        const GEColor* theColor = &EEGetPlayerColor(i);
        if (theColor == theDefault)
            break;
        tEntries.push_back(reinterpret_cast<uint8_t *>(const_cast<GEColor*>(theColor)) - 4);
    }
    *end = tEntries.data() + tEntries.size();
    return tEntries.data();
}

// over: RTSWaitForTimerTick
// over: NEWaitForSendTick
#include <atomic>
extern "C" long (*sNext_sim_wait)(TSEvent*, unsigned long)
    __asm__(EE_MOD_DECORATED("?RTSWaitForTimerTick@@YAJPEAVTSEvent@@K@Z$next", AGE_NEXT_sim_wait));
extern "C" long (*sNext_send_wait)(TSEvent**, unsigned long, unsigned long)
    __asm__(EE_MOD_DECORATED("?NEWaitForSendTick@@YAJPEAPEAVTSEvent@@KK@Z$next", AGE_NEXT_send_wait));

using SimWait = long (*)(void*, unsigned long);
using SendWait = DWORD (WINAPI *)(DWORD, const HANDLE*, BOOL, DWORD);
static std::atomic<SimWait> simWait{nullptr};
static std::atomic<SendWait> sendWait{nullptr};

extern "C" int patch_sim_wait(SimWait hook)
{
    simWait.store(hook);
    return hook != nullptr;
}

extern "C" int patch_send_wait(SendWait hook)
{
    sendWait.store(hook);
    return hook != nullptr;
}

long RTSWaitForTimerTick(TSEvent* event, unsigned long ms)
{
    auto hook = simWait.load();
    return hook ? hook(event, ms) : sNext_sim_wait(event, ms);
}

extern "C" long ts_wait(void *ev, unsigned long ms)
{
    return sNext_sim_wait(layer::obj<TSEvent>(ev), ms);
}

// The C policies use WAIT_TIMEOUT from base/os.h and only wait for any of the three send events.
// Copy the borrowed pointers individually. They are TSEvent objects, never operating system handles.
static constexpr DWORD ageWaitTimeout = 258u;
static_assert(kTSWaitInfinite == INFINITE);
extern "C" DWORD server_wait_any(DWORD n, const HANDLE *h, BOOL all, DWORD ms)
{
    if (!h || all || n != 3) return UINT32_MAX;
    TSEvent* events[3];
    for (DWORD i = 0; i < n; ++i) events[i] = static_cast<TSEvent*>(h[i]);
    long result = sNext_send_wait(events, n, ms);
    if (result == kTSWaitTimeout) return ageWaitTimeout;
    return result >= 0 && result < 3 ? static_cast<DWORD>(result) : UINT32_MAX;
}

long NEWaitForSendTick(TSEvent** events, unsigned long count, unsigned long ms)
{
    auto hook = sendWait.load();
    if (!hook || count != 3 || ms > UINT32_MAX) return sNext_send_wait(events, count, ms);
    HANDLE borrowed[] = {events[0], events[1], events[2]};
    DWORD result = hook(3, borrowed, FALSE, static_cast<DWORD>(ms));
    if (result == ageWaitTimeout) return kTSWaitTimeout;
    return result < count ? static_cast<long>(result) : kTSWaitFailed;
}

extern "C" LONG server_get_waiting(const ee_server *srv)
{
    auto* comm = layer::obj<NESynchronousCommunications>(srv);
    if (!comm || !comm->IsServer()) return 0;
    auto* server = static_cast<NESynchronousServer*>(comm);
    server->mIncomingPlayerInputsLock->Enter();
    size_t count = server->mIncomingPlayerInputs.size();
    server->mIncomingPlayerInputsLock->Leave();
    return count > INT32_MAX ? INT32_MAX : static_cast<LONG>(count);
}
