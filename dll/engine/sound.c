// Sound diagnostics (autotest sound_log=drops). The game's sound manager (gSoundManager 0x919848, Low-Level Engine.dll
// SESoundManager) plays through the Miles mixer plugin (Miles Sound System Mixer.dll); "Max Number Of Sounds
// (percent)" sets the channel count to percent x the mixer's maximum (min 8, exe 0x5c0000 area / 0x530000 area via
// SetMaxChannels). The mixer's maximum is DirectSound's free hardware buffers if 1..64, else 16 - on Windows since
// Vista always 16. The log counts per sound id the plays the game asks for and the ones the manager drops (Play
// returns -1 / PlayAndReturnReferencedNode NULL), and the mixer's refusals (SetChannelSample / PlayChannel != 0).
#define LLE_DLL "Low-Level Engine.dll"   // the sound manager's imports (by name, the slots checked against it)
#define SND_IDS 2048

internal int g_sound_log;
internal uint32_t g_snd_req[SND_IDS], g_snd_drop[SND_IDS], g_snd_req_total, g_snd_drop_total, g_snd_zero_vol;
internal uint32_t g_mix_set_fail[16], g_mix_play_fail[16], g_mix_set_total;
#ifndef EE_MOD_NATIVE
internal snd_play_fn g_snd_play, g_snd_playref;
typedef int (__cdecl *mix_set_fn)(int, void *);
typedef int (__cdecl *mix_play_fn)(int);
internal mix_set_fn g_mix_set;
internal mix_play_fn g_mix_play;
typedef int (__cdecl *mix_vol_fn)(void *, float);
internal mix_vol_fn g_mix_vol;
internal uintptr_t g_mss_mixer;                   // Miles Sound System Mixer.dll base: its channels at value_engine_sound_rva_mix_channels
internal int (__stdcall *g_ail_status)(void *);   // AIL_sample_status: 4 = playing
internal int snd_status(int ch) {
    uint8_t *ve = NULL, *v = g_mss_mixer ? mix_channels(g_mss_mixer, &ve) : NULL;
    if (!v || !g_ail_status || ch < 0 || v + ch * 8 >= ve) return -1;
    return g_ail_status(*(void **)(v + ch * 8));
}

#endif

