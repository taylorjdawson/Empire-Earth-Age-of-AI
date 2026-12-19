// Native alliance checks, team membership, gates and healing. See dll/game/neutral.c.
#include <windows.h>
#include "lle/LowLevelEngine.h"
#include "lle/GE2DPoint.h"
#include "lle/GE3DPoint.h"
#include "lle/GEVector.h"
#include "lle/GEColor.h"
#include "lle/GETextureCoordinate.h"
#include "lle/GE3DPlane.h"
#include "lle/GETerrainMesh.h"
#include "lle/U2DPoint.h"
#include "ee/EEPlayer.h"
#include "ee/EEUnit.h"
#include "ee/RTSWorld.h"
#include "ee/EEWorld.h"
#include "ee/EEUnitGoal.h"
#include "ee/EEUGLocation.h"
#include "ee/EEUCBuilding.h"
#include "ee/EEUCGate.h"
#include "ee/EEUGHealUnit.h"
#include "ee/EEModOverride.h"
#include <vector>
#include "api/layer.h"

// over: EEWorld::SetDiplomaticStance
// over: EEPlayer::IsAlliedWith
extern "C" {
typedef void (*stance_hook)(ee_world*, int, int, int);
typedef int (*allied_hook)(ee_player*, ee_player*);
}
static stance_hook sStance;
static allied_hook sAllied;
extern "C" void (*sNext_stance)(EEWorld*, unsigned long, long, long)
    __asm__(EE_MOD_DECORATED("?SetDiplomaticStance@EEWorld@@QEAAXKJJ@Z$next", AGE_NEXT_stance));
extern "C" bool (*sNext_allied)(EEPlayer*, EEPlayer*)
    __asm__(EE_MOD_DECORATED("?IsAlliedWith@EEPlayer@@QEAA_NPEAV1@@Z$next", AGE_NEXT_allied));

static void originalStance(ee_world* world, int from, int to, int stance)
{
    sNext_stance(layer::obj<EEWorld>(world), from, to, stance);
}
extern "C" int patch_set_stance(stance_hook hook, stance_hook* original)
{
    if (!hook || !original) return 0;
    *original = originalStance;
    sStance = hook;
    return 1;
}
void EEWorld::SetDiplomaticStance(unsigned long inPlayerID, long inOther, long inStance)
{
    // Leave non-participants, special slots and non-binary stances entirely to the host.
    if (!sStance || !inPlayerID || inPlayerID >= 16 || inOther <= 0 || inOther >= 16
        || inPlayerID == static_cast<unsigned long>(inOther) || (inStance != 0 && inStance != 1))
        return sNext_stance(this, inPlayerID, inOther, inStance);
    sStance(layer::as<ee_world*>(this), static_cast<int>(inPlayerID), static_cast<int>(inOther), static_cast<int>(inStance));
}
static int originalAllied(ee_player* a, ee_player* b)
{
    return sNext_allied(layer::obj<EEPlayer>(a), layer::obj<EEPlayer>(b));
}
extern "C" int patch_allied_both(allied_hook hook, allied_hook* original)
{
    if (!hook || !original) return 0;
    *original = originalAllied;
    sAllied = hook;
    return 1;
}
bool EEPlayer::IsAlliedWith(EEPlayer* inPlayer)
{
    if (!sAllied) return sNext_allied(this, inPlayer);
    return sAllied(layer::as<ee_player*>(this), layer::as<ee_player*>(inPlayer)) != 0;
}
extern "C" int player_allied_both(ee_player* a, ee_player* b)
{
    return layer::obj<EEPlayer>(a)->IsAlliedWith(layer::obj<EEPlayer>(b));
}

