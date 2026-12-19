// Age of AI on OpenEE64: the names of his game/api/attack.c (and gen/attack.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <typeinfo>
#include <vector>
#include <map>
#include <deque>
#include <algorithm>
#include <functional>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GE3DLine.h"
#include "lle/GEViewport.h"
#include "lle/GETransformation.h"
#include "lle/GEPhysicalModel.h"
#include "lle/GEBoundingBox.h"
#include "lle/GEModel.h"
#include "lle/GETerrainMesh.h"
#include "lle/FSFile.h"
#include "lle/SESoundManager.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "lle/U2DPoint.h"
#include "lle/U2DRectangle.h"
#include "lle/U2DSparseArray.h"
#include "lle/U2DPolygon.h"
#include "lle/UResourceFile.h"
#include "lle/USingleton.h"
#include "lle/UReferenceCounter.h"
#include "lle/LowLevelEngineCore.h"
#include "lle/GESurface.h"
#include "lle/GETextureManager.h"
#include "lle/GETexture.h"
#include "GEWindow.h"
#include "lle/GEScreen.h"
#include "lle/GEVertexArray.h"
#include "lle/GERasterizer.h"
#include "lle/GERhombus.h"
#include "lle/UIControl.h"
#include "lle/UIEvent.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "ee/EmpireEarth.h"
#include "ee/EEMathInline.h"
#include "ee/EEPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEMap.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EETileCoordinate.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"
#include "ee/EEPhysics.h"
#include "ee/EEPhysicsModel.h"
#include "ee/EEMedia.h"
#include "ee/EEGraphicObject.h"
#include "ee/EESoundObject.h"
#include "ee/EEGameSound.h"
#include "ee/EEAirTrafficControl.h"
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
#include "ee/EEAIArea.h"
#include "ee/EEAIPathArea.h"
#include "ee/EEAIContinent.h"
#include "ee/EEAIContinentManager.h"
#include "ee/EEAIPathGoalModifiers.h"
#include "ee/EEPathManager.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGAttackUnit.h"
#include "ee/EEUGGather.h"
#include "ee/EEUGBuildRepair.h"
#include "ee/EEUGCastCalamity.h"
#include "ee/EECalamityManager.h"
#include "ee/EECalamityClass.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUCAmbient.h"
#include "ee/EEUCTransport.h"
#include "ee/EEUCAirplane.h"
#include "ee/EEUCBasicPriest.h"
#include "ee/EEDebugTrace.h"
#include "ee/EEGameVariant.h"
#include "ee/EERandomMapClass.h"
#include "ee/EEGhostUnit.h"
#include "ee/EECivilizationManager.h"
#include "ee/EEUnitSetManager.h"
#include "ee/UReferenceContainer.h"
#include "ee/EEAreaEffectTemplate.h"
#include "ee/EEAreaEffect.h"
#include "ee/EEUUUnitFunctor.h"
#include "ee/EEDoppelgangerManager.h"
#include "ee/EEEffectManager.h"
#include "ee/EEGraphicEffect.h"
#include "ee/EEMessage.h"
#include "ee/EECommunications.h"
#include "ee/EEAreaUtilities.h"
#include "ee/EEFOFindNewTargetNearOldTarget.h"
#include "ee/EEUIManager.h"
#include "ee/EEUIFScenarioEditor.h"
#include "ee/EEUIFSEMainGroup.h"
#include "ee/EESEUnit.h"
#include "ee/EEUnitUtilities.h"
#include "ee/EEFOLocationScreenBase.h"
#include "ee/EEAIUnitTargetingTable.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEAutoPathRequest.h"
#include "ee/EEMapDimensions.h"
#include "ee/EEAIRandom.h"
#include "ee/EEUserInterface.h"
#include "ee/EEUnitCollector.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModEvents.h"
#include "ee/EEModManager.h"
#include "ee/EEModOverride.h"
#include <iterator>
#include "ee/EEUnitUtilities.h"
#include <set>
#include "ee/EEAIChokePoint.h"
#include "ee/EEAIForest.h"
#include "ee/EEAIHill.h"
#include "ee/EEAIRectangleArea.h"
#include "ee/EETown.h"
#include "ee/EECPAGTask.h"
#include "ee/EECPAttackGroup.h"
#include "ee/EECPUnitRequirement.h"
#include "ee/EECPCombatStrategy.h"
#include "ee/EECPAttackCommander.h"
#include "lle/FSRestorable.h"
#include "lle/UMemoryPool.h"
#include "ee/EEGlobalConstants.h"
#include "ee/EECPAGOrder.h"
#include "ee/EECPASTargetUnit.h"
#include "ee/EECPAttackSubGroupUnit.h"
#include "ee/EECPASGLand.h"
#include "ee/EECPASGSea.h"
#include "ee/EECPASGAir.h"
#include "ee/EECPASGHelicopter.h"
#include "ee/EECPASGSubmarine.h"
#include "ee/EECPASGTransport.h"
#include "ee/EECPASGSeaTransport.h"
#include "ee/EECPASGAirTransport.h"
#include "ee/EECPASGUAirBomber.h"
#include "ee/EECPASGUAircraftCarrier.h"
#include "ee/EECPASGUAirFighter.h"
#include "ee/EECPASGUTransport.h"
#include "ee/EECPASGUSea.h"
#include "ee/EECPASGUPriest.h"
#include "ee/EECPASGUMechPriest.h"
#include "ee/EECPASGUProphetCalamityAnalyzerBase.h"
#include "ee/EECPASGUProphet.h"
#include "ee/EECPASGUHero.h"
#include "ee/EECPASGUMechProphet.h"
#include "ee/EECPASGUHelicopter.h"
#include "ee/EECPCombatManager.h"
#include "ee/EECPDefenseCommander.h"
#include "ee/EECPIntelligence.h"
#include "ee/EECPUnitSelector.h"
#include "ee/EECPCivilizationManager.h"
#include "ee/EECPUnitManager.h"
#include "ee/EEAIFOUnitsToKillScoringBase.h"
#include "ee/EECPUMGatherUnitsScreenBase.h"
#include <EEAIFunctionObjects.h>
#include "ee/EEUGLocation.h"
#include "lle/GERectangle.h"
#include "ee/EECPPersonnel.h"
#include "ee/EECPAttackFormation.h"
#include "ee/EEUnitCalamityClass.h"
#include "ee/EEGroupCluster.h"
#include "ee/EETeam.h"
#include "ee/EEVictoryCondition.h"
#include "ee/EEVCWonder.h"
#include "ee/EECPBuildManager.h"
#include "ee/EECPResourceManager.h"
#include "ee/EECPMilitaryAidPackage.h"
#include "ee/EECPPlayerInteractionManager.h"
#include "ee/EEFormation.h"
#include "ee/EEGroupPathRequest.h"
#include "ee/EECalamity.h"
#include "ee/EEUGLoadTransport.h"
#include "ee/EECPAAirTargetFilters.h"
#include "ee/EECPAreaTargetCollector.h"
#include "ee/EEUnitVectorItem.h"
#include "ee/EEAEManager.h"
#include "ee/EEFleeFromLocationScreenBase.h"
#include "ee/EEAIKindIDs.h"
#include "ee/EECPASGStats.h"
#include "ee/EEUGLoadContainer.h"
#include "ee/EEUGUnloadTransport.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