// Why the manager dropped a play (Low-Level Engine.dll's SESoundManager, thiscall(sm, id), exported by name - each
// build has them elsewhere): the sound's copies in use and its copies, its category's channels in use and maximum,
// the category.
enum { SM_INSTANCES, SM_MAX_INSTANCES, SM_CAT_INSTANCES, SM_MAX_CAT_INSTANCES, SM_CATEGORY, SM_QUERIES };
internal const char *const k_sm_query[SM_QUERIES] = {
    "?GetNumberOfInstances@SESoundManager@@AAEKK@Z", "?GetMaxInstances@SESoundManager@@AAEKK@Z",
    "?GetNumberOfCategoryInstances@SESoundManager@@AAEKK@Z", "?GetMaxCategoryInstances@SESoundManager@@AAEKK@Z",
    "?GetCategory@SESoundManager@@AAEKK@Z",
};
typedef uint32_t (__thiscall *sm_query_fn)(void *, uint32_t);
internal sm_query_fn g_sm_query[SM_QUERIES];   // all or none
internal uint32_t g_drop_copies, g_drop_cat, g_drop_chan, g_cat_drop[64];
internal void snd_count(void *sm, uint32_t id, float vol, int failed) {
    g_snd_req_total++;
    if (vol == 0.0f) { g_snd_zero_vol++; if (failed) g_snd_drop_total++; return; }   // out of earshot: skipped
    if (id < SND_IDS) g_snd_req[id]++;
    if (!failed) return;
    g_snd_drop_total++;
    if (id < SND_IDS) g_snd_drop[id]++;
    if (!g_sm_query[0]) return;
    uint32_t used = g_sm_query[SM_INSTANCES](sm, id), copies = g_sm_query[SM_MAX_INSTANCES](sm, id);
    uint32_t cused = g_sm_query[SM_CAT_INSTANCES](sm, id), cmax = g_sm_query[SM_MAX_CAT_INSTANCES](sm, id);
    uint32_t cat = g_sm_query[SM_CATEGORY](sm, id);
    if (used >= copies) g_drop_copies++;
    else if (cused >= cmax) { g_drop_cat++; g_cat_drop[cat & 63]++; }
    else g_drop_chan++;
}
#ifdef EE_MOD_NATIVE
// Called only by the tick. No sample, node, string or log pointer crosses from the mixer.
internal void sound_collect(void) {
    unsigned count, lost;
    const sound_event *events = native_sound_take(&count, &lost);
    if (lost) log_locked("# sound: %u diagnostic events lost (busy or full)\n", lost);
    for (unsigned i = 0; i < count; i++) {
        const sound_event *e = events + i;
        if (e->operation == SOUND_PLAY || e->operation == SOUND_REFERENCE) {
            // Out-of-table ids still count in the totals. Native has no Miles query imports.
            snd_count(NULL, e->index < SND_IDS ? (uint32_t)e->index : SND_IDS, e->volume, e->result != 0);
            if (g_sound_log >= 2)
                log_locked("# snd: %s id %lu vol %.3f pan %.2f pitch %.2f loop %d -> %s\n",
                           e->operation == SOUND_PLAY ? "play" : "playref", e->index, e->volume, e->pan,
                           e->pitch, e->looping, e->result ? "failed" : "ok");
        } else {
            if (e->operation == MIX_ASSIGN) {
                g_mix_set_total++;
                if (e->result) g_mix_set_fail[e->result & 15]++;
            } else if (e->operation == MIX_START && e->result) g_mix_play_fail[e->result & 15]++;
            if (g_sound_log >= 2)
                log_locked("# snd: mixer %s channel %lu vol %.3f -> %ld\n",
                           e->operation == MIX_ASSIGN ? "assign" : e->operation == MIX_START ? "start" : "volume",
                           e->index, e->volume, e->result);
        }
    }
}
#else
internal uint32_t __thiscall hook_snd_play(void *sm, uint32_t id, float vol, float pan, float pitch, int queue,
                                         void *name) {
    uint32_t r = g_snd_play(sm, id, vol, pan, pitch, queue, name);
    snd_count(sm, id, vol, r == 0xFFFFFFFFu);
    if (g_sound_log >= 2 && g_log)
        log_locked("# snd: %.3f min play id %u vol %.3f pan %.2f pitch %.2f queue %d -> %d\n", game_time() / 60000.0, id, vol,
                pan, pitch, queue & 0xFF, (int)r);
    return r;
}
internal uint32_t __thiscall hook_snd_playref(void *sm, uint32_t id, float vol, float pan, float pitch,
                                            int queue, void *name) {
    uint32_t r = g_snd_playref(sm, id, vol, pan, pitch, queue, name);
    snd_count(sm, id, vol, r == 0);
    if (g_sound_log >= 2 && g_log)
        log_locked("# snd: %.3f min playref id %u vol %.3f pan %.2f pitch %.2f queue %d -> node %08x channel %d, caller %06x\n",
                game_time() / 60000.0, id, vol, pan, pitch, queue & 0xFF, r, r ? sound_node_get_channel((void *)(uintptr_t)r) : -9,
                (unsigned)(uintptr_t)__builtin_return_address(0));
    return r;
}
internal int __cdecl hook_mix_set(int ch, void *sample) {
    int r = g_mix_set(ch, sample);
    g_mix_set_total++;
    if (g_sound_log >= 2 && g_log) log_locked("# snd:   mixer channel %d sample %p -> %d\n", ch, sample, r);
    if (r) g_mix_set_fail[r & 15]++;
    return r;
}
internal int __cdecl hook_mix_play(int ch) {
    int r = g_mix_play(ch);
    if (r) g_mix_play_fail[r & 15]++;
    if (g_sound_log >= 2 && g_log) log_locked("# snd:   mixer start channel %d -> %d, Miles status %d\n", ch, r, snd_status(ch));
    return r;
}
internal int __cdecl hook_mix_vol(void *sample, float vol) {
    int r = g_mix_vol(sample, vol);
    if (g_sound_log >= 2 && g_log && sample)
        log_locked("# snd:   volume %.3f on channel %d\n", vol, sample_get_channel(sample));
    return r;
}

