// Age of AI on OpenEE64: the names of his game/api/world.c (and gen/world.c) that are written by hand - those
// scripts/build/gen_openee64.py cannot make from the spec and a table (docs/openee64.md).
#include <windows.h>
#include <deque>
#include "lle/LowLevelEngine.h"
#include "lle/TSEvent.h"
#include "lle/TSThread.h"
#include "lle/TSCriticalSection.h"
#include "lle/TSScheduler.h"
#include "lle/TMTimer.h"
#include "lle/NEMessage.h"
#include "lle/NESynchronousCommunications.h"
#include "ee/RTSGraphics.h"
#include "ee/EEPhysics.h"
#include "ee/EECommunications.h"
#include <stdio.h>
#include <string.h>
#include <map>
#include <vector>
#include "lle/GE2DPoint.h"
#include "lle/GEVector.h"
#include "lle/GERectangle.h"
#include "lle/U2DPoint.h"
#include "lle/UIEvent.h"
#include "lle/UResourceFile.h"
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
#include "lle/GEModelManager.h"
#include "lle/FSFileSpec.h"
#include "lle/FSFile.h"
#include "lle/FSMemoryFile.h"
#include "lle/ESChecksum.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DRectangle.h"
#include "lle/USingleton.h"
#include "lle/SESoundManager.h"
#include "lle/UIControl.h"
#include "lle/UIEntityGroup.h"
#include "lle/UIBackground.h"
#include "lle/UIFontTable.h"
#include "lle/Input System.h"
#include "lle/ISKeyboard.h"
#include "lle/ISMouse.h"
#include "lle/UIHotKey.h"
#include "lle/UIForm.h"
#include "lle/UIManager.h"
#include "lle/UIFormManager.h"
#include "lle/GELine.h"
#include "lle/FSRestorable.h"
#include "lle/FSPersistent.h"
#include "lle/NESynchronousClient.h"
#include "lle/NESynchronousServer.h"
#include "ee/EmpireEarth.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEMap.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/EEGhostUnit.h"
#include "ee/EEHumanPlayer.h"
#include "ee/EEComputerPlayer.h"
#include "ee/EETeam.h"
#include "ee/EEGameState.h"
#include "ee/EEGameOptions.h"
#include "ee/EEStatisticsRecord.h"
#include "ee/EEDatabase.h"
#include "ee/EEDatabaseTables.h"
#include "ee/EEColorTable.h"
#include "ee/EEEnvironmentManager.h"
#include "ee/EECampaignFormManager.h"
#include "ee/EEScenarioManager.h"
#include "ee/EEPCalamityHelper.h"
#include "ee/EEEffectManager.h"
#include "lle/FSArchive.h"
#include "lle/FSPath.h"
#include "lle/URandom.h"
#include "lle/TSReadWriteLock.h"
#include "ee/EEUserInterface.h"
#include "ee/EESaveLoad.h"
#include "ee/EESaveGameFiles.h"
#include "ee/EEGameStateLoader.h"
#include "ee/EERandomMapClass.h"
#include "ee/EEStartingResources.h"
#include "ee/EEStringIDs.h"
#include "ee/EEModOverride.h"
#include "ee/EEModOverride.h"
#include "api/layer.h"

#if defined(__APPLE__)
// Never call the retail deleting destructor on the native object. The engine
// sends a borrowed base pointer before it releases any of the player's managers.
static void (*sForgetPlayer)(ee_player *);
extern "C" void native_player_leaving(void (*forget)(ee_player *))
{
    sForgetPlayer = forget;
}
extern "C" void (*sNext_player_leaving)(EEPlayer*) __asm__(EE_MOD_DECORATED("", AGE_NEXT_player_leaving));

// over: EEComputerPlayerLeaving
void EEComputerPlayerLeaving(EEPlayer* inPlayer)
{
    if (sForgetPlayer)
        sForgetPlayer(layer::as<ee_player *>(inPlayer));
    sNext_player_leaving(inPlayer);
}

static void *(*sPlayerColor)(uint32_t);
extern "C" int patch_player_color(void *(*choose)(uint32_t))
{
    sPlayerColor = choose;
    return choose != nullptr;
}
extern "C" void (*sNext_slot_color)(unsigned long, GEColor&) __asm__(EE_MOD_DECORATED("", AGE_NEXT_slot_color));

