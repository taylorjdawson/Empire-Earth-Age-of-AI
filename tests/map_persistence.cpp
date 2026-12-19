// Use host file, decoder, feedback and send bodies against synthetic game data.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>
#include "ee/EEModOverride.h"
#include "api/layer.h"
#define __thiscall
extern "C" {
#include "declarations.inc"
void configure(int), color(int), order();
int current_color(), record_color(), loading(), count_loads();
unsigned quiet();
void build_palette(), reserve_slot(int);
float red();
}

enum { kErrorOK, kErrorNativeError, kErrorNotOpen, kErrorEndOfFile, kErrorBeyondEnd, kErrorFailed,
       kErrorNotWritable, kSlotNone };
enum { kFileOriginBegin, kFileOriginEnd, kFileOriginCurrent };
struct UString {};
struct FSFile {
    virtual long Read(unsigned char*, unsigned long, unsigned long&) = 0;
    virtual long Write(const unsigned char*, unsigned long, unsigned long&) = 0;
};
struct FSFileSpec : FSFile {
    virtual long SetPosition(long, unsigned long, bool) = 0;
    virtual long GetPosition(long&) const = 0;
    virtual long GetLength(unsigned long&) const = 0;
};
struct FSMemoryFile : FSFileSpec {
    unsigned char bytes[4096]{};
    unsigned char *mBuffer = bytes, *mStart = bytes, *mEnd = bytes, *mCurrent = bytes, *mLimit = bytes + sizeof bytes;
    bool mIsOpen = true, mGrowByDoubling = false;
    unsigned long mAllocatedLength = sizeof bytes, mBlockSize = 1;
    void IncreaseFileSize(unsigned long) { assert(false); }
    long Read(unsigned char*, unsigned long, unsigned long&) override;
    long Write(const unsigned char*, unsigned long, unsigned long&) override;
    long SetPosition(long, unsigned long, bool) override;
    long GetPosition(long&) const override;
    long GetLength(unsigned long&) const override;
};
struct EEGameStateLoader { bool Load(FSFile&); };
struct GERectangle {
    float b = 8, l = 1, r = 7, t = 2;
    float GetBottom() const { return b; }
    float GetLeft() const { return l; }
    float GetRight() const { return r; }
    float GetTop() const { return t; }
    void SetBottom(float x) { b = x; }
    void SetLeft(float x) { l = x; }
    void SetRight(float x) { r = x; }
    void SetTop(float x) { t = x; }
};
static struct { GERectangle GetViewRectangle() { return {}; } } gU4E8F08;
static struct { bool mExecutingLocalSelection; } gWorld;
struct NEMessage {
    bool mContinuesSelection = false;
    int executed = 0, audible = 0, released = 0;
    bool GetContinuesPlayerInput() { return mContinuesSelection; }
    void Execute() { ++executed; audible += gWorld.mExecutingLocalSelection; }
    void Dereference() { ++released; }
};
using IDs = std::vector<unsigned long>;
struct EEMSelectUnits : NEMessage {
    std::vector<long> mUnitIDs;
    unsigned char mBuffer[256]{}, mBufferSize = 0;
    IDs mUnitsLeftOver;
    EEMSelectUnits() = default;
    EEMSelectUnits(const GERectangle&, long, unsigned char);
    void PackUnits(IDs&, unsigned long);
};
struct EEPlayer {
    std::vector<long> selected;
    void SelectUnits(std::vector<long>& ids) { selected = ids; }
    void ExecuteLocalSelection(NEMessage*, bool);
    void StockLocal(NEMessage*, bool);
};
static EEPlayer player;
struct EEALasso {
    EEMSelectUnits *mMessage;
    std::vector<EEMSelectUnits*> mContinuations;
    void Virtual4();
};
struct Net {
    bool reject = false, multiplayer = false;
    bool GetIsMultiplayerSession() { return multiplayer; }
    int ProcessLocalUserInput(NEMessage *m, int) {
        if (!reject) player.ExecuteLocalSelection(m, true);
        m->Dereference();
        return reject ? kErrorFailed : kErrorOK;
    }
};
static Net net, *gCommunications = &net;
#include "host.inc"
#include "native.inc"