// Install together. A native manager can exist without the retail mixer entry points.
internal int sound_mix_hooks(ee_mixer *mx) {
    void **set = mixer_fn_at(mx, MIXER_SET_CHANNEL_SAMPLE);
    void **play = mixer_fn_at(mx, MIXER_PLAY_CHANNEL);
    void **vol = mixer_fn_at(mx, MIXER_SET_SAMPLE_VOLUME);
    if (!set || !*set || !play || !*play || !vol || !*vol) return 0;
    g_mix_set = (mix_set_fn)*set;
    g_mix_play = (mix_play_fn)*play;
    g_mix_vol = (mix_vol_fn)*vol;
    *set = (void *)hook_mix_set;
    *play = (void *)hook_mix_play;
    *vol = (void *)hook_mix_vol;
    return 1;
}

#endif

// Called from the AI tick: hooks once the sound manager exists, then logs the counts once a game minute.
internal void sound_tick(uint32_t now) {
    static int hooked;
    static uint32_t last;
    ee_sound_mgr *sm = g_sound_log && g_log ? sound_manager() : NULL;
    if (!sm) {
#ifdef EE_MOD_NATIVE
        if (hooked) {
            native_sound_watch(0);
            hooked = 0;
        }
#endif
        return;
    }
    if (!hooked) {
        hooked = 1;
#ifdef EE_MOD_NATIVE
        native_sound_watch(g_sound_log);
        native_sound_lock(sm);
#else
        int a = patch_snd_play(hook_snd_play, &g_snd_play);
#ifdef _WIN32   // (Linux and macOS: no Low-Level Engine.dll exporting the manager's queries - why a drop, unknown)
        HMODULE lle = GetModuleHandleA(LLE_DLL);
        int q = 0;
        for (int i = 0; lle && i < SM_QUERIES; i++) q += (g_sm_query[i] = (sm_query_fn)(void *)GetProcAddress(lle, k_sm_query[i])) != NULL;
        if (q != SM_QUERIES) memset(g_sm_query, 0, sizeof g_sm_query);
#endif
#endif
        ee_sound_cat **cv = sound_mgr_get_cats_begin(sm), **ce = sound_mgr_get_cats_end(sm);
        for (int i = 0; cv && cv + i < ce; i++)   // categories: share, max channels, in use, priority
            if (cv[i]) fprintf(g_log, "# sound: category %d: %.2f of the channels = %d, in use %d, priority %d\n", i,
                               sound_cat_get_share(cv[i]), sound_cat_get_max(cv[i]), sound_cat_get_used(cv[i]), sound_cat_get_priority(cv[i]));
#ifdef EE_MOD_NATIVE
        ee_mixer *mx = sound_mgr_get_mixer(sm);
        unsigned long maximum = mx ? native_mixer_limit(mx) : 0, rate = mx ? native_mixer_rate(mx) : 0;
        native_sound_unlock(sm);
        if (mx) fprintf(g_log, "# sound: native mixer maximum %lu, output %lu Hz\n", maximum, rate);
#else
        int b = patch_snd_playref(hook_snd_playref, &g_snd_playref);
        if (!a || !b) fprintf(g_log, "# sound: play hooks %d/2 - FAILED (exe differs)\n", a + b);
        ee_mixer *mx = sound_mgr_get_mixer(sm);
        if (mx) {
            if (!sound_mix_hooks(mx)) fprintf(g_log, "# sound: mixer hooks unavailable\n");
#ifdef _WIN32   // (Linux and macOS have no Miles modules: the channels' Miles status unknown, -1)
            g_mss_mixer = (uintptr_t)GetModuleHandleA("Miles Sound System Mixer.dll");
            HMODULE mss = GetModuleHandleA("mss32.dll");
            if (mss) g_ail_status = (int (__stdcall *)(void *))GetProcAddress(mss, "_AIL_sample_status@4");
#endif
        }
#endif
        fprintf(g_log, "# sound: log on, %u channels, why a play was dropped: %s\n", sound_mgr_get_channels(sm),
                g_sm_query[0] ? "known" : "not known (the manager's queries not exported)");
        last = now;
        return;
    }
#ifdef EE_MOD_NATIVE
    sound_collect();
#endif
    if (now - last < 60000) return;
    last = now;
    char top[512] = "";
    int o = 0;
    static uint8_t listed[SND_IDS];
    memset(listed, 0, sizeof listed);
    for (int k = 0; k < 12; k++) {   // the sound ids with the most drops
        uint32_t best = 0, bi = 0;
        for (uint32_t i = 0; i < SND_IDS; i++)
            if (!listed[i] && g_snd_drop[i] > best) best = g_snd_drop[i], bi = i;
        if (!best) break;
        listed[bi] = 1;
        o += snprintf(top + o, sizeof top - o, " %u:%u/%u", bi, best, g_snd_req[bi]);
    }
    uint32_t set_fail = 0;
    for (int i = 0; i < 16; i++) set_fail += g_mix_set_fail[i];
#ifdef EE_MOD_NATIVE
    uint32_t play_fail = 0;   // Includes SPIM's no-sample (3).
    for (int i = 0; i < 16; i++) play_fail += g_mix_play_fail[i];
#else
    uint32_t play_fail = g_mix_play_fail[0] + g_mix_play_fail[1] + g_mix_play_fail[2] + g_mix_play_fail[10];
    char cats[256] = "";
    int co = 0;
    for (int i = 0; i < 64; i++) if (g_cat_drop[i]) co += snprintf(cats + co, sizeof cats - co, " %d:%u", i, g_cat_drop[i]);
    fprintf(g_log, "# sound: %.1f min: audible drops: sound's copies all busy %u, category full %u (%s ), no channel %u\n",
            now / 60000.0, g_drop_copies, g_drop_cat, cats, g_drop_chan);
#endif
    fprintf(g_log, "# sound: %.1f min, %u channels: %u plays, %u dropped (%u at volume 0); mixer refused %u of %u"
                   " (busy %u, sample on another channel %u), start failed %u; most dropped (id:dropped/asked):%s\n",
            now / 60000.0, sound_mgr_get_channels(sm), g_snd_req_total, g_snd_drop_total, g_snd_zero_vol,
            set_fail, g_mix_set_total, g_mix_set_fail[5], g_mix_set_fail[13], play_fail, top);
}

