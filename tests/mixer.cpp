// Host objects below model only the interfaces used by the extracted stock and mod bodies.
#include <atomic>
#include <cassert>
#include <climits>
#include <cmath>
#include <vector>
#include <thread>
#include "api/layer.h"
#include "ee/EEModCamera.h"
#include "game/api/native_sound.h"
#define EE_MOD_NATIVE
#define __thiscall
#define internal static

struct UWideString {};
struct SEConductor { long SetMusicFolder(const UWideString&); };
struct Guard {};
struct Lock {
    int depth = 0;
    void Enter() { ++depth; }
    void Leave() { assert(depth-- == 1); }
} critical;
struct SESMInstanceNode {
    unsigned long mInstanceID = 1UL << 40;
    int refs = 0;
    void Dereference() { assert(critical.depth && refs-- > 0); }
} node;
struct SESample {
    float gain = 0;
    unsigned long GetMixerChannel() { return 0; }
    void SetTheVolume(float v) { gain = v; }
    float GetPan() { return .25f; }
} sample;
struct MixerChannel {
    SESample *mSample;
    bool mPlaying;
    double mPosition;
    float gain;
};
static std::vector<MixerChannel> gChannels{{&sample, false, 42}, {}};
static MixerChannel *ChannelOf(SESample *s) { return &gChannels.at(s->GetMixerChannel()); }
static void SetGains(MixerChannel& c, float volume, float pan) { assert(pan == .25f); c.gain = volume; }
struct SEMixer {
    unsigned long limit = 32;
    unsigned long GetMaximumChannelCount() { return limit; }
    unsigned long GetChannelCount() { return gChannels.size(); }
    unsigned long GetOutputRate() { return 48000; }
    long IsChannelBusyPlaying(unsigned long);
    long PlayChannel(unsigned long);
    long SetChannelSample(unsigned long, SESample*);
    long SetSampleVolume(SESample*, float);
} mixer;
struct SESoundManager {
    SEMixer *mMixer = &mixer;
    Lock *mLock = &critical;
    Lock *GetCriticalSection() { return mLock; }
    unsigned long GetMaxChannels() { return mMixer->GetMaximumChannelCount(); }
    long SetMaxChannels(unsigned long);
    unsigned long StockPlay(unsigned long, float, float, float, bool, char*);
    unsigned long Play(unsigned long, float, float, float, bool, char*);
    SESMInstanceNode *PlayAndReturnReferencedNode(unsigned long, float, float, float, bool, char*);
} manager;
#include "stock.inc"
long SEMixer::IsChannelBusyPlaying(unsigned long channel) { return SPIMIsChannelBusyPlaying(channel); }

struct EEScreenCapture { long mWidth; void *surface, *event; bool post; };
struct EEGraphics { void RenderTo(EEScreenCapture*); } graphics;
static bool gOrthographicView;
#include "chain.inc"
static int logs;
static void log_locked(const char*, ...) { ++logs; }
#include "diagnostics.inc"

