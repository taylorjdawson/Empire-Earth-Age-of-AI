// One render-call snapshot. No pointer into the simulation's rolling title table escapes.
#ifndef AGE_CHAT_H
#define AGE_CHAT_H
typedef struct {
    char from[64], arrow[8], to[64];
    float from_rgb[3], to_rgb[3];
} native_chat_title;
typedef int (*native_chat_lookup)(const char *, native_chat_title *);
#endif