#ifndef EE_MOD_NATIVE
// CHANNEL FIX (ageofai.ini [sound] sound_clamp_channels, default on). The options slider "Max Number Of Sounds" goes to 200%:
// channels = round(percent x the mixer's maximum), so 200% asks for 32 while the Miles mixer creates at most its
// maximum (16 on Windows since Vista, see above). The manager then plays on channels 16..31 that don't exist: the
// mixer refuses the sample (error 10), nothing sounds, and the node stays "playing" there - a looping sound (unit
// movement, ambience) keeps its copy for good, so that sound never plays again. The paused queue resumes from the
// highest channel down, and a change in a running game pauses every looping sound, so there it shows at once.
// SetMaxChannels (exe IAT 0x823AD4) is held to the mixer's maximum: 200% = 100% = 16 channels.
internal int g_clamp_channels = 1;
internal set_max_ch_fn g_set_max_ch;
// MORE CHANNELS (ageofai.ini [sound] sound_channels, default 32, 8..63: 16 the mixer's own maximum). The mixer's maximum is 16
// only because Windows reports no hardware voices; Miles mixes in software and is opened for 64 samples
// (DIG_MIXER_CHANNELS), one of which the plugin keeps. The maximum (the global SPIMGetMaximumChannelCount reads,
// `mov eax, [addr]; ret`) is raised to `channels` (8..63) before the game's first SetMaxChannels, and the count the
// game passes - percent x the old maximum - is worked out again from the slider (0x9193B8, 1.0 = 100%): 100% =
// `channels`, 0% = 8, 200% is held to `channels` by clamp_channels.
internal int g_sound_channels = 32;
internal int __thiscall hook_set_max_channels(ee_sound_mgr *sm, uint32_t n) {
    static int raised;
    ee_mixer *mx = sm ? sound_mgr_get_mixer(sm) : NULL;
    void **slot = mx ? mixer_fn_at(mx, MIXER_GET_MAX_CHANNELS) : NULL;
    uint8_t *get_max = slot ? (uint8_t *)*slot : NULL;   // SPIMGetMaximumChannelCount
#ifdef _WIN32   // (Linux and macOS have no Miles mixer's x86 code to raise the maximum in: the count clamped only)
    if (!raised && get_max && g_sound_channels >= 8 && g_sound_channels <= 63 && get_max[0] == 0xA1 && get_max[5] == 0xC3) {
        raised = 1;
        uint32_t *gmax = *(uint32_t **)(get_max + 1);
        DWORD old;
        if (VirtualProtect(gmax, 4, PAGE_READWRITE, &old)) {
            uint32_t was = *gmax;
            *gmax = (uint32_t)g_sound_channels;
            VirtualProtect(gmax, 4, old, &old);
            if (g_log) fprintf(g_log, "# sound: mixer maximum %u -> %d channels\n", was, g_sound_channels);
        }
    }
#endif
    if (raised) {   // the game's count used the old maximum: percent x the new one, at least 8 as the game does
        float pct = sound_percent();
        int want = (int)(pct * (float)g_sound_channels + 0.5f);
        n = (uint32_t)(want < 8 ? 8 : want);
    }
    uint32_t max = get_max ? ((uint32_t (__cdecl *)(void))(void *)get_max)() : 0;
    if (g_clamp_channels && max && n > max) {
        if (g_log) fprintf(g_log, "# sound: %u channels asked for, the mixer has %u - using %u\n", n, max, max);
        n = max;
    }
    return g_set_max_ch(sm, n);
}