static UString name;
static unsigned long stamp = (1UL << 38) + 31;
static long saveError, memoryError;
static int writes, reads, preview;
static bool buildMesh = false, allowLoad = true, closeOnAppend = false;
static long save(const UString& title, unsigned long time, FSFile& header, FSFile& chunks)
{
    ++writes;
    assert(&title == &name && time == stamp && &header == &chunks);
    if (saveError) return saveError;
    auto& file = static_cast<FSMemoryFile&>(chunks);
    unsigned long written;
    assert(!file.Write(reinterpret_cast<const unsigned char*>("game"), 4, written));
    file.mIsOpen = !closeOnAppend;
    return 0;
}
static long memory(FSMemoryFile& mem, FSFile& from)
{
    ++reads;
    auto& file = static_cast<FSMemoryFile&>(from);
    unsigned long written;
    assert(!mem.Write(file.bytes, file.mEnd - file.bytes, written));
    mem.mCurrent = mem.bytes + 1;
    return memoryError;
}
static bool load(EEGameStateLoader*, FSFile& from)
{
    FSMemoryFile mem;
    long status = EELoadGameStateMemory(mem, from);
    assert(mem.mCurrent == mem.bytes + 1);
    assert(status == memoryError);
    if (loading()) preview = record_color();
    if (loading() && buildMesh && !status && allowLoad) build_palette();
    return !status && allowLoad;
}
static void stock(EEMSelectUnits *m, IDs& ids, unsigned long owner)
{
    m->mBufferSize = CompressUnits(ids, owner, m->mBuffer, m->mUnitsLeftOver);
}
decltype(sNext_save_write) sNext_save_write = save;
decltype(sNext_memfile_load) sNext_memfile_load = memory;
decltype(sNext_load_file) sNext_load_file = load;
decltype(sNext_selection_pack) sNext_selection_pack = stock;
decltype(sNext_selection_local) sNext_selection_local = [](EEPlayer *p, NEMessage *m, bool a) { p->StockLocal(m, a); };

EEMSelectUnits::EEMSelectUnits(const GERectangle& box, long type, unsigned char kind)
{
    assert(box.b == 8 && box.l == 1 && box.r == 7 && box.t == 2 && type == 9 && kind == 0x4e);
    IDs ids = {77, 3};
    PackUnits(ids, 1);
    DecompressUnits(mBuffer, mBufferSize, mUnitIDs);
}

static void roundTrip()
{
    EEGameStateLoader loader;
    FSMemoryFile off, file, unchanged, error;
    configure(0);
    color(25);
    assert(!WriteSaveGame(name, stamp, off, off) && off.mEnd == off.bytes + 4);
    assert(loader.Load(off) && count_loads() == 0 && current_color() == 25);
    configure(1);
    color(0);
    assert(!WriteSaveGame(name, stamp, unchanged, unchanged) && unchanged.mEnd == unchanged.bytes + 4);
    assert(!memcmp(off.bytes, unchanged.bytes, 4));
    color(25);
    assert(!WriteSaveGame(name, stamp, file, file));
    const unsigned char expected[] = {'g','a','m','e','T','P','A','L',8,0,0,0,1,1,0,12,25,0,0,0,24,0,0,0,'A','o','A','I'};
    assert(file.mEnd == file.bytes + sizeof expected && !memcmp(expected, file.bytes, sizeof expected));
    color(9);
    assert(loader.Load(file) && preview == 25 && current_color() == 25 && count_loads() == 1);
    assert(red() == 25 / 255.0f);
    int beforeMesh = reads;
    buildMesh = true;
    assert(loader.Load(file) && red() == 25 / 255.0f);
    reserve_slot(1);
    assert(loader.Load(file) && !current_color() && red() == 0.5f);
    reserve_slot(0);
    assert(loader.Load(file) && current_color() == 25 && red() == 25 / 255.0f);
    assert(loader.Load(off) && !preview && !current_color() && red() == 0.5f);
    assert(reads == beforeMesh + 4);
    buildMesh = false;
    color(7);
    allowLoad = false;
    int before = count_loads();
    assert(!loader.Load(file) && preview == 25 && current_color() == 7 && before == count_loads());
    allowLoad = true;
    for (long high : {1L << 32, -(1L << 32)}) {
        saveError = memoryError = high;
        assert(WriteSaveGame(name, stamp, error, error) == high && error.mEnd == error.bytes);
        assert(!loader.Load(file) && !preview && current_color() == 7 && before == count_loads());
    }
    saveError = memoryError = 0;
    closeOnAppend = true;
    assert(WriteSaveGame(name, stamp, error, error) == kErrorNotWritable);
    assert(writes == 6 && reads == 9);
    for (unsigned i : {8, 20, 27}) {
        file.bytes[i] ^= 0xff;
        assert(loader.Load(file) && !preview && !current_color());
        file.bytes[i] ^= 0xff;
    }
    for (unsigned n = 1; n < sizeof expected; ++n) {
        file.mEnd = file.bytes + n;
        assert(loader.Load(file) && !preview && !current_color());
    }
    puts("PASS stock bytes, TPAL round trip with shared and reserved palette slots, cursor, failed and truncated loads, LP64 time and statuses");
}

