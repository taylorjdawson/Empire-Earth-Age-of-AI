// Age of AI on OpenEE64: the names of his game/api/player.c (and gen/player.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <limits.h>
#include <vector>
#include <algorithm>
#include "lle/LowLevelEngine.h"
#include "lle/GEColor.h"
#include "lle/GESurface.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "lle/GEScreen.h"
#include "lle/GEViewport.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GETerrainMesh.h"
#include "ee/EETileLocation.h"
#include "lle/FSFile.h"
#include "lle/FSFileSpec.h"
#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEPlayer.h"
#include "ee/EEResourceType.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/EEMiniMap.h"
#include "ee/EEWUnitsOffMapInfo.h"
#include "ee/EEButtonObject.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEDoppelgangerManager.h"
#include "ee/EEPPatrolGroup.h"
#include "ee/UReferenceContainer.h"
#include "ee/EEUserInterface.h"
#include "ee/EEPhysics.h"
#include "ee/EEAreaUtilities.h"
#include "lle/U2DPoint.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "lle/UResourceFile.h"
#include "ee/EEAIArea.h"
#include "ee/EETown.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEUnitClassImprovement.h"
#include "lle/NEMessage.h"
#include "ee/EESavedGroup.h"
#include "ee/EEAirTrafficControl.h"
#include "ee/EEHerd.h"
#include "ee/EEVectorIO.h"
#include "ee/EEUnitSetManager.h"
#include "ee/EETeam.h"
#include "ee/EEUUUnitFunctor.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFMainGame.h"
#include "ee/EEUIEHotKeyEvents.h"
#include "lle/U2DRectangle.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include "ee/EEAnimal.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModEvents.h"
#include "ee/EEModProperties.h"
#include "lle/ISKeyCode.h"
#include "ee/EEModOverride.h"
#include <deque>
#include <map>
#include <math.h>
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/USingleton.h"
#include "ee/EEAIRandom.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPResourceCenter.h"
#include "ee/EECPResearchManager.h"
#include "ee/EECPWallManager.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPDiplomacyManager.h"
#include "ee/EECPPlayerInteractionManager.h"
#include "ee/EECPUMGatherUnitsScreenBase.h"
#include "ee/EECPUnitManager.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPExplorationManager.h"
#include "ee/EECPPersonnel.h"
#include "ee/EECPDefenseCommander.h"
#include "ee/EECPBuildManager.h"
#include "ee/EEAIFOUnitsToKillScoringBase.h"
#include <EEAIFunctionObjects.h>
#include "ee/EECalamityManager.h"
#include "ee/EECPUnitTileDistanceLess.h"
#include "ee/EEVictoryCondition.h"
#include "ee/EEVCWonder.h"
#include "ee/EECPIntelligence.h"
#include "ee/EEAIPathArea.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEGameOptions.h"
#include "ee/EECPBehavior.h"
#include "ee/EEModCivilizations.h"
#include <stdio.h>
#include "lle/ESChecksum.h"
#include "ee/EEGraphicObject.h"
#include "ee/EEDataPreLoading.h"
#include "ee/EEWheel.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUnitPicker.h"
#include "ee/EEAEManager.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEGhostUnit.h"
#include <mbstring.h>
#include "GEWindow.h"
#include "lle/GERhombus.h"
#include "lle/GEBitmap.h"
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
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/UIHotKey.h"
#include "lle/UIIMECandidate.h"
#include "lle/UIButton.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "lle/UITextLabel.h"
#include "ee/EEUIFMGMainGroup.h"
#include "ee/EEUnitBehavior.h"
#include "ee/EEFormation.h"
#include "ee/EEUICUnitIconBar.h"
#include "ee/EEUIFMGStatusBox.h"
#include "ee/EEUIFMGStatusButton.h"
#include "ee/EEUIEMGHotKeyStatusButton.h"
#include "ee/EECivilization.h"
#include "lle/GEFont.h"
#include "lle/GEText.h"
#include "lle/UIScrollBar.h"
#include "lle/UIListBox.h"
#include "lle/UILBString.h"
#include "ee/EECBUIListBox.h"
#include "ee/EECivilizationManager.h"
#include "ee/EEGameVariant.h"
#include <string.h>
#include <typeinfo>
#include <functional>
#include "lle/GEBoundingBox.h"
#include "lle/GEModel.h"
#include "lle/UReferenceCounter.h"
#include "lle/LowLevelEngineCore.h"
#include "ee/EEMathInline.h"
#include "ee/EETileCoordinate.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EESoundObject.h"
#include "ee/EEGameSound.h"
#include "ee/AStarGraphableObjectBase.h"
#include "ee/EEAIAStarStorage.h"
#include "ee/EEAIAStarFastStorage.h"
#include "ee/EEAIAStarBoundedStorage.h"
#include "ee/EEAIAStarGraphStorage.h"
#include "ee/EEAIAStarGoalBase.h"
#include "ee/EEAIAStarGraphGoalBase.h"
#include "ee/EEAIPathGoalModifierBase.h"
#include "ee/EEAIBoundedPathGoalModifierBase.h"
#include "ee/EEAIAStarPathfindingGoalBase.h"
#include "ee/EEAIAStarBoundedPathGoal.h"
#include "ee/EECPILocation.h"
#include "ee/EECPAttackSubGroup.h"
#include "ee/EEAIAStarPathGraphGoal.h"
#include "ee/EEAIPathSector.h"
#include "ee/EEAIPathSubSector.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAIPathGoalModifiers.h"
#include "ee/EEPathManager.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EECalamityClass.h"
#include "ee/EEUCAmbient.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCBasicPriest.h"
#include "ee/EEDebugTrace.h"
#include "ee/EERandomMapClass.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEEffectManager.h"
#include "ee/EEFOFindNewTargetNearOldTarget.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEFOLocationScreenBase.h"
#include "ee/EEAIUnitTargetingTable.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEUnitCollector.h"
#include "ee/EEModManager.h"
#include "ee/EEAIForest.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEUGLoadGarrison.h"
#include "ee/EEUGLoadTransport.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEUCBasicCitizen.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