// over: EEComputerSlotColor
void EEComputerSlotColor(unsigned long inIndex, GEColor& outColor)
{
    sNext_slot_color(inIndex, outColor);
    if (!sPlayerColor || inIndex >= 17)
        return;
    // The C callback may return either the game's colour or a personality's
    // three floats. Do not retain the pointer or treat a float array as a GEColor.
    const void* source = sPlayerColor(static_cast<uint32_t>(inIndex));
    if (source) {
        float rgb[3];
        static_assert(sizeof(GEColor) == sizeof(rgb));
        std::memcpy(rgb, source, sizeof(rgb));
        outColor = GEColor(rgb[0], rgb[1], rgb[2]);
    }
}
#endif

// over: EEGameState::Create
// EEGameState::Create: his patch_game_start (hook_game_start, dll/eeaimod.c:383)
extern "C" { typedef char (*game_start_hook)(ee_game_state *, ee_setup *, void *); }
static game_start_hook sHook_game_start;
extern "C" int patch_game_start(game_start_hook h) { sHook_game_start = h; return 1; }
extern "C" bool (*sNext_game_start)(EEGameState*, EEGameOptions&, UWideString&) __asm__(EE_MOD_DECORATED("?Create@EEGameState@@QEAA_NAEAVEEGameOptions@@AEAVUWideString@@@Z$next", "_ZN11EEGameState6CreateER13EEGameOptionsR11UWideString$next"));
// his game_rand's generator (below): seeded again at the first draw of each game
static bool sGameRandSeeded;
static uint32_t sGameRand;
static bool CreateUnderneath(EEGameState* inState, EEGameOptions& inOptions, UWideString& outErrorMessage)
{
    sGameRandSeeded = false;
    return sNext_game_start(inState, inOptions, outErrorMessage);
}
bool EEGameState::Create(EEGameOptions& inOptions, UWideString& outErrorMessage)
{
    if (sHook_game_start == NULL)
        return CreateUnderneath(this, inOptions, outErrorMessage);
    return sHook_game_start(layer::as<ee_game_state *>(this), layer::give<ee_setup *>(inOptions), layer::give<void *>(outErrorMessage)) != 0;
}
// "the original" his hook calls (eeaimod.c:502): the function underneath, never the override
extern "C" char game_state_start(ee_game_state *o, ee_setup *setup, void *p2)
{
    return CreateUnderneath(layer::obj<EEGameState>(o), *layer::obj<EEGameOptions>(setup), *layer::obj<UWideString>(p2)) ? 1 : 0;
}

extern "C" float physics_random_range(ee_physics *physics, float lo, float hi)
{
    return static_cast<float>(layer::obj<EEPhysics>(physics)->RTSPhysics::GetRandom(lo, hi));
}

// his game_rand (retail: msvcrt's rand() through the game's import, dll/random.c reseeds his decisions' generator from
// it in multiplayer): a draw of 0..0x7FFF in msvcrt's own series (state * 214013 + 2531011, bits 16..30) from a
// generator of the layer's that every PC of a game holds alike - seeded at the game's first draw from the seed its
// start message brought every PC (EEMStartLoading: gUserInterface->mRandomSeed, his game_start_seed), and drawn only
// by his code, which every PC runs at the same steps. The game's own generators are left alone (gPhysics->mRandom
// draws the simulation's; msvcrt's rand() each PC's own, seeded by its clock)
extern "C" int game_rand(void)
{
    if (!sGameRandSeeded) {
        sGameRand = gUserInterface != NULL ? static_cast<uint32_t>(gUserInterface->mRandomSeed) : 0u;
        sGameRandSeeded = true;
    }
    sGameRand = sGameRand * 214013u + 2531011u;
    return static_cast<int>((sGameRand >> 16) & 0x7FFF);
}
// The game's std::deques his C reads (dll/game/world.c), on every OpenEE64 build alike: the C++ library's own
// layout (Microsoft's, libstdc++'s, libc++'s) is read here as the same std::deque, never by his C. A deque of
// `size`-byte elements is read as a std::deque of that many bytes, which each library lays out alike (its blocks are
// sized by the element's size only); an index counts from the front (his deque_front is 0). Deques of numbers his C
// narrows to ints have typed readers instead (build_queue_entry, um_request, route_point)
namespace {
template <unsigned N> struct Bytes { unsigned char b[N]; };
template <unsigned N> const std::deque<Bytes<N>>* DequeOf(const void* inDeque)
{
    return static_cast<const std::deque<Bytes<N>>*>(inDeque);
}
template <unsigned N> uint8_t *DequeSlot(const void *inDeque, unsigned inIndex)
{
    const std::deque<Bytes<N>>* theDeque = DequeOf<N>(inDeque);
    return inIndex < theDeque->size() ? const_cast<uint8_t *>((*theDeque)[inIndex].b) : nullptr;
}
}