static unsigned long requested;
static char name[] = "test";
static int musicCalls, updates;
static void checkSound()
{
    auto *mx = layer::as<ee_mixer*>(&mixer);
    auto *sm = layer::as<ee_sound_mgr*>(&manager);
    native_sound_lock(sm);
    assert(critical.depth == 1 && native_mixer_channels(mx) == 2 && native_mixer_rate(mx) == 48000);
    native_sound_unlock(sm);
    assert(native_mixer_limit(mx) == 32 && native_mixer_status(mx, 0) == kSPIMChannelIdle);
    sNext_sound_limit = [](SESoundManager *s, unsigned long n) { assert(s == &manager); requested = n; return -9L; };
    assert(manager.SetMaxChannels(1UL << 42) == -9 && requested == (1UL << 42));
    native_sound_clamp(1);
    assert(manager.SetMaxChannels(64) == -9 && requested == 32);
    assert(manager.SetMaxChannels(0) == -9 && !requested);
    mixer.limit = 0;
    assert(manager.SetMaxChannels(64) == -9 && requested == 64);
    sNext_sound_ref = [](SESoundManager *s, unsigned long id, float v, float p, float pitch, bool loop, char *n) {
        assert(s == &manager && p == .75f && pitch == 2 && loop && n == name);
        if (!v || id > 99) return static_cast<SESMInstanceNode*>(nullptr);
        ++node.refs;
        return &node;
    };
    sNext_sound_play = [](SESoundManager *s, unsigned long id, float v, float p, float pitch, bool loop, char *n) {
        return s->StockPlay(id, v, p, pitch, loop, n);
    };
    sNext_mixer_play = [](SEMixer *m, unsigned long c) { assert(m == &mixer); return SPIMPlayChannel(c); };
    sNext_mixer_volume = [](SEMixer*, SESample *s, float v) { return SPIMSetSampleVolume(s, v); };
    sNext_mixer_set = [](SEMixer*, unsigned long c, SESample *s) {
        assert(c == (1UL << 40) && s == &sample);
        return long(kSPIMSampleOnOtherChannel);
    };
    unsigned count, lost;
    assert(manager.Play(1, 1, .75f, 2, true, name) == node.mInstanceID && !node.refs);
    assert(mixer.PlayChannel(1) == kSPIMNoSample);
    native_sound_take(&count, &lost);
    assert(!count && !lost);
    native_sound_watch(2);
    g_sound_log = 2;
    assert(manager.Play(1, 1, .75f, 2, true, name) == node.mInstanceID && !node.refs && !outerPlay);
    assert(manager.Play(2, 0, .75f, 2, true, name) == ULONG_MAX);
    assert(manager.Play(1UL << 32, 1, .75f, 2, true, name) == ULONG_MAX);
    assert(manager.PlayAndReturnReferencedNode(3, 1, .75f, 2, true, name) == &node && node.refs == 1);
    critical.Enter(); node.Dereference(); critical.Leave();
    assert(!manager.PlayAndReturnReferencedNode(101, 1, .75f, 2, true, name));
    assert(mixer.PlayChannel(0) == kSPIMOK && gChannels[0].mPosition == 0);
    assert(native_mixer_status(mx, 0) == kSPIMChannelPlaying);
    assert(mixer.PlayChannel(0) == kSPIMChannelBusy);
    assert(mixer.PlayChannel(1) == kSPIMNoSample && mixer.PlayChannel(2) == kSPIMBadParameter);
    assert(mixer.SetSampleVolume(&sample, .625f) == 0 && sample.gain == .625f && gChannels[0].gain == .625f);
    assert(mixer.SetChannelSample(1UL << 40, &sample) == kSPIMSampleOnOtherChannel);
    sound_collect();
    assert(logs == 11 && g_snd_req_total == 5 && g_snd_drop_total == 3 && g_snd_zero_vol == 1);
    assert(!g_snd_req[0] && g_snd_req[1] == 1 && !g_snd_req[2] && g_snd_req[3] == 1 && g_snd_drop[101] == 1);
    assert(g_mix_set_total == 1 && g_mix_set_fail[13] && g_mix_play_fail[2] && g_mix_play_fail[3] && g_mix_play_fail[10]);
    native_sound_watch(1);
    mixer.SetSampleVolume(&sample, .5f);
    for (int i = 0; i < 2050; ++i) mixer.PlayChannel(1);
    const auto *batch = native_sound_take(&count, &lost);
    assert(count == 2048 && lost == 2 && batch[0].operation == MIX_START);
    auto run = [] { for (int i = 0; i < 1000; ++i) mixer.PlayChannel(1); };
    std::thread worker(run);
    run();
    worker.join();
    native_sound_take(&count, &lost);
    assert(count + lost == 2000);
    mixer.PlayChannel(1);
    native_sound_watch(0);
    mixer.PlayChannel(1);
    native_sound_take(&count, &lost);
    assert(!count && !lost);
    sNext_music_folder = [](SEConductor*, const UWideString&) { ++musicCalls; return -15L; };
    SEConductor conductor;
    UWideString folder;
    assert(conductor.SetMusicFolder(folder) == -15 && musicCalls == 1);
    static UWideString backup;
    static bool retry;
    assert(!patch_set_music_folder(nullptr));
    assert(patch_set_music_folder([](void* owner, const void* path) {
        int32_t result = set_music_folder(owner, path);
        if (result && retry && !set_music_folder(owner, &backup)) return 0;
        return result;
    }));
    assert(conductor.SetMusicFolder(folder) == -15 && musicCalls == 2);
    sNext_music_folder = [](SEConductor*, const UWideString&) { return 1L << 32; };
    assert(conductor.SetMusicFolder(folder) == 1L << 32);
    retry = true;
    static bool success;
    sNext_music_folder = [](SEConductor*, const UWideString& path) {
        return &path == &backup ? (success ? 0L : -3L) : -(1L << 35);
    };
    assert(conductor.SetMusicFolder(folder) == -(1L << 35));
    success = true;
    assert(conductor.SetMusicFolder(folder) == 0);
}

static void checkCapture()
{
    constexpr long wide = (1L << 33) - 1; // low 32 bits resemble the screen sentinel
    EEScreenCapture map{wide, nullptr, &node, true}, screen{-1, nullptr, &manager, false};
    sNext_camera_range = [](long) { return -1.0f; };
    sNext_capture = [](EEGraphics *g, EEScreenCapture *c) {
        assert(g == &graphics);
        if (c->mWidth == -1) {
            c->surface = &sample;
            return;
        }
        assert(c->mWidth == wide && c->event == &node && c->post);
        gOrthographicView = true;
        assert(EEGetCameraRange(kCameraRangeEye) == -20 && EEGetCameraRange(kCameraRangeRear) == 40);
        assert(EEGetCameraRange(kCameraRangeFov) == 1 && !updates);
        EEScreenCapture inner{-1};
        g->RenderTo(&inner);
        assert(inner.surface == &sample && mapCapture);
        c->mWidth /= 2;
        c->surface = &mixer;
        gOrthographicView = false;
        assert(EEGetCameraRange(kCameraRangeEye) == -200 && EEGetCameraRange(kCameraRangeRear) == 400);
    };
    graphics.RenderTo(&screen);
    assert(screen.surface == &sample && screen.event == &manager && !mapCapture);
    camera_shape_open([] { ++updates; });
    cameraEye = -200; cameraRear = 400; cameraFov = 1;
    native_camera_publish();
    native_camera_capture(-20, 40);
    graphics.RenderTo(&map);
    assert(map.surface == &mixer && map.mWidth == wide / 2 && map.event == &node && !mapCapture);
    assert(EEGetCameraRange(kCameraRangeFov) == 1 && updates == 1);
}

int main() { checkSound(); checkCapture(); }