extern "C" int airport_strip(int x, int y, ivec2 *q);

static long AirportFitsPieceSize(unsigned long inUnitType)
{
    EEUnitClass* theClass = inUnitType < gUnitClassTableSize ? gUnitClassTable[inUnitType] : NULL;
    return theClass != NULL && theClass->mTileSize > 0 ? theClass->mTileSize : 1;
}

extern "C" int airport_fits(ee_player *pl, int x, int y)
{
    ivec2 thePieces[3];
    EEPlayer* thePlayer = layer::obj<EEPlayer>(pl);
    long theRunwaySize = AirportFitsPieceSize(kUnitTypeAirportRunway);
    long theHangarSize = AirportFitsPieceSize(kUnitTypeAirport);
    int theCount = airport_strip(x, y, thePieces);
    if (theCount == 0 || !EEPlayerBlockTakes(thePlayer, kUnitTypeAirport, layer::as<long>(x), layer::as<long>(y),
                                             theHangarSize, theHangarSize, 0))
        return 0;
    for (int j = 0; j < theCount; j++) {
        if (!EEPlayerBlockTakes(thePlayer, kUnitTypeAirportRunway, layer::as<long>(thePieces[j].x),
                                layer::as<long>(thePieces[j].y), theRunwaySize, theRunwaySize, 0))
            return 0;
    }
    return 1;
}

static int AirportStripPieceSize(unsigned long inUnitType)
{
    EEUnitClass* theClass = inUnitType < gUnitClassTableSize ? gUnitClassTable[inUnitType] : NULL;
    return theClass != NULL && theClass->mTileSize > 0 ? layer::as<int>(theClass->mTileSize) : 1;
}

extern "C" int airport_strip(int x, int y, ivec2 *q)
{
    int theSize = AirportStripPieceSize(kUnitTypeAirportRunway);
    long theFacing = EEGetFacingQuarter(layer::as<long>(x), layer::as<long>(y));
    if (theFacing < 0 || theFacing > 3)
        return 0;
    for (int j = 1; j <= 3; j++) {
        q[j - 1].x = x + (theFacing == 2 ? theSize * j : theFacing == 3 ? -theSize * j : 0);
        q[j - 1].y = y + (theFacing == 0 ? theSize * j : theFacing == 1 ? -theSize * j : 0);
    }
    return 3;
}

extern "C" char can_build(ee_player *pl, int type)
{
    return layer::obj<EEPlayer>(pl)->CanProduceUnitType(layer::as<long>(type), 0x20, NULL) ? 1 : 0;
}

extern "C" char can_place_area(ee_player *pl, int type, int x, int y, int size)
{
    return EEPlayerBlockTakes(layer::obj<EEPlayer>(pl), layer::as<long>(type), layer::as<long>(x), layer::as<long>(y),
                              layer::as<long>(size), layer::as<long>(size), 0) ? 1 : 0;
}

extern "C" int game_unit_limit(ee_player *pl)
{
    // EEPlayer's own text, not the computer player's override
    return layer::as<int>(layer::obj<EEPlayer>(pl)->EEPlayer::GetPopulationLimit(0));
}