// over: EEUUTargetSearch::IsCandidate
// Both automatic search loops call this same method. The C hook runs the
// original test first, then lets the formation and surrender rules veto it.
extern "C" { typedef char (*target_ok_hook)(ee_target_search *, ee_unit *); }
static target_ok_hook sHook_target_ok;
extern "C" int patch_target_ok(target_ok_hook h, int *of)
{
    if (of)
        *of += 4;
    if (!h || (sHook_target_ok && sHook_target_ok != h))
        return 0;
    sHook_target_ok = h;
    return 4;
}

extern "C" bool (*sNext_target_ok)(EEUUTargetSearch*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?IsCandidate@EEUUTargetSearch@@QEAA_NPEAVEEComplexUnit@@@Z$next", AGE_NEXT_target_ok));
bool EEUUTargetSearch::IsCandidate(EEComplexUnit* inTarget)
{
    if (!sHook_target_ok)
        return sNext_target_ok(this, inTarget);
    return sHook_target_ok(layer::as<ee_target_search *>(this), layer::as<ee_unit *>(inTarget)) != 0;
}

extern "C" char target_ok(ee_target_search *searcher, ee_unit *u)
{
    return sNext_target_ok(layer::obj<EEUUTargetSearch>(searcher), layer::obj<EEComplexUnit>(u)) ? 1 : 0;
}

extern "C" ee_unit *target_search_get_unit(const ee_target_search *o)
{
    return layer::as<ee_unit *>(layer::obj<EEUUTargetSearch>(o)->mUnit);
}

extern "C" ee_player *target_search_get_player(const ee_target_search *o)
{
    return layer::as<ee_player *>(layer::obj<EEUUTargetSearch>(o)->mPlayer);
}

// The unit-target mission in ag_launch. Let OpenEE64 own the task reference,
// strategy and vector storage, as in EESMEffect::CreateAIMilitaryGroup.
extern "C" ee_attack_group *native_launch_attack_group(ee_player *pl, const int *serials, int n,
                                                       ee_unit *target, int *ok, int *nsg)
{
    *ok = 0;
    *nsg = 0;
    if (!pl || !serials || n <= 0 || !target)
        return nullptr;
    EEComputerPlayer* player = layer::obj<EEPlayer>(pl)->mComputerPlayer;
    EECPCombatManager* combat = player ? player->mCombatManager : nullptr;
    EEComplexUnit* unit = layer::obj<EEUnit>(target)->mComplexUnit;
    if (!combat || !combat->mAttackCommander || !unit || !unit->mPlayer)
        return nullptr;

    EECPAGTask task;
    task.SetUnit(unit);
    task.mLocation.mTile = EETileLocation(unit->GetTileX(), unit->GetTileY());
    task.mPlayer = unit->mPlayer;
    task.mType = kAGTaskUnit;
    task.mMode = kAGModeCombat;
    task.mIsActive = true;

    EECPCombatStrategy strategy;
    strategy.Reset();
    strategy.mKind = 4;
    strategy.mAddFavorites = false;
    std::vector<long> ids(serials, serials + n);
    if (!combat->IsValidTask(task, strategy, ids))
        return nullptr;
    *ok = 1;
    EECPAttackGroup* group = combat->mAttackCommander->CreateGroupFromStrategy(task, strategy, ids);
    if (group)
        *nsg = static_cast<int>(group->mSubGroups.size());
    return layer::as<ee_attack_group *>(group);
}

extern "C" int attack_cmd_get_group_count(const ee_attack_cmd *ac)
{
    return layer::as<int>(layer::obj<EECPAttackCommander>(ac)->mGroups.size());
}

extern "C" uint8_t *attack_cmd_groups_at(const ee_attack_cmd *o)
{
    return reinterpret_cast<uint8_t *>(&layer::obj<EECPAttackCommander>(o)->mGroups);
}

extern "C" ee_attack_subgroup **attack_group_get_subgroups_begin(const ee_attack_group *o)
{
    return layer::as<ee_attack_subgroup **>(layer::obj<EECPAttackGroup>(o)->mSubGroups.data());
}

extern "C" ee_attack_subgroup **attack_group_get_subgroups_end(const ee_attack_group *g)
{
    std::vector<EECPAttackSubGroup*>& theSubGroups = layer::obj<EECPAttackGroup>(g)->mSubGroups;
    return layer::as<ee_attack_subgroup **>(theSubGroups.data() + theSubGroups.size());
}

extern "C" ee_asg_unit **attack_subgroup_get_units_begin(const ee_attack_subgroup *o)
{
    return layer::as<ee_asg_unit **>(layer::obj<EECPAttackSubGroup>(o)->mUnits.data());
}

extern "C" ee_asg_unit **attack_subgroup_get_units_end(const ee_attack_subgroup *o)
{
    std::vector<EECPAttackSubGroupUnit*>& theUnits = layer::obj<EECPAttackSubGroup>(o)->mUnits;
    return layer::as<ee_asg_unit **>(theUnits.data() + theUnits.size());
}

extern "C" uint32_t attack_subgroup_get_waypoints(const ee_attack_subgroup *o)
{
    return static_cast<uint32_t>(layer::obj<EECPAttackSubGroup>(o)->mPath.size());
}

extern "C" int attack_subgroup_is_land(const ee_attack_subgroup *sg)
{
    const EECPAttackSubGroup& theSubGroup = *layer::obj<EECPAttackSubGroup>(sg);
    // the class itself, as his vtable test: not one derived from it (EECPASGHelicopter)
    return typeid(theSubGroup) == typeid(EECPASGLand) ? 1 : 0;
}

extern "C" void attack_subgroup_set_units_end(ee_attack_subgroup *o, ee_asg_unit **v)
{
    std::vector<EECPAttackSubGroupUnit*>& theUnits = layer::obj<EECPAttackSubGroup>(o)->mUnits;
    EECPAttackSubGroupUnit** theEnd = layer::as<EECPAttackSubGroupUnit**>(v);
    // his way to drop the tail: the new end lies inside the vector
    if (theEnd >= theUnits.data() && theEnd <= theUnits.data() + theUnits.size())
        theUnits.resize(static_cast<size_t>(theEnd - theUnits.data()));
}

extern "C" uint8_t combat_mgr_get_att_4c(const ee_combat_mgr *am)
{
    const EECPDefenseCommander* theCommander = layer::obj<EECPCombatManager>(am)->mDefenseCommander;
    // his +0x48 is Empire Earth's offset of the flag (+0x50 in our layout)
    return theCommander != nullptr && theCommander->mEnabled ? 1 : 0;
}

extern "C" ee_task *combat_mgr_target(const ee_combat_mgr *cm, int defend, int i)
{
    EECPCombatManager* theManager = layer::obj<EECPCombatManager>(cm);
    std::vector<EECPAGTask>& theTasks = defend ? theManager->mDefendTasks : theManager->mAttackTasks;
    return layer::as<ee_task *>(theTasks.data() + i);
}

extern "C" int combat_mgr_target_count(const ee_combat_mgr *cm, int defend)
{
    const EECPCombatManager* theManager = layer::obj<EECPCombatManager>(cm);
    const std::vector<EECPAGTask>& theTasks = defend ? theManager->mDefendTasks : theManager->mAttackTasks;
    return theTasks.size() < 4096 ? layer::as<int>(theTasks.size()) : 0;
}

extern "C" unsigned group_count(void *grp)
{
    return layer::as<unsigned>(layer::obj<EEGroup>(grp)->GetNumUnits());
}

extern "C" ee_unit *group_get(void *grp, unsigned i)
{
    return layer::as<ee_unit *>(layer::obj<EEGroup>(grp)->GetUnit(layer::as<long>(i)));
}

extern "C" ivec2 location_get_tile(const ee_location *o)
{
    const EETileLocation& theTile = layer::obj<EECPILocation>(o)->mTile;
    ivec2 theResult;
    theResult.x = static_cast<int>(theTile.mX);
    theResult.y = static_cast<int>(theTile.mY);
    return theResult;
}

extern "C" void location_set_unit(ee_location *loc, int x, int y, int id)
{
    EECPILocation* theLocation = layer::obj<EECPILocation>(loc);
    theLocation->mTile.mX = layer::as<long>(x);
    theLocation->mTile.mY = layer::as<long>(y);
    theLocation->mSerial = layer::as<unsigned long>(id);
    theLocation->mType = 1;
}

// over: EECPAttackSubGroup::GiveGoal
// over: EECPASGAir::GiveGoal
// EECPAttackSubGroup::GiveGoal and EECPASGAir::GiveGoal: his patch_asg_give_goal (h: the sea transport, sea and land
// sub groups' vtables; h_air: the air sub group's)
extern "C" { typedef char (*asg_give_goal_hook)(ee_attack_subgroup *, ee_unit *, ee_goal *, int, int); }
static asg_give_goal_hook sHook_asg_give_goal;
static asg_give_goal_hook sHook_asg_air_give_goal;
// his installer counts the four vtables it patched
extern "C" int patch_asg_give_goal(asg_give_goal_hook h, asg_give_goal_hook h_air)
{
    sHook_asg_give_goal = h;
    sHook_asg_air_give_goal = h_air;
    return 4;
}
extern "C" bool (*sNext_asg_give_goal)(EECPAttackSubGroup*, EEComplexUnit*, EEUnitGoal*, bool, long) __asm__(EE_MOD_DECORATED("?GiveGoal@EECPAttackSubGroup@@UEAA_NPEAVEEComplexUnit@@PEAVEEUnitGoal@@_NJ@Z$next", "_ZN18EECPAttackSubGroup8GiveGoalEP13EEComplexUnitP10EEUnitGoalbl$next"));
extern "C" bool (*sNext_asg_air_give_goal)(EECPASGAir*, EEComplexUnit*, EEUnitGoal*, bool, long) __asm__(EE_MOD_DECORATED("?GiveGoal@EECPASGAir@@UEAA_NPEAVEEComplexUnit@@PEAVEEUnitGoal@@_NJ@Z$next", "_ZN10EECPASGAir8GiveGoalEP13EEComplexUnitP10EEUnitGoalbl$next"));

// Serves hook_asg_give_goal (landing.c): only the classes whose vtables he patches, told by the sub group's kind (land;
// sea, kinds 1 and 7; sea transport). The helicopter, submarine and Art of Conquest's space sub groups inherit this
// function too and stay the game's
bool EECPAttackSubGroup::GiveGoal(EEComplexUnit* inUnit, EEUnitGoal* inGoal, bool inKeepCurrent, long inAction)
{
    if (sHook_asg_give_goal == NULL || (this->mKind != kASGKindLand && this->mKind != kASGKindSea && this->mKind != 7
                                        && this->mKind != kASGKindSeaTransport))
        return sNext_asg_give_goal(this, inUnit, inGoal, inKeepCurrent, inAction);
    return sHook_asg_give_goal(layer::as<ee_attack_subgroup *>(this), layer::as<ee_unit *>(inUnit), layer::as<ee_goal *>(inGoal),
                               inKeepCurrent ? 1 : 0, layer::as<int>(inAction)) != 0;
}

// Serves hook_asg_air_give_goal (landing.c): the air sub group itself; the air transport sub group inherits this
// function and stays the game's
bool EECPASGAir::GiveGoal(EEComplexUnit* inUnit, EEUnitGoal* inGoal, bool inKeepCurrent, long inAction)
{
    if (sHook_asg_air_give_goal == NULL || this->mKind != kASGKindAir)
        return sNext_asg_air_give_goal(this, inUnit, inGoal, inKeepCurrent, inAction);
    return sHook_asg_air_give_goal(layer::as<ee_attack_subgroup *>(this), layer::as<ee_unit *>(inUnit), layer::as<ee_goal *>(inGoal),
                                   inKeepCurrent ? 1 : 0, layer::as<int>(inAction)) != 0;
}

// the originals his hooks call
extern "C" char attack_subgroup_give_goal(ee_attack_subgroup *attack_subgroup, ee_unit *u, ee_goal *goal, int a, int prio)
{
    return sNext_asg_give_goal(layer::obj<EECPAttackSubGroup>(attack_subgroup), layer::arg(u), layer::arg(goal), a != 0, layer::arg(prio)) ? 1 : 0;
}
extern "C" char attack_subgroup_air_give_goal(ee_attack_subgroup *attack_subgroup, ee_unit *u, ee_goal *goal, int a, int prio)
{
    return sNext_asg_air_give_goal(layer::obj<EECPASGAir>(attack_subgroup), layer::arg(u), layer::arg(goal), a != 0, layer::arg(prio)) ? 1 : 0;
}

// his hook hands its return address to this to learn whether the land sub group's boarding (his vf131, our
// EECPASGLand::BoardTransports) is the caller, where retail uses a refused goal after deleting it. Our text deletes the
// refused goal only after its last use, so a plain refusal is safe there: never that caller
extern "C" int from_land_handoff(uintptr_t ret)
{
    (void)ret;
    return 0;
}

// over: EECPASGLand::PrunePath
// EECPASGLand::PrunePath: his patch_asg_route_done (hook_asg_route_done, the land subgroups' slot 97 only)
extern "C" { typedef void (*asg_hook)(ee_attack_subgroup *); }
static asg_hook sHook_asg_route_done;
extern "C" int patch_asg_route_done(asg_hook h) { sHook_asg_route_done = h; return 1; }
extern "C" void (*sNext_asg_route_done)(EECPASGLand*) __asm__(EE_MOD_DECORATED("?PrunePath@EECPASGLand@@UEAAXXZ$next", "_ZN11EECPASGLand9PrunePathEv$next"));
void EECPASGLand::PrunePath()
{
    if (sHook_asg_route_done == NULL) {
        sNext_asg_route_done(this);
        return;
    }
    sHook_asg_route_done(layer::as<ee_attack_subgroup *>(this));
}
// the original his hook calls
extern "C" void attack_subgroup_route_done(ee_attack_subgroup *o) { sNext_asg_route_done(layer::obj<EECPASGLand>(o)); }

// over: EECPASGSeaTransport::Update
// EECPASGSeaTransport::Update: his patch_asg_sea_transport_update
extern "C" { typedef void (*asg_sea_transport_update_hook)(ee_attack_subgroup *, int); }
static asg_sea_transport_update_hook sHook_asg_sea_transport_update;
extern "C" int patch_asg_sea_transport_update(asg_sea_transport_update_hook h) { sHook_asg_sea_transport_update = h; return 1; }
extern "C" void (*sNext_asg_sea_transport_update)(EECPASGSeaTransport*, long) __asm__(EE_MOD_DECORATED("?Update@EECPASGSeaTransport@@UEAAXJ@Z$next", "_ZN19EECPASGSeaTransport6UpdateEl$next"));

// Serves hook_asg_sea_transport_update (landing.c): the sea transport sub group's own step
void EECPASGSeaTransport::Update(long inTime)
{
    if (sHook_asg_sea_transport_update == NULL) {
        sNext_asg_sea_transport_update(this, inTime);
        return;
    }
    sHook_asg_sea_transport_update(layer::as<ee_attack_subgroup *>(this), layer::give<int>(inTime));
}

// the original his hook calls
extern "C" void attack_subgroup_sea_transport_update(ee_attack_subgroup *o, int now)
{
    sNext_asg_sea_transport_update(layer::obj<EECPASGSeaTransport>(o), layer::arg(now));
}

// over: EECPAttackSubGroup::BuildMoveMask
// EECPAttackSubGroup::BuildMoveMask: his patch_asg_stats (hook_asg_stats, slot 20 of the six classes that share the base body)
extern "C" { typedef void (*asg_hook)(ee_attack_subgroup *); }
static asg_hook sHook_asg_stats;
extern "C" int patch_asg_stats(asg_hook h, int *of)
{
    sHook_asg_stats = h;
    if (of != NULL)
        *of += 6;                           // his six vtables, all served by the base definition of ours
    return 6;
}
extern "C" void (*sNext_asg_stats)(EECPAttackSubGroup*) __asm__(EE_MOD_DECORATED("?BuildMoveMask@EECPAttackSubGroup@@UEAAXXZ$next", "_ZN18EECPAttackSubGroup13BuildMoveMaskEv$next"));
void EECPAttackSubGroup::BuildMoveMask()
{
    if (sHook_asg_stats == NULL) {
        sNext_asg_stats(this);
        return;
    }
    sHook_asg_stats(layer::as<ee_attack_subgroup *>(this));
}
// the original his hook calls
extern "C" void attack_subgroup_stats(ee_attack_subgroup *o) { sNext_asg_stats(layer::obj<EECPAttackSubGroup>(o)); }

// over: EECPAttackSubGroupUnit::ScoreTarget
// EECPAttackSubGroupUnit::ScoreTarget: his patch_asgu_score (hook_asgu_score, the six land member classes' slot 2)
extern "C" { typedef float (*asgu_score_hook)(ee_asg_unit *, ee_asgu_info *); }
static asgu_score_hook sHook_asgu_score;
extern "C" int patch_asgu_score(asgu_score_hook h, int *of)
{
    sHook_asgu_score = h;
    if (of != NULL)
        *of += 6;                           // his six vtables, all served by the one definition of ours
    return 6;
}
extern "C" float (*sNext_asgu_score)(EECPAttackSubGroupUnit*, EECPASTargetUnit*) __asm__(EE_MOD_DECORATED("?ScoreTarget@EECPAttackSubGroupUnit@@UEAAMPEAVEECPASTargetUnit@@@Z$next", "_ZN22EECPAttackSubGroupUnit11ScoreTargetEP16EECPASTargetUnit$next"));
float EECPAttackSubGroupUnit::ScoreTarget(EECPASTargetUnit* inTarget)
{
    if (sHook_asgu_score == NULL)
        return sNext_asgu_score(this, inTarget);
    return sHook_asgu_score(layer::as<ee_asg_unit *>(this), layer::give<ee_asgu_info *>(inTarget));
}
// the original his hook calls
extern "C" float asg_unit_score(ee_asg_unit *o, ee_asgu_info *info) { return sNext_asgu_score(layer::obj<EECPAttackSubGroupUnit>(o), layer::as<EECPASTargetUnit*>(info)); }

// over: EECPASGStats::Add
// EECPASGStats::Add: his patch_group_stat (hook_group_stat, the one call in EECPASGStats::Compute)
extern "C" { typedef void (*group_stat_fn)(void *, ee_unit *); }
static group_stat_fn sHook_group_stat;
extern "C" int patch_group_stat(group_stat_fn h) { sHook_group_stat = h; return 1; }
extern "C" void (*sNext_group_stat)(EECPASGStats*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?Add@EECPASGStats@@QEAAXPEAVEEComplexUnit@@@Z$next", "_ZN12EECPASGStats3AddEP13EEComplexUnit$next"));
void EECPASGStats::Add(EEComplexUnit* inUnit)
{
    if (sHook_group_stat == NULL) {
        sNext_group_stat(this, inUnit);
        return;
    }
    sHook_group_stat(layer::as<void *>(this), layer::give<ee_unit *>(inUnit));
}
// the original his hook calls
extern "C" void group_stat(void *stats, ee_unit *u) { sNext_group_stat(layer::obj<EECPASGStats>(stats), layer::as<EEComplexUnit*>(u)); }

// over: EECPAttackCommander::TakeUnit
// EECPAttackCommander::TakeUnit: his patch_unit_to_group (hook_unit_to_group, both callers)
extern "C" { typedef char (*attack_cmd_unit_to_group_fn)(ee_attack_cmd *, ee_unit *); }
static attack_cmd_unit_to_group_fn sHook_unit_to_group;
extern "C" int patch_unit_to_group(attack_cmd_unit_to_group_fn h, int *of)
{
    sHook_unit_to_group = h;
    if (of != NULL)
        *of += 2;                           // his two call sites: the two callers of ours
    return 2;
}
extern "C" bool (*sNext_unit_to_group)(EECPAttackCommander*, EEComplexUnit*) __asm__(EE_MOD_DECORATED("?TakeUnit@EECPAttackCommander@@QEAA_NPEAVEEComplexUnit@@@Z$next", "_ZN19EECPAttackCommander8TakeUnitEP13EEComplexUnit$next"));
bool EECPAttackCommander::TakeUnit(EEComplexUnit* inUnit)
{
    if (sHook_unit_to_group == NULL)
        return sNext_unit_to_group(this, inUnit);
    return sHook_unit_to_group(layer::as<ee_attack_cmd *>(this), layer::give<ee_unit *>(inUnit)) != 0;
}
// the original his hook calls
extern "C" char attack_cmd_unit_to_group(ee_attack_cmd *o, ee_unit *u) { return sNext_unit_to_group(layer::obj<EECPAttackCommander>(o), layer::as<EEComplexUnit*>(u)) ? 1 : 0; }

// over: EESortEscapeAttackers
// The hook sorts a C array of pointers. Give it actual void* elements, without aliasing
// the host's vector storage or exposing its iterators across the C boundary.
extern "C" { typedef void (*range_sort_hook)(void **, void **, ee_unit *); }
static range_sort_hook sHook_range_sort;
extern "C" int patch_range_sort(range_sort_hook hook)
{
    sHook_range_sort = hook;
    return hook != NULL;
}
extern "C" void (*sNext_range_sort)(EEComplexUnit*, std::vector<EEUnit*>&) __asm__(EE_MOD_DECORATED("?EESortEscapeAttackers@@YAXPEAVEEComplexUnit@@AEAV?$vector@PEAVEEUnit@@V?$allocator@PEAVEEUnit@@@std@@@std@@@Z$next", AGE_NEXT_range_sort));
void EESortEscapeAttackers(EEComplexUnit* inUnit, std::vector<EEUnit*>& ioAttackers)
{
    if (!sHook_range_sort) {
        sNext_range_sort(inUnit, ioAttackers);
        return;
    }
    if (ioAttackers.size() < 2)
        return;
    std::vector<void*> theOrder(ioAttackers.begin(), ioAttackers.end());
    sHook_range_sort(theOrder.data(), theOrder.data() + theOrder.size(), layer::as<ee_unit*>(static_cast<EEUnit*>(inUnit)));
    for (size_t i = 0; i < theOrder.size(); ++i)
        ioAttackers[i] = static_cast<EEUnit*>(theOrder[i]);
}

// Beyond the C hook's fixed scratch space, keep its stable order and one float
// heading per unit. Going back through the original mixed-precision predicate
// could make even the pivot compare less than itself.
extern "C" void range_sort(void **b, void **e, ee_unit *unit)
{
    struct Entry { float angle; void* attacker; size_t index; };
    std::vector<Entry> entries;
    entries.reserve(e - b);
    for (void** p = b; p != e; ++p)
        entries.push_back({static_cast<float>(EEGetUnitAngle(layer::obj<EEUnit>(unit), static_cast<EEUnit*>(*p))), *p, entries.size()});
    // Break ties by input position without a second temporary allocation.
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        return a.angle == b.angle ? a.index < b.index : a.angle < b.angle;
    });
    for (const Entry& entry : entries)
        *b++ = entry.attacker;
}

