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
#include "lle/TSCriticalSection.h"
#include "game/api/native_sound.h"
#include <atomic>

// over: SEConductor::SetMusicFolder
extern "C" long (*sNext_music_folder)(SEConductor*, const UWideString&)
    __asm__(EE_MOD_DECORATED("?SetMusicFolder@SEConductor@@QEAAJAEBVUWideString@@@Z$next", AGE_NEXT_music_folder));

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

// The C folder search retries on any error and returns the first error
// if no fallback succeeds. Preserve that status across nested callbacks.
struct FolderSearch;
static thread_local FolderSearch* folderSearch;
struct FolderSearch {
    FolderSearch* outer = folderSearch;
    bool tried = false;
    long first = 0;
    FolderSearch() { folderSearch = this; }
    ~FolderSearch() { folderSearch = outer; }
};

extern "C" int32_t set_music_folder(void *conductor, const void *folder)
{
    long result = sNext_music_folder(layer::obj<SEConductor>(conductor), *static_cast<const UWideString *>(folder));
    if (folderSearch && !folderSearch->tried) {
        folderSearch->first = result;
        folderSearch->tried = true;
    }
    return result < INT32_MIN || result > INT32_MAX ? -1 : static_cast<int32_t>(result);
}

extern "C" void sound_at(float vol, float *pos, float *out_vol, float *out_pan, float *out_pitch, float range) {
    GE3DPoint thePoint(pos[0], pos[1], pos[2]);
    EEComputeSoundParameters(vol, thePoint, *out_vol, *out_pan, *out_pitch, range);
}

// The manager and mixer may run under their own locks. Copy results only, without
// allocating, logging, waiting or holding any caller's objects across a tick.
namespace {
struct SoundBatch {
    unsigned count;
    sound_event events[2048];
};
SoundBatch batches[2];
unsigned writing;
std::atomic_flag writingEvent = ATOMIC_FLAG_INIT;
std::atomic<unsigned> missed{0};
std::atomic<int> watching{0};
bool clampChannels;
using MusicFolder = int32_t (__thiscall *)(void*, const void*);
MusicFolder musicFolder;

void recordSound(sound_event event)
{
    int level = watching.load();
    if (!level || (level < 2 && event.operation == MIX_VOLUME))
        return;
    if (writingEvent.test_and_set()) {
        missed.fetch_add(1);
        return;
    }
    auto& batch = batches[writing];
    if (batch.count == std::size(batch.events))
        missed.fetch_add(1);
    else if (watching.load())
        batch.events[batch.count++] = event;
    writingEvent.clear();
}
}

extern "C" void native_sound_watch(int level)
{
    watching.store(level);
    if (!level) {
        // Only the tick disables observation. Let an in-flight copy finish, then
        // discard its batch before a later session can enable logging again.
        while (writingEvent.test_and_set()) {}
        batches[writing].count = 0;
        missed.store(0);
        writingEvent.clear();
    }
}

// The sole tick consumer borrows the returned batch until the next take.
extern "C" const sound_event *native_sound_take(unsigned *count, unsigned *lost)
{
    *count = *lost = 0;
    if (writingEvent.test_and_set())
        return nullptr;
    auto& batch = batches[writing];
    writing ^= 1;
    batches[writing].count = 0;
    *count = batch.count;
    *lost = missed.exchange(0);
    writingEvent.clear();
    return batch.events;
}

extern "C" void native_sound_lock(ee_sound_mgr *sm)
{
    layer::obj<SESoundManager>(sm)->GetCriticalSection()->Enter();
}

extern "C" void native_sound_unlock(ee_sound_mgr *sm)
{
    layer::obj<SESoundManager>(sm)->GetCriticalSection()->Leave();
}

extern "C" unsigned long native_mixer_limit(ee_mixer *mixer)
{
    return layer::obj<SEMixer>(mixer)->GetMaximumChannelCount();
}

extern "C" unsigned long native_mixer_channels(ee_mixer *mixer)
{
    return layer::obj<SEMixer>(mixer)->GetChannelCount();
}

extern "C" unsigned long native_mixer_rate(ee_mixer *mixer)
{
    return layer::obj<SEMixer>(mixer)->GetOutputRate();
}

extern "C" long native_mixer_status(ee_mixer *mixer, unsigned long channel)
{
    return layer::obj<SEMixer>(mixer)->IsChannelBusyPlaying(channel);
}