extern "C" char has_civ_power(void *powers, void *player, int power)
{
    (void)powers;
    std::vector<unsigned short>& theUpgrades = layer::obj<EEPlayer>(player)->mCivilization.GetPurchasedUpgrades();
    for (size_t i = 0; i < theUpgrades.size(); i++) {
        unsigned long theCategory = 0;
        unsigned long theIndex = 0;
        gCivilizationManager.SplitAttribute(theUpgrades[i], &theCategory, &theIndex);
        if (theIndex == static_cast<unsigned long>(power))
            return 1;
    }
    return 0;
}

extern "C" int is_airport_type(int type)
{
    return type == kUnitTypeAirport;
}

// over: EEPlayer::CreditKill
extern "C" { typedef void (*kill_credit_hook)(ee_player *, ee_unit *, int, int); }
static kill_credit_hook sKillCredit;
extern "C" int patch_kill_stat(kill_credit_hook observe)
{
    if (!observe || (sKillCredit && sKillCredit != observe))
        return 0;
    sKillCredit = observe;
    return 1;
}

extern "C" void (*sNext_kill_credit)(EEPlayer*, EEUnit*, long) __asm__(EE_MOD_DECORATED("?CreditKill@EEPlayer@@QEAAXPEAVEEUnit@@J@Z$next", AGE_NEXT_kill_credit));

void EEPlayer::CreditKill(EEUnit* inVictim, long inSeries)
{
    if (sKillCredit && inVictim && (inSeries == 2 || inSeries == 3))
        sKillCredit(layer::as<ee_player *>(this), layer::as<ee_unit *>(inVictim), static_cast<int>(inSeries), 1);
    sNext_kill_credit(this, inVictim, inSeries);
}

// over: EEPlayer::AddGatheredResource
// The host credits a load or mining yield through this entry before virtual AddResource.
// A share is a transfer and uses AddResource directly, even when its recipient has a treaty.
extern "C" { typedef int (*gathered_resource_hook)(ee_player *, int, int); }
static gathered_resource_hook sShareTaken;
extern "C" int patch_gathered_resource(gathered_resource_hook share)
{
    sShareTaken = share;
    return share != NULL;
}

extern "C" void (*sNext_gathered_resource)(EEPlayer*, long, long) __asm__(EE_MOD_DECORATED("?AddGatheredResource@EEPlayer@@QEAAXJJ@Z$next", AGE_NEXT_gathered_resource));

void EEPlayer::AddGatheredResource(long inIndex, long inAmount)
{
    if (sShareTaken != NULL && inIndex >= kResourceFood && inIndex <= kResourceIron && inAmount > 0 && inAmount <= INT_MAX)
        inAmount = sShareTaken(layer::as<ee_player *>(this), static_cast<int>(inIndex), static_cast<int>(inAmount));
    sNext_gathered_resource(this, inIndex, inAmount);
}

extern "C" void player_stock_add(ee_player *player, int resource, int amount)
{
    layer::obj<EEPlayer>(player)->AddResource(resource, amount);
}

extern "C" float player_get_tribute_fee(const ee_player *player)
{
    return layer::obj<EEPlayer>(player)->GetTributeFee();
}

// over: EEComputerPlayer::AddResource
// EEComputerPlayer::AddResource: his patch_cp_add_resource (hook_add_resource, a computer player's income booked)
extern "C" { typedef void (*cp_add_resource_hook)(ee_player *, int, int); }
static cp_add_resource_hook sHook_cp_add_resource;
extern "C" int patch_cp_add_resource(cp_add_resource_hook h) { sHook_cp_add_resource = h; return 1; }
extern "C" void (*sNext_cp_add_resource)(EEComputerPlayer*, long, long) __asm__(EE_MOD_DECORATED("?AddResource@EEComputerPlayer@@UEAAXJJ@Z$next", "_ZN16EEComputerPlayer11AddResourceEll$next"));

// serves his hook_add_resource: EEComputerPlayer's own slot
void EEComputerPlayer::AddResource(long inIndex, long inAmount)
{
    if (sHook_cp_add_resource == NULL || inAmount < INT_MIN || inAmount > INT_MAX) {
        sNext_cp_add_resource(this, inIndex, inAmount);
        return;
    }
    sHook_cp_add_resource(layer::as<ee_player *>(this), static_cast<int>(inIndex), static_cast<int>(inAmount));
}

// "the original" his hook_add_resource calls (the function underneath)
extern "C" void player_add_resource(ee_player *player, int type, int amount)
{
    sNext_cp_add_resource(layer::obj<EEComputerPlayer>(player), type, amount);
}