extern "C" void strategy_set_unknown_3c(ee_strategy *s, int v)
{
    layer::obj<EECPCombatStrategy>(s)->mKind = layer::as<long>(v);
}

extern "C" void strategy_set_unknown_40(ee_strategy *s, uint8_t v)
{
    layer::obj<EECPCombatStrategy>(s)->mAddFavorites = v != 0;
}

extern "C" void task_set_unknown_28(ee_task *task, int v)
{
    layer::obj<EECPAGTask>(task)->mType = layer::as<long>(v);
}

extern "C" void task_set_unknown_2c(ee_task *task, int v)
{
    layer::obj<EECPAGTask>(task)->mMode = layer::as<long>(v);
}

extern "C" void task_set_unknown_30(ee_task *task, uint8_t v)
{
    layer::obj<EECPAGTask>(task)->mIsActive = v != 0;
}

// over: EECPASGLand::RequestPath
// EECPASGLand::RequestPath: his patch_asg_route (hook_asg_route, dll/ai/attack.c). OpenEE64 hands the two tiles as
// void* to EETileCoordinates, U2DPoint<long> (8-byte coordinates on Linux and macOS): his hook gets them copied into
// his int[2] {x, y}, and what it changed (the goal moved onto a weak spot or a breach) is written back, as retail's
// hook writes the caller's tile itself
extern "C" { typedef void (*asg_route_hook)(ee_attack_subgroup *, int *, int *); }
static asg_route_hook sHook_asg_route;
extern "C" int patch_asg_route(asg_route_hook h) { sHook_asg_route = h; return 1; }
extern "C" void (*sNext_asg_route)(EECPASGLand*, void*, void*) __asm__(EE_MOD_DECORATED(
    "?RequestPath@EECPASGLand@@UEAAXPEAX0@Z$next", "_ZN11EECPASGLand11RequestPathEPvS0_$next"));
