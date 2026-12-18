// The C fixture supplies treaty state. Model only the players and their accounting.
// Compile the real host credit and both real AI overrides with their generated Darwin labels.
#include <cassert>
#include <climits>
#include <vector>
#include "ee/EEModOverride.h"
#include "ee/EEResourceType.h"
#include "api/layer.h"

namespace host {
struct EEPlayer {
    long stock[7]{};
    float fee = 0.0f;
    float GetTributeFee() const { return fee; }
    virtual void AddResource(long r, long n) { stock[r] += n; }
    void AddGatheredResource(long, long);
};
#include "host.inc"
}

struct EEPlayer : host::EEPlayer {
    void AddGatheredResource(long, long);
};
struct EEComputerPlayer : EEPlayer {
    void AddResource(long, long) override;
};

#include "adapters.inc"

static EEPlayer human;
static EEComputerPlayer computer;
static long booked[7];
static int credits;

static void original(EEPlayer* self, long r, long n)
{
    ++credits;
    self->host::EEPlayer::AddGatheredResource(r, n);
}

static void originalComputer(EEComputerPlayer* self, long r, long n)
{
    self->EEPlayer::AddResource(r, n);
    booked[r] += n;
}

decltype(sNext_gathered_resource) sNext_gathered_resource = original;
decltype(sNext_cp_add_resource) sNext_cp_add_resource = originalComputer;

extern "C" ee_player* player_at(int id)
{
    EEPlayer* p = id == 1 ? &human : id == 2 ? &computer : nullptr;
    return layer::as<ee_player*>(p);
}
extern "C" int player_get_index(const ee_player* p) { return p == player_at(1) ? 1 : 2; }
extern "C" void gather(int id, long r, long n)
{
    int before = credits;
    layer::obj<EEPlayer>(player_at(id))->AddGatheredResource(r, n);
    assert(credits == before + 1);
}
extern "C" void set_fee(int id, float fee)
{
    layer::obj<EEPlayer>(player_at(id))->fee = fee;
}
extern "C" void reset_players(void)
{
    human = {};
    computer = {};
    for (long& n : booked)
        n = 0;
    // Exercise the installed computer hook calling through to its original.
    patch_cp_add_resource(player_add_resource);
}
extern "C" long balance(int id, int r)
{
    assert(booked[r] == computer.stock[r]);
    return layer::obj<EEPlayer>(player_at(id))->stock[r];
}