// over: EEComputerPlayer::Pay
// EEComputerPlayer::Pay: his patch_cp_pay (hook_pay, dll/ai/econ.c:887)
extern "C" { typedef void (*cp_pay_hook)(ee_player *, void *, int, int); }
static cp_pay_hook sHook_cp_pay;
extern "C" int patch_cp_pay(cp_pay_hook h) { sHook_cp_pay = h; return 1; }
extern "C" void (*sNext_cp_pay)(EEComputerPlayer*, EETechnology*, long, float) __asm__(EE_MOD_DECORATED("?Pay@EEComputerPlayer@@UEAAXPEAVEETechTreeNode@@JM@Z$next", "_ZN16EEComputerPlayer3PayEP14EETechTreeNodelf$next"));

static_assert(sizeof(int) == sizeof(float), "his third argument carries the float's bits");

// his c is the 32-bit image of our fraction, handed through unchanged
void EEComputerPlayer::Pay(EETechnology* inTechnology, long inUnitType, float inFraction)
{
    if (sHook_cp_pay == NULL) {
        sNext_cp_pay(this, inTechnology, inUnitType, inFraction);
        return;
    }
    int theFractionBits;
    std::memcpy(&theFractionBits, &inFraction, sizeof(theFractionBits));
    sHook_cp_pay(layer::as<ee_player *>(this), layer::as<void *>(inTechnology), static_cast<int>(inUnitType), theFractionBits);
}

// the original his hook calls
extern "C" void player_pay(ee_player *player, void *what, int b, int c)
{
    float theFraction;
    std::memcpy(&theFraction, &c, sizeof(theFraction));
    sNext_cp_pay(layer::obj<EEComputerPlayer>(player), layer::obj<EETechnology>(what), static_cast<long>(b), theFraction);
}

// over: EEComputerPlayer::Update
// EEComputerPlayer::Update: his patch_cp_update (hook_cp_update, dll/engine/scenario_ai.c:18)
extern "C" { typedef void (*cp_update_hook)(ee_player *, uint32_t); }
static cp_update_hook sHook_cp_update;
extern "C" int patch_cp_update(cp_update_hook h) { sHook_cp_update = h; return 1; }
extern "C" void (*sNext_cp_update)(EEComputerPlayer*, unsigned long) __asm__(EE_MOD_DECORATED("?Update@EEComputerPlayer@@QEAAXK@Z$next", "_ZN16EEComputerPlayer6UpdateEm$next"));
// how deep the calling thread is inside the function underneath Update: for an override of a function Update calls
// that must act only there (his patch_cp_explore_all: RTSMap::ExploreUnseen has two other callers)
thread_local int gLayerComputerPlayerUpdateDepth;
static void UpdateUnderneath(EEComputerPlayer* inPlayer, unsigned long inTime)
{
    gLayerComputerPlayerUpdateDepth++;
    sNext_cp_update(inPlayer, inTime);
    gLayerComputerPlayerUpdateDepth--;
}
void EEComputerPlayer::Update(unsigned long inTime)
{
    if (sHook_cp_update == NULL) {
        UpdateUnderneath(this, inTime);
        return;
    }
    sHook_cp_update(layer::as<ee_player *>(this), layer::give<uint32_t>(inTime));
}
// "the original" his hook calls (scenario_ai.c:24): the function underneath, never the override
extern "C" void player_update(ee_player *o, uint32_t now) { UpdateUnderneath(layer::obj<EEComputerPlayer>(o), layer::arg(now)); }