// [sound] sound_sample_rate: the mixer plugin opens Miles' driver at 22050 Hz; another rate goes into its startup's code when
// the plugin loads (after this DLL: the engine loads the folder's DLLs by name), before the sound starts
internal void mix_rate_loaded(uintptr_t base) {
    static const uint32_t k_hz[] = { 22050, 44100, 48000 };   // sound_sample_rate's choices
    uint32_t hz = k_hz[g_set.sound_sample_rate];
    int ok = mix_set_rate(base, hz);
    uint32_t now = mix_rate(base);
    log_locked("# sound: mixed at %u Hz%s\n", now, ok || now == hz ? "" : " - NOT changed (set by another mod, or the mixer's code differs)");
}

#endif

// THE MUSIC'S FOLDER (a player's crash, 2026-11-23: Art of Conquest stopped at every start - "Empire Earth.cpp (1956) :
// Verification failure (theResult == keseOK)", a breakpoint in Low-Level Engine's ESVerify). AoC plays the music of the
// original game's install, the folder made of its registry values (engine_sound.call_set_music_folder), and stops when
// SetMusicFolder finds nothing there: that PC's registry still named the folder the game had been installed to before
// it was moved. engine/data_order.c finds that game's folder again beside AoC's and sets the values to it before this
// runs; when it can't, the music of AoC's own (it ships Data\Music) or of the original game beside it, the 2017
// update's of its own - the game's assertion only when none has any.
internal int32_t __thiscall hook_set_music_folder(void *conductor, const void *folder) {
    int32_t r = set_music_folder(conductor, folder);
    if (!r || !g_game_dir[0]) return r;
    const char *was = wstring_text(folder);
    static const char *const tries[] = { "Data" OS_SEP "Music" OS_SEP,   // after g_game_dir (its separator at the end)
                                         ".." OS_SEP "Empire Earth" OS_SEP "Data" OS_SEP "Music" OS_SEP };
    for (size_t i = 0; i < sizeof tries / sizeof *tries; i++) {
        char dir[MAX_PATH * 2];
        snprintf(dir, sizeof dir, "%s%s", g_game_dir, tries[i]);
        DWORD a = os_file_attr(dir);
        if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) continue;
        __attribute__((aligned(8))) uint8_t s[GAME_STRING_ROOM];   // a UWideString, as the game's code gives it room
        wstring_init_text(s, dir);
        int32_t r2 = set_music_folder(conductor, s);
        wstring_free(s);
        if (g_log) fprintf(g_log, "# sound: the music's folder %s has none (error %ld) - %s: %s\n", was ? was : "?", (long)r, dir, r2 ? "none either" : "taken");
        if (!r2) return 0;
    }
    return r;
}

internal void sound_install(void) {
#ifdef EE_MOD_NATIVE
    native_sound_clamp(g_set.sound_clamp_channels);
    int music = patch_set_music_folder(hook_set_music_folder);
    if (g_log) {
        fprintf(g_log, "# sound: clamp_channels=%d, music folder hook %d, channel limit from host config\n",
                g_set.sound_clamp_channels, music);
        if (g_set.sound_sample_rate)
            fprintf(g_log, "# sound: sample_rate unsupported by native mixer, output rate selected by device\n");
    }
#else
    g_clamp_channels = g_set.sound_clamp_channels;
    g_sound_channels = g_set.sound_channels;
    int ok = patch_snd_set_max_channels(hook_set_max_channels, &g_set_max_ch);
    ok += patch_set_music_folder(hook_set_music_folder);
    if (g_log) fprintf(g_log, "# sound: clamp_channels=%d channels=%d (hooks %d/2)\n", g_clamp_channels, g_sound_channels, ok);
    if (g_set.sound_sample_rate && !on_module_load("Miles Sound System Mixer.dll", mix_rate_loaded))
        if (g_log) fprintf(g_log, "# sound: sample_rate - module loads not watchable, the mixer stays at 22050 Hz\n");
#endif
    // ageofai.ini [sound] sound_log = 1 (counts once a minute) | 2 (every play) - diagnostics in normal play too
    g_sound_log = g_set.sound_log;
}

