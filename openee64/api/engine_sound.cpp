// Age of AI on OpenEE64: the names of his game/api/engine_sound.c (and gen/engine_sound.c) that are written by hand - those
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
#include "lle/GE3DPoint.h"
#include "ee/EEGameSound.h"
#include "ee/EEModOverride.h"
#include "ee/EEGameOptions.h"
#include "ee/EEGamePreferences.h"
#include "api/layer.h"

extern "C" ee_sound_mgr *sound_manager(void)
{
    return layer::as<ee_sound_mgr *>(gSoundManager);
}

extern "C" float sound_percent(void)
{
    return gGamePreferences.mSettings.GetMaxNumberOfSounds();
}

extern "C" int snd_set_max_channels(ee_sound_mgr *sm, int n)
{
    return layer::as<int>(layer::obj<SESoundManager>(sm)->SetMaxChannels(static_cast<uint32_t>(n)));
}

extern "C" ee_sound_node **sound_mgr_get_slots(const ee_sound_mgr *o)
{
    return layer::as<ee_sound_node **>(layer::obj<SESoundManager>(o)->mChannels.data());
}

extern "C" ee_sound_cat **sound_mgr_get_cats_begin(const ee_sound_mgr *o)
{
    return layer::as<ee_sound_cat **>(layer::obj<SESoundManager>(o)->mCategories.data());
}

extern "C" ee_sound_cat **sound_mgr_get_cats_end(const ee_sound_mgr *sm)
{
    auto& cats = layer::obj<SESoundManager>(sm)->mCategories;
    return layer::as<ee_sound_cat **>(cats.data() + cats.size());
}

extern "C" uint8_t *sound_mgr_get_paused_begin(const ee_sound_mgr *o)
{
    return layer::as<uint8_t *>(layer::obj<SESoundManager>(o)->mPaused.data());
}

extern "C" uint8_t *sound_mgr_get_paused_end(const ee_sound_mgr *sm)
{
    auto& paused = layer::obj<SESoundManager>(sm)->mPaused;
    return layer::as<uint8_t *>(paused.data() + paused.size());
}

extern "C" int32_t set_music_folder(void *conductor, const void *folder)
{
    return layer::as<int32_t>(layer::obj<SEConductor>(conductor)->SetMusicFolder(*static_cast<const UWideString *>(folder)));
}

extern "C" void sound_at(float vol, float *pos, float *out_vol, float *out_pan, float *out_pitch, float range) {
    GE3DPoint thePoint(pos[0], pos[1], pos[2]);
    EEComputeSoundParameters(vol, thePoint, *out_vol, *out_pan, *out_pitch, range);
}