// the element count of a deque of `size`-byte elements (0 for NULL, and for a size no deque of his has)
extern "C" unsigned deque_count_sized(const void *dq, unsigned size)
{
    if (dq == NULL)
        return 0;
    switch (size)
    {
    case 1: return static_cast<unsigned>(DequeOf<1>(dq)->size());
    case 2: return static_cast<unsigned>(DequeOf<2>(dq)->size());
    case 4: return static_cast<unsigned>(DequeOf<4>(dq)->size());
    case 8: return static_cast<unsigned>(DequeOf<8>(dq)->size());
    case 12: return static_cast<unsigned>(DequeOf<12>(dq)->size());
    case 16: return static_cast<unsigned>(DequeOf<16>(dq)->size());
    case 24: return static_cast<unsigned>(DequeOf<24>(dq)->size());
    case 32: return static_cast<unsigned>(DequeOf<32>(dq)->size());
    default: return 0;
    }
}

// element off (from the front) of a deque of `size`-byte elements, NULL past the end
extern "C" uint8_t *deque_slot(const void *dq, unsigned off, unsigned size)
{
    if (dq == NULL)
        return nullptr;
    switch (size)
    {
    case 1: return DequeSlot<1>(dq, off);
    case 2: return DequeSlot<2>(dq, off);
    case 4: return DequeSlot<4>(dq, off);
    case 8: return DequeSlot<8>(dq, off);
    case 12: return DequeSlot<12>(dq, off);
    case 16: return DequeSlot<16>(dq, off);
    case 24: return DequeSlot<24>(dq, off);
    case 32: return DequeSlot<32>(dq, off);
    default: return nullptr;   // a size no deque of his has
    }
}

#if defined(__APPLE__)
#include "ee/EEArtificialIntelligence.h"
#include "ee/RTSRegionTable.h"
#include "ee/EEInfluenceTable.h"

// The handover path owns a newly constructed native computer player.
// Its size and alignment are independent of the retail allocation.
extern "C" ee_player *native_computer_player(void *name, unsigned index)
{
    return layer::as<ee_player *>(new EEComputerPlayer(*layer::obj<UWideString>(name), index));
}

extern "C" void native_add_influence(ee_influence *table, ee_unit *unit, int x, int y)
{
    layer::obj<EEInfluenceTable>(table)->AddUnit(layer::obj<EEUnit>(unit), x, y);
}

extern "C" void ai_turns_refresh(void)
{
    if (gArtificialIntelligence)
        gArtificialIntelligence->CollectComputerPlayers();
}

extern "C" void world_set_player_count(ee_world *world, uint32_t count)
{
    layer::obj<EEWorld>(world)->SetNumPlayers(count);
}

extern "C" void world_change_pop_total(ee_world *world, uint32_t limit)
{
    layer::obj<EEWorld>(world)->SetPopulationLimit(limit);
}

extern "C" void world_recount(ee_world *world, char all)
{
    layer::obj<EEWorld>(world)->UpdatePlayerPopulationLimit(all != 0);
}

extern "C" void player_set_color(ee_player *player, float *rgb)
{
    layer::obj<EEPlayer>(player)->SetColor(GEColor(rgb[0], rgb[1], rgb[2]));
}

extern "C" void player_ai_start(ee_player *player)
{
    layer::obj<EEComputerPlayer>(player)->RefreshResourceCenters();
}

extern "C" void player_tech_researched(ee_player *player, int id)
{
    layer::obj<EEPlayer>(player)->EpochReached(id);
}

extern "C" uint8_t *game_tech_setup_flag_at(void)
{
    // EEWorld passes this bool to ApplySavedState. The test only reads it.
    static_assert(sizeof gLoadingSavedGame == sizeof(uint8_t));
    return reinterpret_cast<uint8_t *>(&gLoadingSavedGame);
}