extern "C" int patch_set_music_folder(MusicFolder hook)
{
    if (!hook || (musicFolder && musicFolder != hook))
        return 0;
    musicFolder = hook;
    return 1;
}

long SEConductor::SetMusicFolder(const UWideString& folder)
{
    if (!musicFolder) return sNext_music_folder(this, folder);
    FolderSearch search;
    int32_t status = musicFolder(this, &folder);
    return status && search.first ? search.first : status;
}

// over: SESoundManager::SetMaxChannels
extern "C" long (*sNext_sound_limit)(SESoundManager*, unsigned long)
    __asm__(EE_MOD_DECORATED("?SetMaxChannels@SESoundManager@@QEAAJK@Z$next", AGE_NEXT_sound_limit));

extern "C" void native_sound_clamp(int enabled)
{
    clampChannels = enabled != 0;
}

long SESoundManager::SetMaxChannels(unsigned long count)
{
    if (clampChannels && mMixer) {
        unsigned long limit = GetMaxChannels();
        if (limit && count > limit)
            count = limit;
    }
    return sNext_sound_limit(this, count);
}

// over: SESoundManager::Play
extern "C" unsigned long (*sNext_sound_play)(SESoundManager*, unsigned long, float, float, float, bool, char*)
    __asm__(EE_MOD_DECORATED("?Play@SESoundManager@@QEAAKKMMM_NPEAD@Z$next", AGE_NEXT_sound_play));
// over: SESoundManager::PlayAndReturnReferencedNode
extern "C" SESMInstanceNode *(*sNext_sound_ref)(SESoundManager*, unsigned long, float, float, float, bool, char*)
    __asm__(EE_MOD_DECORATED("?PlayAndReturnReferencedNode@SESoundManager@@QEAAPEAVSESMInstanceNode@@KMMM_NPEAD@Z$next", AGE_NEXT_sound_ref));

// Play calls PlayAndReturnReferencedNode and releases its reference. Count that request once.
static thread_local SESoundManager *outerPlay;
unsigned long SESoundManager::Play(unsigned long id, float volume, float pan, float pitch, bool looping, char *name)
{
    struct Restore {
        SESoundManager *previous = outerPlay;
        ~Restore() { outerPlay = previous; }
    } restore;
    outerPlay = this;
    unsigned long result = sNext_sound_play(this, id, volume, pan, pitch, looping, name);
    recordSound({SOUND_PLAY, id, result == static_cast<unsigned long>(-1), volume, pan, pitch, looping});
    return result;
}

SESMInstanceNode *SESoundManager::PlayAndReturnReferencedNode(unsigned long id, float volume, float pan,
                                                              float pitch, bool looping, char *name)
{
    auto *node = sNext_sound_ref(this, id, volume, pan, pitch, looping, name);
    if (outerPlay != this)
        recordSound({SOUND_REFERENCE, id, !node, volume, pan, pitch, looping});
    return node;
}

// over: SEMixer::SetChannelSample
extern "C" long (*sNext_mixer_set)(SEMixer*, unsigned long, SESample*)
    __asm__(EE_MOD_DECORATED("?SetChannelSample@SEMixer@@AEAAJKPEAVSESample@@@Z$next", AGE_NEXT_mixer_set));
// over: SEMixer::PlayChannel
extern "C" long (*sNext_mixer_play)(SEMixer*, unsigned long)
    __asm__(EE_MOD_DECORATED("?PlayChannel@SEMixer@@AEAAJK@Z$next", AGE_NEXT_mixer_play));
// over: SEMixer::SetSampleVolume
extern "C" long (*sNext_mixer_volume)(SEMixer*, SESample*, float)
    __asm__(EE_MOD_DECORATED("?SetSampleVolume@SEMixer@@AEAAJPEAVSESample@@M@Z$next", AGE_NEXT_mixer_volume));

long SEMixer::SetChannelSample(unsigned long channel, SESample *sample)
{
    long result = sNext_mixer_set(this, channel, sample);
    recordSound({MIX_ASSIGN, channel, result});
    return result;
}

long SEMixer::PlayChannel(unsigned long channel)
{
    long result = sNext_mixer_play(this, channel);
    recordSound({MIX_START, channel, result});
    return result;
}

long SEMixer::SetSampleVolume(SESample *sample, float volume)
{
    long result = sNext_mixer_volume(this, sample, volume);
    if (sample && watching.load() >= 2)
        recordSound({MIX_VOLUME, sample->GetMixerChannel(), result, volume});
    return result;
}
