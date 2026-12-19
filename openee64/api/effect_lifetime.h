// Only inside the effects step. A successful borrow pins the complex unit and saves its
// first three matrix rows until the manager update returns, even when the unit dies.
#ifndef AGE_EFFECT_LIFETIME_H
#define AGE_EFFECT_LIFETIME_H
#ifdef __cplusplus
extern "C" {
#endif
int native_effect_pose(ee_unit *unit, unsigned room, const float pose[12]);
#ifdef __cplusplus
}
#endif
#endif