// over: EEWorld::CheckGameOver
static int (*sVictoryCheck)(ee_world *);
extern "C" int patch_victory_check(int (*hook)(ee_world *))
{
    sVictoryCheck = hook;
    return hook != nullptr;
}

extern "C" long (*sNext_victory_check)(EEWorld*) __asm__(EE_MOD_DECORATED("", AGE_NEXT_victory_check));
long EEWorld::CheckGameOver()
{
    return sVictoryCheck ? sVictoryCheck(layer::as<ee_world *>(this)) : sNext_victory_check(this);
}

extern "C" int world_victory_check(ee_world *world)
{
    return static_cast<int>(sNext_victory_check(layer::obj<EEWorld>(world)));
}
#endif

// Scenario pipe. Retain the actual list type across the C boundary, including pointer width.
// The manager getters are deliberately independent of these views for the trig check command.
#include "ee/EESMTrigger.h"
#include "ee/EESMCondition.h"
#include "ee/EESMEffect.h"
#include "ee/EESMObject.h"
#include "ee/EESMArea.h"
#include "game/api/native_scenario.h"
#include <climits>

template<class T>
static sm_view scenarioView(const std::vector<T*>& list)
{
    return {&list, static_cast<int>(std::min<size_t>(list.size(), INT_MAX)), [](const void* entries, int i) -> void* {
        const auto& items = *static_cast<const std::vector<T*>*>(entries);
        return i >= 0 && static_cast<size_t>(i) < items.size() ? items[i] : nullptr;
    }};
}

extern "C" ee_scen_mgr *scenario_manager(void)
{
    return layer::as<ee_scen_mgr*>(gWorld.mScenarioManager);
}

extern "C" sm_view sm_triggers(const ee_scen_mgr *m) { return scenarioView(layer::obj<EEScenarioManager>(m)->mTriggers); }
extern "C" sm_view sm_conditions(const ee_scen_mgr *m) { return scenarioView(layer::obj<EEScenarioManager>(m)->mConditions); }
extern "C" sm_view sm_effects_list(const ee_scen_mgr *m) { return scenarioView(layer::obj<EEScenarioManager>(m)->mEffects); }
extern "C" sm_view sm_objects_list(const ee_scen_mgr *m) { return scenarioView(layer::obj<EEScenarioManager>(m)->mObjects); }
extern "C" sm_view sm_areas_list(const ee_scen_mgr *m) { return scenarioView(layer::obj<EEScenarioManager>(m)->mAreas); }
extern "C" sm_view sm_conditions_of(const ee_trigger *t) { return scenarioView(layer::obj<EESMTrigger>(t)->mConditions); }
extern "C" sm_view sm_effects_of(const ee_trigger *t) { return scenarioView(layer::obj<EESMTrigger>(t)->mEffects); }

extern "C" const char *sm_chars(const uint8_t *text)
{
    return text ? static_cast<const char*>(*layer::obj<UWideString>(text)) : nullptr;
}

extern "C" const char *native_sm_chat(const ee_scen_mgr *m)
{
    return layer::obj<EEScenarioManager>(m)->mLastChatText;
}

extern "C" int native_sm_queued_bytes(const ee_scen_mgr *m)
{
    const auto count = layer::obj<EEScenarioManager>(m)->mTimedEffects.size();
    return count > INT_MAX / sizeof(EESMTimedEffect) ? INT_MAX : static_cast<int>(count * sizeof(EESMTimedEffect));
}

// EEScenarioManager::Update uses kTriggerInterval (translation-unit local), in milliseconds.
extern "C" float scen_step(void) { return 500.0f; }

extern "C" int scen_effect_get_kind(const ee_scen_effect *ef, int cat)
{
    const auto* effect = layer::obj<EESMEffect>(ef);
    switch (cat) {
    case 1: return static_cast<int>(effect->mObjectAction);
    case 2: return static_cast<int>(effect->mPlayerAction);
    case 3: return static_cast<int>(effect->mTriggerState);
    case 4: return static_cast<int>(effect->mMediaAction);
    case 5: return static_cast<int>(effect->mGameAction);
    case 6: return static_cast<int>(effect->mAIAction);
    default: return -1;
    }
}

extern "C" int scen_object_unit_count(const ee_scen_object *o)
{
    return static_cast<int>(std::min<size_t>(layer::obj<EESMObject>(o)->mUnits.size(), INT_MAX));
}