static void selection()
{
    for (unsigned n : {0, 1, 62, 63, 64, 250, 251, 503, 1024}) {
        IDs ids;
        for (unsigned i = 0; i < n; ++i) {
            unsigned group = i % 3 == 0 ? 0 : i % 3 == 1 ? 99 : 256 + i;
            ids.push_back((2u << 24) | (group << 8) | (255 - i % 256));
        }
        IDs input = ids;
        std::vector<long> reference;
        configure(0);
        do {
            EEMSelectUnits msg;
            msg.PackUnits(input, 2);
            DecompressUnits(msg.mBuffer, msg.mBufferSize, msg.mUnitIDs);
            assert(msg.mUnitIDs.size() <= 63);
            reference.insert(reference.end(), msg.mUnitIDs.begin(), msg.mUnitIDs.end());
            input = msg.mUnitsLeftOver;
        } while (!input.empty());
        configure(1);
        input = ids;
        std::vector<long> actual;
        do {
            EEMSelectUnits msg, repeat, base;
            msg.mContinuesSelection = repeat.mContinuesSelection = !actual.empty();
            msg.PackUnits(input, 2);
            repeat.PackUnits(input, 2);
            assert(msg.mBufferSize == repeat.mBufferSize && !memcmp(msg.mBuffer, repeat.mBuffer, msg.mBufferSize));
            assert(msg.mUnitsLeftOver == repeat.mUnitsLeftOver);
            if (input.size() <= 63) {
                stock(&base, input, 2);
                assert(base.mBufferSize == msg.mBufferSize && !memcmp(msg.mBuffer, base.mBuffer, msg.mBufferSize));
            }
            DecompressUnits(msg.mBuffer, msg.mBufferSize, msg.mUnitIDs);
            assert(input.empty() || msg.mUnitsLeftOver.size() < input.size());
            actual.insert(actual.end(), msg.mUnitIDs.begin(), msg.mUnitIDs.end());
            input = msg.mUnitsLeftOver;
        } while (!input.empty());
        assert(reference == actual && actual.size() == n);
    }
    IDs dense;
    for (unsigned i = 0; i < 251; ++i) dense.push_back(i);
    EEMSelectUnits full;
    full.PackUnits(dense, 2);
    assert(full.mBufferSize == 255 && full.mUnitsLeftOver == IDs{250});
    float rect[4]{};
    unsigned found, packed, bytes;
    for (int view : {1, 0}) {
        assert(native_selection_test(layer::obj<ee_player>(&player), rect, view, 9, &found, &packed, &bytes));
        assert(found == 2 && packed == 2 && bytes == 4 && player.selected == std::vector<long>({0x100004d, 0x1000003}));
    }
    net.multiplayer = true;
    player.selected.clear();
    assert(!native_selection_test(layer::obj<ee_player>(&player), rect, 1, 9, &found, &packed, &bytes));
    assert(player.selected.empty());
    for (bool reject : {true, false}) {
        EEMSelectUnits a, b, c;
        b.mContinuesSelection = c.mContinuesSelection = true;
        EEALasso lasso{&a, {&b, &c}};
        net.reject = reject;
        lasso.Virtual4();
        assert(!lasso.mMessage && lasso.mContinuations.empty());
        assert(a.released == 1 && b.released == 1 && c.released == 1);
        assert(a.executed == !reject && b.executed == !reject && c.executed == !reject);
        assert(a.audible == !reject && !b.audible && !c.audible && !gWorld.mExecutingLocalSelection);
        assert(quiet() == (reject ? 0 : 2));
    }
    configure(0);
    EEMSelectUnits b;
    b.mContinuesSelection = true;
    player.ExecuteLocalSelection(&b, true);
    assert(b.executed == 1 && b.audible == 1);
    puts("PASS stock decode parity through 1024 IDs, 255-byte limit, deterministic continuations, feedback and refusal");
}

int main()
{
    order();
    roundTrip();
    selection();
}
