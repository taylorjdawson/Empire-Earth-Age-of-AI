// OpenEE64 assigns the slot to a unit before it asks for a goal. Keep
// construction in the engine and pass the resulting goal back to the march.
#pragma once
#ifdef __cplusplus
extern "C" {
#endif
typedef int (*formation_target_hook)(void *group, ee_unit *unit, vec2 *point, uint32_t *facing);
typedef void (*formation_ready_hook)(ee_unit *unit, ee_goal *goal, vec2 point, uint32_t facing);
int patch_formation_goals(formation_target_hook target, formation_ready_hook ready);
#ifdef __cplusplus
}
#endif