extern "C" int scen_object_unit_id(const ee_scen_object *o, int i)
{
    const auto& ids = layer::obj<EESMObject>(o)->mUnits;
    return i >= 0 && static_cast<size_t>(i) < ids.size() ? static_cast<int32_t>(ids[i]) : -1;
}

extern "C" ivec2 scen_area_get_point(const ee_scen_area *a)
{
    const auto& point = layer::obj<EESMArea>(a)->mAnchor;
    return {static_cast<int>(point.mX), static_cast<int>(point.mY)};
}

extern "C" int sm_cond_holds(ee_scen_cond *c) { return layer::obj<EESMCondition>(c)->Evaluate(); }
extern "C" int sm_object_holds(ee_scen_object *o, int dead) { return layer::obj<EESMObject>(o)->Evaluate(dead != 0); }
extern "C" int sm_pick_player(ee_scen_mgr *m, enum sm_player_spec spec) { return static_cast<int>(layer::obj<EEScenarioManager>(m)->ChoosePlayer(spec, nullptr, true)); }

// The two AcceptsClass implementations have different epoch, family and AI-kind ranges.
extern "C" int native_economy_aoc();
extern "C" enum sm_class sm_class_family(int family) { return static_cast<sm_class>((native_economy_aoc() ? 16 : 15) + family); }
extern "C" enum sm_class sm_class_rps(int rps) { return static_cast<sm_class>((native_economy_aoc() ? 76 : 72) + rps); }
extern "C" enum sm_class sm_class_group(int group) { return static_cast<sm_class>((native_economy_aoc() ? 117 : 113) + group); }
// End scenario pipe

// One dispatch per physical tick from either scheduler path. The expansion supplies a
// standalone Tick with different event delivery, so the virtual Tick remains unmarked.
#include <atomic>
extern "C" void (*sNext_phys_step)(EEPhysics*)
    __asm__(EE_MOD_DECORATED("?RunSimulationTick@EEPhysics@@QEAAXXZ$next", AGE_NEXT_phys_step));
using StepCallback = void (*)(ee_physics*);
static std::atomic<StepCallback> testStep;

extern "C" int patch_phys_step(StepCallback hook)
{
    if (!hook) return 0;
    StepCallback empty = nullptr;
    return testStep.compare_exchange_strong(empty, hook) || empty == hook;
}

extern "C" int phys_step_hooked_by(StepCallback hook)
{
    return hook && hook == testStep.load();
}

void EEPhysics::RunSimulationTick()
{
    if (auto hook = testStep.load()) hook(layer::as<ee_physics*>(this));
    else sNext_phys_step(this);
}

extern "C" void physics_step(ee_physics *physics)
{
    sNext_phys_step(layer::obj<EEPhysics>(physics));
}

extern "C" uint32_t physics_get_seed(const ee_physics *o)
{
    return static_cast<uint32_t>(layer::obj<EEPhysics>(o)->mRandom.GetSeed());
}

// Same processed-input counter as EEPhysics::GetOutOfSynchChecksum.
extern EE_DATA long gU531CF0;
extern "C" unsigned input_msgs_done(void) { return static_cast<unsigned>(gU531CF0); }

extern "C" void (*sNext_skip_intro)(bool)
    __asm__(EE_MOD_DECORATED("?EEPlayIntroMovies@@YAX_N@Z$next", AGE_NEXT_skip_intro));
static bool skipMovies;
extern "C" int patch_skip_intro(void)
{
    skipMovies = true;
    return 1;
}

void EEPlayIntroMovies(bool inSkipMovies)
{
    // Preserve the renderer, input and window setup around the movie list.
    sNext_skip_intro(inSkipMovies || skipMovies);
}

using SeedCallback = void (*)(unsigned);
extern "C" void (*sNext_srand)(unsigned)
    __asm__(EE_MOD_DECORATED("?EESeedGameRandom@@YAXI@Z$next", AGE_NEXT_srand));
static SeedCallback testSeed;
extern "C" int patch_srand(SeedCallback hook, SeedCallback *original)
{
    if (!hook || !original) return 0;
    *original = [](unsigned seed) { sNext_srand(seed); };
    testSeed = hook;
    return 1;
}

void EESeedGameRandom(unsigned int inSeed)
{
    if (testSeed) testSeed(inSeed);
    else sNext_srand(inSeed);
}
