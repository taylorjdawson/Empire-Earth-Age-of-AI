// Borrowed pointer list for a synchronous scenario query. Never reinterpret a native vector as retail storage.
#ifndef EEAI_NATIVE_SCENARIO_H
#define EEAI_NATIVE_SCENARIO_H
#ifdef __cplusplus
extern "C" {
#endif
struct sm_view {
    const void *entries;
    int count;
    void *(*get)(const void *, int);
};
struct sm_view sm_triggers(const ee_scen_mgr *m);
struct sm_view sm_conditions(const ee_scen_mgr *m);
struct sm_view sm_effects_list(const ee_scen_mgr *m);
struct sm_view sm_objects_list(const ee_scen_mgr *m);
struct sm_view sm_areas_list(const ee_scen_mgr *m);
struct sm_view sm_conditions_of(const ee_trigger *t);
struct sm_view sm_effects_of(const ee_trigger *t);
const char *sm_chars(const uint8_t *text);
const char *native_sm_chat(const ee_scen_mgr *m);
int native_sm_queued_bytes(const ee_scen_mgr *m);
#ifdef __cplusplus
}
#endif
#endif