// over: EEMakeBuilding
// over: EECPResourceManager::BuildSettlementFor
// EEMakeBuilding: his patch_place_building. His two call sites are EEMBuildUnit::Execute and
// EECPBuildManager::StartBuilding; the third caller of ours, EECPResourceManager::BuildSettlementFor (the AI's town
// center), is not his site and is counted on the stack so that its call goes to the function underneath.
extern "C" { typedef ee_unit *(*place_building_hook)(ee_player *, int, int, int); }
static place_building_hook sHook_place_building;
static thread_local long tInBuildSettlementFor;
extern "C" int patch_place_building(place_building_hook h, int *of) { sHook_place_building = h; if (of != NULL) *of += 2; return 2; }
extern "C" EEUnit* (*sNext_place_building)(EEPlayer*, long, long, long) __asm__(EE_MOD_DECORATED("?EEMakeBuilding@@YAPEAVEEUnit@@PEAVEEPlayer@@JJJ@Z$next", "_Z14EEMakeBuildingP8EEPlayerlll$next"));
extern "C" bool (*sNext_build_settlement_for)(EECPResourceManager*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?BuildSettlementFor@EECPResourceManager@@QEAA_NPEAVEEComplexUnit@@@Z$next", "_ZN19EECPResourceManager18BuildSettlementForEP13EEComplexUnit$next"));

// Keep the build-placement exclusion active for the entire chain, including the selection guard.
extern "C" { typedef char (*dropoff_hook)(void*, ee_unit*); }
static dropoff_hook sDropoff;
extern "C" int patch_dropoff_check(dropoff_hook hook) { sDropoff = hook; return hook != nullptr; }
extern "C" char dropoff_check(void *self, ee_unit *unit)
{
    return sNext_build_settlement_for(layer::obj<EECPResourceManager>(self), layer::obj<EEComplexUnit>(unit));
}
bool EECPResourceManager::BuildSettlementFor(EEComplexUnit* inUnit)
{
    tInBuildSettlementFor++;
    bool theResult = sDropoff ? sDropoff(this, layer::as<ee_unit*>(inUnit)) != 0
                              : sNext_build_settlement_for(this, inUnit);
    tInBuildSettlementFor--;
    return theResult;
}

// his hook_place_building
EEUnit* EEMakeBuilding(EEPlayer* inPlayer, long inUnitType, long inX, long inY)
{
    if (sHook_place_building == NULL || tInBuildSettlementFor > 0)
        return sNext_place_building(inPlayer, inUnitType, inX, inY);
    return layer::as<EEUnit*>(sHook_place_building(layer::as<ee_player *>(inPlayer), layer::give<int>(inUnitType), layer::give<int>(inX), layer::give<int>(inY)));
}
extern "C" ee_unit *place_foundation(ee_player *pl, int type, int x, int y) { return layer::as<ee_unit *>(sNext_place_building(layer::arg(pl), layer::arg(type), layer::arg(x), layer::arg(y))); }

// over: EEComputerPlayer::WorkOutPopulation
// EEComputerPlayer::WorkOutPopulation: his patch_pop_cap (hook_pop_cap, the population cap that follows the humans)
extern "C" { typedef void (*player_update_pop_cap_fn)(ee_player *); }
static player_update_pop_cap_fn sHook_pop_cap;
// his three call sites are our three callers: all of them hooked
extern "C" int patch_pop_cap(player_update_pop_cap_fn h, int *of)
{
    sHook_pop_cap = h;
    if (of != NULL)
        *of += 3;
    return 3;
}
extern "C" void (*sNext_pop_cap)(EEComputerPlayer*) __asm__(EE_MOD_DECORATED("?WorkOutPopulation@EEComputerPlayer@@QEAAXXZ$next", "_ZN16EEComputerPlayer17WorkOutPopulationEv$next"));

// serves his hook_pop_cap
void EEComputerPlayer::WorkOutPopulation()
{
    if (sHook_pop_cap == NULL) {
        sNext_pop_cap(this);
        return;
    }
    sHook_pop_cap(layer::as<ee_player *>(this));
}

// "the original" his hook_pop_cap calls (the function underneath)
extern "C" void player_update_pop_cap(ee_player *player)
{
    sNext_pop_cap(layer::obj<EEComputerPlayer>(player));
}

extern "C" void player_adopt(ee_player *player, int ids, char refresh)
{
    layer::obj<EEPlayer>(player)->AddPendingUnits(static_cast<unsigned char>(ids) != 0, refresh != 0);
}

extern "C" void player_call_off_attacks(ee_player *player, ee_player *target, int flag)
{
    layer::obj<EEComputerPlayer>(player)->EEComputerPlayer::NoticeTargetPlayer(layer::obj<EEPlayer>(target), static_cast<unsigned char>(flag) != 0);
}

extern "C" char player_can_have(ee_player *player, int tech, int flags, int p3, char pay, int p5, int p6)
{
    // p6 is where the reason text would go: an int cannot carry that pointer, and his caller passes 0
    (void)p6;
    return layer::obj<EEPlayer>(player)->CanProduce(static_cast<long>(tech), static_cast<long>(flags), static_cast<long>(p3), pay != 0, static_cast<long>(p5), NULL) ? 1 : 0;
}

extern "C" uint8_t player_get_chat_to_player(const ee_player *pl, int i)
{
    return layer::obj<EEPlayer>(pl)->mSendChatMessage[i] ? 1 : 0;
}

extern "C" ee_herd **player_get_herds_begin(const ee_player *o)
{
    return reinterpret_cast<ee_herd **>(layer::obj<EEPlayer>(o)->mHerds.data());
}

extern "C" ee_herd **player_get_herds_end(const ee_player *o)
{
    EEPlayer* thePlayer = layer::obj<EEPlayer>(o);
    return reinterpret_cast<ee_herd **>(thePlayer->mHerds.data() + thePlayer->mHerds.size());
}

extern "C" uint8_t *player_get_list_begin(const ee_player *o)
{
    return reinterpret_cast<uint8_t *>(layer::obj<EEPlayer>(o)->mPendingUnits.data());
}

extern "C" uint8_t *player_get_list_end(const ee_player *o)
{
    EEPlayer* thePlayer = layer::obj<EEPlayer>(o);
    return reinterpret_cast<uint8_t *>(thePlayer->mPendingUnits.data() + thePlayer->mPendingUnits.size());
}

extern "C" int player_get_stance(const ee_player *pl, int i)
{
    return layer::as<int>(layer::obj<EEPlayer>(pl)->mEnemies[i]);
}

extern "C" uint8_t player_get_toggle(const ee_player *pl, int i)
{
    // the bytes +0xf44 .. +0xf55, in order
    static bool EEComputerPlayer::* const kToggles[18] = {
        &EEComputerPlayer::mCanAttack, &EEComputerPlayer::mIsStarted, &EEComputerPlayer::mIsEnableTimeSet,
        &EEComputerPlayer::mCitizenDamaged, &EEComputerPlayer::mBuildingDamaged, &EEComputerPlayer::mActive,
        &EEComputerPlayer::mUsesFishing, &EEComputerPlayer::mIsCheating, &EEComputerPlayer::mCanBuild,
        &EEComputerPlayer::mCanExplore, &EEComputerPlayer::mBF4E, &EEComputerPlayer::mCanGather,
        &EEComputerPlayer::mCanDefend, &EEComputerPlayer::mIsCitizenPercentageSet, &EEComputerPlayer::mIgnoreOthers,
        &EEComputerPlayer::mReplaceOnLoad, &EEComputerPlayer::mRegroupPending, &EEComputerPlayer::mAttackStarted
    };
    if (i < 0 || i >= 18) return 0;
    return layer::obj<EEComputerPlayer>(pl)->*kToggles[i] ? 1 : 0;
}

extern "C" ee_zone **player_get_zones_begin(const ee_player *o)
{
    EEComputerPlayer* thePlayer = static_cast<EEComputerPlayer*>(layer::obj<EEPlayer>(o));
    return reinterpret_cast<ee_zone **>(thePlayer->mResourceCenters.data());
}

extern "C" ee_zone **player_get_zones_end(const ee_player *o)
{
    EEComputerPlayer* thePlayer = static_cast<EEComputerPlayer*>(layer::obj<EEPlayer>(o));
    return reinterpret_cast<ee_zone **>(thePlayer->mResourceCenters.data() + thePlayer->mResourceCenters.size());
}

extern "C" char player_is_human(ee_player *pl)
{
    return layer::obj<EEPlayer>(pl)->IsHuman() ? 1 : 0;
}

extern "C" ee_player *player_of_stats(ee_player_stats *s)
{
    // the player that holds these statistics; NULL when they are no player's
    for (unsigned long i = 0; i < gWorld.mNumPlayers; i++) {
        EEPlayer* thePlayer = gWorld.mPlayers[i];
        if (thePlayer != NULL && &thePlayer->mSavedGroups == layer::obj<EEPlayerStatistics>(s))
            return layer::as<ee_player *>(thePlayer);
    }
    return NULL;
}

extern "C" void player_set_chat_to_player(ee_player *pl, int i, uint8_t v)
{
    layer::obj<EEPlayer>(pl)->mSendChatMessage[i] = v != 0;
}

extern "C" ee_unit_stats **type_stats(ee_player *pl, int type)
{
    std::vector<EEUnitClassUpgrade*>& theUpgrades = layer::obj<EEPlayer>(pl)->mUnitClassUpgrades;
    return layer::as<ee_unit_stats **>(theUpgrades.data() + type);
}

extern "C" unsigned type_stats_count(ee_player *pl)
{
    return layer::as<unsigned>(layer::obj<EEPlayer>(pl)->mUnitClassUpgrades.size());
}

extern "C" uint8_t **type_stats_game(void *p1, int p2) {
    // the world's ghost units: the only vector his in-scope callers pass
    std::vector<EEGhostUnit*>* theVector = layer::obj<std::vector<EEGhostUnit*> >(p1);
    return layer::as<uint8_t**>(&(*theVector)[layer::as<size_t>(p2)]);
}

extern "C" int unit_limit(ee_player *pl)
{
    return layer::as<int>(layer::obj<EEPlayer>(pl)->GetPopulationLimit(0));
}

extern "C" uint32_t vector_size(void *p1) {
    // the world's ghost units: the only vector his in-scope callers pass
    return layer::as<uint32_t>(layer::obj<std::vector<EEGhostUnit*> >(p1)->size());
}

// his statistics series k (dll/ai/armies.c ar_stat, attack.c's "# battle"): its points, 8-byte {value, time} records as
// retail's (he reads the last one's first dword; two 8-byte longs on Linux and macOS, dll/game/world.c
// STAT_POINT_BYTES); NULL past the 31 series
static_assert(sizeof(EEStatisticsPoint) == 2 * sizeof(long), "his series records are STAT_POINT_BYTES");
extern "C" uint8_t *player_stats_get_begin(const ee_player_stats *st, int k)
{
    EEPlayerStatistics* theStats = layer::obj<EEPlayerStatistics>(st);
    const int theCount = static_cast<int>(sizeof(theStats->mSeries) / sizeof(theStats->mSeries[0]));
    return k >= 0 && k < theCount ? reinterpret_cast<uint8_t *>(theStats->mSeries[k].mPoints.data()) : NULL;
}

// the end of player_stats_get_begin's series
extern "C" uint8_t *player_stats_get_end(const ee_player_stats *st, int k)
{
    EEPlayerStatistics* theStats = layer::obj<EEPlayerStatistics>(st);
    const int theCount = static_cast<int>(sizeof(theStats->mSeries) / sizeof(theStats->mSeries[0]));
    if (k < 0 || k >= theCount)
        return NULL;
    std::vector<EEStatisticsPoint>& thePoints = theStats->mSeries[k].mPoints;
    return reinterpret_cast<uint8_t *>(thePoints.data() + thePoints.size());
}

// his selection (game/api/messages.c msg_as_select / msg_as_end): his own { NULL, first, end } of unit ids, as the
// layer's select message reads it; the game's SelectUnits takes them as a vector of longs
extern "C" void player_select(ee_player *player, void *selection)
{
    const uint32_t* const* theParts = static_cast<const uint32_t* const*>(selection);
    std::vector<long> theIDs;
    if (theParts != NULL && theParts[1] != NULL)
        for (const uint32_t* p = theParts[1]; p != theParts[2]; ++p)
            theIDs.push_back(static_cast<long>(static_cast<int32_t>(*p)));
    layer::obj<EEPlayer>(player)->SelectUnits(theIDs);
}

// his player_get_selected_group: the player's selected group (an EESelectedGroup) as his opaque handle, which his
// code only hands back to group_count and group_get (dll/engine/select.c, godmode.c) - his spec types it int*, an
// address here, never a number his code steps through
extern "C" int *player_get_selected_group(const ee_player *o)
{
    return reinterpret_cast<int *>(layer::obj<EEPlayer>(o)->mActiveGroup);
}

// his flare_add: a flare on the minimap at his tile (int[2]), which OpenEE64's AddEvent takes as a point of longs -
// copied in, 8-byte longs on Linux and macOS
extern "C" void flare_add(void *flares, int *tile, int kind, ee_player *pl, int p5, int p6)
{
    if (tile == NULL)
        return;
    U2DPoint<long> theTile;
    theTile.mX = tile[0];
    theTile.mY = tile[1];
    layer::obj<EEPPlayerEventList>(flares)->EEPPlayerEventList::AddEvent(theTile, kind, layer::obj<EEPlayer>(pl), p5,
                                                                         p6 != 0);
}

// over: EESelectClickedUnit
// Only the click message enters this adapter. Internal selections do not switch the active player.
extern "C" { typedef void (*click_hook)(ee_player*, uint32_t, uint8_t, uint8_t); }
static click_hook sClick;
extern "C" int patch_select_unit(click_hook hook) { sClick = hook; return hook != nullptr; }
extern "C" void (*sNext_click_unit)(EEPlayer*, unsigned long, bool, bool)
    __asm__(EE_MOD_DECORATED("?EESelectClickedUnit@@YAXPEAVEEPlayer@@K_N1@Z$next", AGE_NEXT_click_unit));
void EESelectClickedUnit(EEPlayer* inPlayer, unsigned long inID, bool inCheckFog, bool inClear)
{
    if (!sClick || inID > UINT32_MAX)
        return sNext_click_unit(inPlayer, inID, inCheckFog, inClear);
    sClick(layer::as<ee_player*>(inPlayer), static_cast<uint32_t>(inID), inCheckFog, inClear);
}
extern "C" void player_select_unit(ee_player *player, uint32_t id, uint8_t fog, uint8_t clear)
{
    sNext_click_unit(layer::obj<EEPlayer>(player), id, fog != 0, clear != 0);
}

// over: EEDiscardOrderSelection
extern "C" { typedef void (*discard_hook)(ee_player*); }
static discard_hook sDiscard;
extern "C" int patch_order_discard(discard_hook hook, int *of)
{
    if (of) *of += 2;
    sDiscard = hook;
    return hook ? 2 : 0;
}
extern "C" void (*sNext_discard_order)(EEPlayer*)
    __asm__(EE_MOD_DECORATED("?EEDiscardOrderSelection@@YAXPEAVEEPlayer@@@Z$next", AGE_NEXT_discard_order));
void EEDiscardOrderSelection(EEPlayer* inPlayer)
{
    if (sDiscard) sDiscard(layer::as<ee_player*>(inPlayer));
    else sNext_discard_order(inPlayer);
}
extern "C" void player_unselect_all(ee_player *player)
{
    sNext_discard_order(layer::obj<EEPlayer>(player));
}

// over: EECanShowCommands
// Preserve the game's answer for human players. Only the command panel can request the additional buttons.
extern "C" { typedef char (*panel_human_hook)(ee_player*); }
static panel_human_hook sPanelHuman;
extern "C" int patch_cp_is_human(panel_human_hook hook) { sPanelHuman = hook; return hook != nullptr; }
extern "C" bool (*sNext_panel_commands)(EEPlayer*)
    __asm__(EE_MOD_DECORATED("?EECanShowCommands@@YA_NPEAVEEPlayer@@@Z$next", AGE_NEXT_panel_commands));
bool EECanShowCommands(EEPlayer* inPlayer)
{
    return sNext_panel_commands(inPlayer) || (sPanelHuman && sPanelHuman(layer::as<ee_player*>(inPlayer)));
}

extern "C" void ui_panel_again(void)
{
    auto* form = gUIManager ? dynamic_cast<EEUIFMainGame*>(gUIManager->GetCurrentForm()) : nullptr;
    if (form && form->mGroups[0]) form->mGroups[0]->Reset();
}

// Civ powers live in the same purchased-upgrades vector that the AoC module queries and saves.
// Erase in order only at the end of the tick, outside the upgrade traversal.
extern "C" unsigned native_remove_attributes(ee_player *player, int (*matches)(int))
{
    auto& upgrades = layer::obj<EEPlayer>(player)->mCivilization.GetPurchasedUpgrades();
    auto end = std::remove_if(upgrades.begin(), upgrades.end(), matches);
    auto removed = static_cast<unsigned>(upgrades.end() - end);
    upgrades.erase(end, upgrades.end());
    return removed;
}

// The harness changes only the seven direct AI switches. Changing Active would also
// have to tear down or construct managers, as EESMEffect::SetAIToggle does.
extern "C" int native_test_computer(ee_player *player)
{
    return dynamic_cast<EEComputerPlayer*>(layer::obj<EEPlayer>(player)) != nullptr;
}

extern "C" int player_set_ai_toggle(ee_player *pl, int t, int on)
{
    auto* player = dynamic_cast<EEComputerPlayer*>(layer::obj<EEPlayer>(pl));
    if (!player) return 0;
    const bool value = on != 0;
    switch (t) {
    case SM_AIT_CHEAT: player->SetIsCheating(value); break;
    case SM_AIT_ATTACK: player->SetCanAttack(value); break;
    case SM_AIT_DEFEND: player->SetCanDefend(value); break;
    case SM_AIT_BUILD_REPAIR: player->SetCanBuild(value); break;
    case SM_AIT_EXPLORE: player->SetCanExplore(value); break;
    case SM_AIT_IGNORE: player->SetIgnoreOthers(value); break;
    case SM_AIT_GATHER: player->SetCanGather(value); break;
    default: return 0;
    }
    return 1;
}

extern "C" void set_diplomacy(ee_player *a, ee_player *b, int stance, int flag)
{
    // Current test callers all request the no-map form. Never cast a retail int to a pointer.
    layer::obj<EEPlayer>(a)->SetDiplomaticStance(layer::obj<EEPlayer>(b), stance, flag ? gWorld.mMap : nullptr);
}

extern "C" int tech_data_get_requires(const ee_tech_data *o, int i)
{
    const auto& required = layer::obj<RTSTechTreeNodeData>(o)->mPrerequisites;
    return i >= 0 && static_cast<size_t>(i) < required.size() ? static_cast<int>(required[i]) : 0;
}