void EECPASGLand::RequestPath(void* inFrom, void* inTo)
{
    if (sHook_asg_route == NULL) {
        sNext_asg_route(this, inFrom, inTo);
        return;
    }
    EETileCoordinate* theFrom = static_cast<EETileCoordinate*>(inFrom);
    EETileCoordinate* theTo = static_cast<EETileCoordinate*>(inTo);
    int theStart[2] = { 0, 0 };
    int theDest[2] = { 0, 0 };
    if (theFrom != NULL) {
        theStart[0] = static_cast<int>(theFrom->mX);
        theStart[1] = static_cast<int>(theFrom->mY);
    }
    if (theTo != NULL) {
        theDest[0] = static_cast<int>(theTo->mX);
        theDest[1] = static_cast<int>(theTo->mY);
    }
    sHook_asg_route(layer::as<ee_attack_subgroup *>(this), theFrom != NULL ? theStart : NULL,
                    theTo != NULL ? theDest : NULL);
    if (theFrom != NULL) {
        theFrom->mX = static_cast<long>(theStart[0]);
        theFrom->mY = static_cast<long>(theStart[1]);
    }
    if (theTo != NULL) {
        theTo->mX = static_cast<long>(theDest[0]);
        theTo->mY = static_cast<long>(theDest[1]);
    }
}
// the original his hook calls: his int[2] tiles as the EETileCoordinates the function underneath reads, and what it
// may change of them written back into his
extern "C" void attack_subgroup_plan_route(ee_attack_subgroup *o, int *start, int *dest)
{
    long theStartX = start != NULL ? start[0] : 0;
    long theStartY = start != NULL ? start[1] : 0;
    long theDestX = dest != NULL ? dest[0] : 0;
    long theDestY = dest != NULL ? dest[1] : 0;
    EETileCoordinate theStart(theStartX, theStartY);
    EETileCoordinate theDest(theDestX, theDestY);
    sNext_asg_route(layer::obj<EECPASGLand>(o), start != NULL ? &theStart : NULL, dest != NULL ? &theDest : NULL);
    if (start != NULL) {
        start[0] = static_cast<int>(theStart.mX);
        start[1] = static_cast<int>(theStart.mY);
    }
    if (dest != NULL) {
        dest[0] = static_cast<int>(theDest.mX);
        dest[1] = static_cast<int>(theDest.mY);
    }
}