// The C policy owns the depth, thread check and temporary stance view. Keep the actual team vector,
// gate class and exact unit types here. The directional check runs only for passability and heal search.
extern "C" {
typedef int (*neutral_begin)(void);
typedef int (*neutral_pair_begin)(ee_unit*, ee_unit*);
typedef void (*neutral_end)(void);
}
static neutral_begin sBegin;
static neutral_pair_begin sPair;
static neutral_end sEnd;
extern "C" int native_neutral_scans(neutral_begin begin, neutral_pair_begin pair, neutral_end end)
{
    if (!begin || !pair || !end) return 0;
    sBegin = begin;
    sPair = pair;
    sEnd = end;
    return 1;
}
namespace {
struct AllianceView {
    bool active;
    AllianceView() : active(sBegin && sBegin()) {}
    AllianceView(EEUnit* from, EEUnit* to)
        : active(sPair && sPair(layer::as<ee_unit*>(from), layer::as<ee_unit*>(to))) {}
    ~AllianceView() { if (active) sEnd(); }
    AllianceView(const AllianceView&) = delete;
    AllianceView& operator=(const AllianceView&) = delete;
};
}

// over: EEWorld::RebuildTeams
extern "C" void (*sNext_teams)(EEWorld*)
    __asm__(EE_MOD_DECORATED("?RebuildTeams@EEWorld@@QEAAXXZ$next", AGE_NEXT_teams));
void EEWorld::RebuildTeams()
{
    AllianceView view;
    sNext_teams(this);
}
// over: EEWorld::AddTeam
extern "C" void (*sNext_add_team)(EEWorld*, const std::vector<unsigned long>&)
    __asm__(EE_MOD_DECORATED("?AddTeam@EEWorld@@QEAAXAEBV?$vector@KV?$allocator@K@std@@@std@@@Z$next", AGE_NEXT_add_team));
void EEWorld::AddTeam(const std::vector<unsigned long>& inPlayers)
{
    AllianceView view;
    sNext_add_team(this, inPlayers);
}
// over: EEComplexUnit::IsPassableBy
extern "C" bool (*sNext_passable)(EEComplexUnit*, EEComplexUnit*)
    __asm__(EE_MOD_DECORATED("?IsPassableBy@EEComplexUnit@@UEAA_NPEAV1@@Z$next", AGE_NEXT_passable));
bool EEComplexUnit::IsPassableBy(EEComplexUnit* inUnit)
{
    AllianceView view(this, inUnit);
    return sNext_passable(this, inUnit);
}
// over: EEUCGate::AreEnemiesNear
extern "C" bool (*sNext_gate_enemies)(EEUCGate*, EEComplexUnit*)
    __asm__(EE_MOD_DECORATED("?AreEnemiesNear@EEUCGate@@QEAA_NPEAVEEComplexUnit@@@Z$next", AGE_NEXT_gate_enemies));
bool EEUCGate::AreEnemiesNear(EEComplexUnit* inUnit)
{
    AllianceView view;
    return sNext_gate_enemies(this, inUnit);
}
// over: EEUCGate::IsPasserNear
extern "C" bool (*sNext_gate_passer)(EEUCGate*, EEComplexUnit*)
    __asm__(EE_MOD_DECORATED("?IsPasserNear@EEUCGate@@QEAA_NPEAVEEComplexUnit@@@Z$next", AGE_NEXT_gate_passer));
bool EEUCGate::IsPasserNear(EEComplexUnit* inUnit)
{
    AllianceView view;
    return sNext_gate_passer(this, inUnit);
}
// over: EECanHeal
extern "C" bool (*sNext_healable)(EEUnit*, EEComplexUnit*)
    __asm__(EE_MOD_DECORATED("?EECanHeal@@YA_NPEAVEEUnit@@PEAVEEComplexUnit@@@Z$next", AGE_NEXT_healable));
bool EECanHeal(EEUnit* inUnit, EEComplexUnit* inTarget)
{
    AllianceView view(inTarget, inUnit);
    return sNext_healable(inUnit, inTarget);
}
// over: EEUGHealUnit::Work
extern "C" void (*sNext_heal_work)(EEUGHealUnit*, EEComplexUnit*)
    __asm__(EE_MOD_DECORATED("?Work@EEUGHealUnit@@UEAAXPEAVEEComplexUnit@@@Z$next", AGE_NEXT_heal_work));
void EEUGHealUnit::Work(EEComplexUnit* inUnit)
{
    AllianceView view;
    sNext_heal_work(this, inUnit);
}
