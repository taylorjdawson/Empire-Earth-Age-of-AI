// Borrowed for one locked walk. Numeric fields are copied, never overlaid
// on EERenderFrameInfo or EERenderLists. Both sets stay with the caller.
#ifndef AGE_VISIBLE_H
#define AGE_VISIBLE_H
typedef struct {
    ee_unit *picked;
    float yaw, fighting;
    unsigned long frame, sway;
    uint8_t ambient, caster_only;
} native_frame;
typedef struct {
    native_frame info;
    ee_map *map;
    ee_player *player;
    void *units, *memories;
    float *complex_n;
    unsigned long rows;
    uint32_t n, sn, room, small_room;
} native_visible;
#endif