internal int sound_paused_count(ee_sound_mgr *sm) {
    uint8_t *begin = sound_mgr_get_paused_begin(sm);
    return begin ? (int)((sound_mgr_get_paused_end(sm) - begin) / sizeof(ee_sound_node *)) : 0;
}

// sndstate: the manager's channels (node, sound id, node channel, sample channel, Miles status), the mixer's
// channels, categories in use, the paused queue. sndchan N: SetMaxChannels(N) as the options screen does. Tests.
internal void cmd_sndstate(char *out, const char *args) {
    (void)args;
    ee_sound_mgr *sm = sound_manager();
    if (!sm) { REPLY("error: no sound manager\n"); return; }
#ifdef EE_MOD_NATIVE
    native_sound_lock(sm);
    ee_mixer *mx = sound_mgr_get_mixer(sm);
    REPLY("setting %.2f, ", sound_percent());
    if (mx) REPLY("mixer maximum %lu, mixer channels %lu, output %lu Hz, ", native_mixer_limit(mx),
                  native_mixer_channels(mx), native_mixer_rate(mx));
    else REPLY("no mixer, ");
    REPLY("channels %u, paused %d:", sound_mgr_get_channels(sm), sound_paused_count(sm));
#else
    uint8_t *me = NULL, *mv = g_mss_mixer ? mix_channels(g_mss_mixer, &me) : NULL;
    REPLY("setting %.2f (0x9193B8), mixer maximum %d, ", sound_percent(),
          g_mss_mixer ? mix_max_channels(g_mss_mixer) : -1);
    int nulls = 0;
    for (uint8_t *h = mv; h && h < me; h += 8) nulls += !*(void **)h;
    REPLY("handles missing %d, ", nulls);
    REPLY("channels %u, mixer channels %d, paused %d:", sound_mgr_get_channels(sm), mv ? (int)((me - mv) / 8) : -1,
          sound_paused_count(sm));
#endif
    ee_sound_node **slots = sound_mgr_get_slots(sm);
    for (uint32_t i = 0; slots && i < sound_mgr_get_channels(sm); i++) {
        ee_sound_node *n = slots[i]; ee_sample *smp = n ? sound_node_get_sample(n) : NULL;
#ifdef EE_MOD_NATIVE
        if (n) REPLY(" [%u: id %d node ch %d sample ch %d SPIM status %ld]", i, sound_node_get_id(n),
                     sound_node_get_channel(n), smp ? sample_get_channel(smp) : -9, mx ? native_mixer_status(mx, i) : -1L);
#else
        if (n) REPLY(" [%u: id %d node ch %d sample ch %d status %d]", i, sound_node_get_id(n), sound_node_get_channel(n),
                     smp ? sample_get_channel(smp) : -9, snd_status((int)i));
#endif
    }
    ee_sound_cat **cv = sound_mgr_get_cats_begin(sm), **ce = sound_mgr_get_cats_end(sm);
    for (int i = 0; cv && cv + i < ce; i++)
        if (cv[i] && sound_cat_get_used(cv[i])) REPLY(" cat %d %d/%d", i, sound_cat_get_used(cv[i]), sound_cat_get_max(cv[i]));
#ifdef EE_MOD_NATIVE
    native_sound_unlock(sm);
#endif
    REPLY("\n");
}
internal void cmd_sndchan(char *out, const char *args) {
    int n = atoi(args);
    ee_sound_mgr *sm = sound_manager();
    if (!sm || n < 1 || n > 64) { REPLY("error: usage sndchan N (1..64)\n"); return; }
    int r = snd_set_max_channels(sm, n);
    REPLY("ok: SetMaxChannels(%d) -> %d, now %u channels\n", n, r, sound_mgr_get_channels(sm));
}