// over: EEAIGPGModifierLandAttackSubGroupRoutePlanner::GetCost
// EEAIGPGModifierLandAttackSubGroupRoutePlanner::GetCost: his patch_route_cost (hook_route_cost, dll/ai/attack.c).
// His int *edge is the A* node his hook only hands back to route_planner_cost, never reads: the node's address as
// that handle (layer::as refuses his int* for an object of its own, which his code would step through)
extern "C" { typedef int (*route_cost_hook)(ee_route_planner *, int *, ee_route_node *); }
static route_cost_hook sHook_route_cost;
extern "C" int patch_route_cost(route_cost_hook h) { sHook_route_cost = h; return 1; }
extern "C" long (*sNext_route_cost)(EEAIGPGModifierLandAttackSubGroupRoutePlanner*, EEAIAStarGraphNode*,
                                    EEAIPathSubSector*) __asm__(EE_MOD_DECORATED(
    "?GetCost@EEAIGPGModifierLandAttackSubGroupRoutePlanner@@UEAAJPEAUEEAIAStarGraphNode@@PEAVEEAIPathSubSector@@@Z"
    "$next",
    "_ZN45EEAIGPGModifierLandAttackSubGroupRoutePlanner7GetCostEP18EEAIAStarGraphNodeP17EEAIPathSubSector$next"));
