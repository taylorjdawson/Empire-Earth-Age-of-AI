// Model a chain that rebuilds the script list, leaving all selection and registration to the real adapters.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include "ee/EEModOverride.h"
#include "api/layer.h"
extern "C" void configure(int, int, const char*);
extern "C" int should_send(void*);
extern "C" int options_received();
extern "C" {
#include "declarations.inc"
}

// The host registry is available during module startup only. No log stream is open.
namespace layer {
static int host, mod, registrations;
static int *gModHost = &host, *gMod = &mod;
static bool gModMessageRegistered;
static mod_msg_fn gModMessageOn[16];
static void RegisterModMessage(int* h, int& m)
{
    assert(h == &host && &m == &mod);
    ++registrations;
    gModMessageRegistered = true;
}
}
#include "messages.inc"

static void check_options()
{
    assert(layer::registrations == 1);
    auto receive = layer::gModMessageOn[MOD_MSG_MAP_OPTIONS];
    assert(receive);
    uint8_t payload[] = {1, 2, 8, 9, 1, 17, 0, 0, 0};
    receive(1, payload, sizeof payload);
    receive(0xfe, payload, sizeof payload - 1);
    assert(!options_received());
    receive(0xfe, payload, sizeof payload);
    assert(options_received());
}

struct FSFileSpec { long result = 0; std::vector<std::string> names; };
struct UWideString {
    const char* mString;
    operator const char*() const { return mString; }
};
struct Name : std::string {
    using std::string::operator=;
    operator const char*() const { return c_str(); }
};
struct EERMGenerator { Name mName; std::string mDisplayName, mModuleName; };
struct EEGameOptions {};
struct EEPlayer {};
struct EEMap {};
struct GE3DPoint { float mX, mY, mZ; };
struct EERandomMap {
    static inline std::vector<EERMGenerator> sRandomMapGenerators;
    static long Initialize(const FSFileSpec&);
    static long CreateRandomMap(EEGameOptions*, std::vector<EEPlayer*>&, unsigned long,
                                const UWideString&, unsigned long, EEMap*, GE3DPoint&);
};
static auto& types = EERandomMap::sRandomMapGenerators;
static unsigned long EERMGetNumberOfGenerators() { return types.size(); }
#include "native.inc"

static FSFileSpec folder;
static int loads, stockCreates;
static long load(const FSFileSpec& source)
{
    assert(&source == &folder);
    ++loads;
    types.clear();
    auto names = source.names;
    std::sort(names.begin(), names.end());
    for (auto& name : names) map_types_add(name.c_str(), name.c_str(), "Stock");
    return source.result;
}

static long create(EEGameOptions*, std::vector<EEPlayer*>&, unsigned long, const UWideString&,
                   unsigned long, EEMap*, GE3DPoint&)
{
    ++stockCreates;
    return 17;
}
decltype(sNext_random_map_types_load) sNext_random_map_types_load = load;
decltype(sNext_random_map_create) sNext_random_map_create = create;

static void initialize(int count, long result = 0)
{
    folder.result = result;
    int before = loads;
    assert(EERandomMap::Initialize(folder) == result);
    assert(loads == before + 1 && map_types_count() == count);
}

static void choose(const char* name, bool ours)
{
    UWideString key{name};
    std::vector<EEPlayer*> players;
    GE3DPoint start{};
    int before = stockCreates;
    assert(EERandomMap::CreateRandomMap(nullptr, players, 0, key, 42, nullptr, start) == (ours ? 23 : 17));
    assert(stockCreates == before + !ours && should_send(&key) == ours);
}

int main(int argc, char**)
{
    folder.names = {"Zulu", "Beta"};
    if (argc == 2) {
        configure(1, 0, nullptr); // normal native startup, before the stock list exists
        assert(types.empty());
        check_options();
        initialize(3);
        assert(types.back().mName == "Age of AI" && types.back().mDisplayName == "Age of AI");
        choose("Age of AI", true);
        puts("PASS native cold start, fallback title and map options without logging");
        return 0;
    }
    initialize(2);
    configure(0, 0, nullptr);
    initialize(2);
    configure(1, 1, nullptr);
    initialize(2);
    assert(!layer::registrations && !layer::gModMessageOn[MOD_MSG_MAP_OPTIONS]);
    assert(!patch_random_map_types_load(nullptr));
    configure(1, 0, nullptr); // a late installation sees the populated list
    assert(types.size() == 3 && types.back().mDisplayName == "Age of AI");
    configure(1, 0, "A localized title");
    check_options();
    assert(types.size() == 3 && !patch_random_map_types_load([](void*) { return 1; }));
    for (int i = 0; i < 2; ++i) {
        initialize(3);
        assert(types[0].mName == "Beta" && types[1].mName == "Zulu");
        assert(types[2].mName == "Age of AI" && types[2].mDisplayName == "A localized title");
        assert(types[2].mModuleName == "Default");
        choose("AGE OF AI", true);
        choose("Zulu", false);
        std::reverse(folder.names.begin(), folder.names.end());
    }
    initialize(2, -9);
    if constexpr (sizeof(long) > 4) {
        initialize(2, 1LL << 32);
        initialize(2, -(1LL << 33) + 5);
    }
    choose("Age of AI", false);
    folder.names = {};
    initialize(0);
    folder.names = {"aGe Of Ai", "Beta"};
    initialize(2);
    assert(types[1].mModuleName == "Stock");
    choose("Age of AI", false);
    folder.names = {"Delta"};
    initialize(2);
    choose("Age of AI", true);
    puts("PASS config gates, sorted prefix, load chaining, repeated loads, collision, creation and lobby selection");
}
