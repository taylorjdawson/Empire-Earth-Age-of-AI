// Each record is a completed operation, copied without any borrowed object or string.
#ifndef AGE_NATIVE_SOUND_H
#define AGE_NATIVE_SOUND_H
enum sound_operation { SOUND_PLAY, SOUND_REFERENCE, MIX_ASSIGN, MIX_START, MIX_VOLUME };
typedef struct sound_event {
    enum sound_operation operation;
    unsigned long index;   // sound id for a request, channel for a mixer operation
    long result;           // failure flag for a request, exact SPIM result otherwise
    float volume, pan, pitch;
    int looping;
} sound_event;
#ifdef __cplusplus
extern "C" {
#endif
void native_sound_lock(ee_sound_mgr *sm);
void native_sound_unlock(ee_sound_mgr *sm);
void native_sound_clamp(int enabled);
void native_sound_watch(int level);
const sound_event *native_sound_take(unsigned *count, unsigned *lost);
unsigned long native_mixer_limit(ee_mixer *mixer);
unsigned long native_mixer_channels(ee_mixer *mixer);
unsigned long native_mixer_rate(ee_mixer *mixer);
long native_mixer_status(ee_mixer *mixer, unsigned long channel);
#ifdef __cplusplus
}
#endif
#endif