long EEAIGPGModifierLandAttackSubGroupRoutePlanner::GetCost(EEAIAStarGraphNode* inFrom, EEAIPathSubSector* inTo)
{
    if (sHook_route_cost == NULL)
        return sNext_route_cost(this, inFrom, inTo);
    return static_cast<long>(sHook_route_cost(layer::as<ee_route_planner *>(this), reinterpret_cast<int *>(inFrom),
                                              layer::as<ee_route_node *>(inTo)));
}
// the original his hook calls: the handle back as the node it is
extern "C" int route_planner_cost(ee_route_planner *o, int *edge, ee_route_node *node)
{
    return static_cast<int>(sNext_route_cost(layer::obj<EEAIGPGModifierLandAttackSubGroupRoutePlanner>(o),
                                             reinterpret_cast<EEAIAStarGraphNode*>(edge),
                                             layer::as<EEAIPathSubSector*>(node)));
}

// an attack subgroup's route (his attack_subgroup_route_at): its points' count, and point i from the front as his
// {x, y} - OpenEE64's std::deque<EECPASGPathPoint> read as itself (its tile's coordinates are longs, 8 bytes on
// Linux and macOS), NULL past the end
extern "C" unsigned route_count(const void *dq)
{
    return dq != NULL ? static_cast<unsigned>(static_cast<const std::deque<EECPASGPathPoint>*>(dq)->size()) : 0;
}
extern "C" int *route_point(const void *dq, unsigned i, int *out)
{
    const std::deque<EECPASGPathPoint>* thePath = static_cast<const std::deque<EECPASGPathPoint>*>(dq);
    if (thePath == NULL || i >= thePath->size())
        return NULL;
    const EECPASGPathPoint& thePoint = (*thePath)[i];
    out[0] = static_cast<int>(thePoint.mTile.mX);
    out[1] = static_cast<int>(thePoint.mTile.mY);
    return out;
}
