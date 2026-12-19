#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <new>

#define internal static
#define NA UINT32_MAX
#define EE_MOD_NATIVE
#define MG_NAME "default"
#define REPLY(...) std::snprintf(out, 256, __VA_ARGS__)
namespace layer {
template<typename T> T *obj(T *p) { return p; }
template<typename T, typename U> T as(U *p) { return p; }
}
struct EEButtonObject { long mPosition; };
struct EETechTreeNode { EEButtonObject *mButton; };
struct EETechTree {
    std::map<long, EETechTreeNode*> entries;
    EETechTreeNode *Get(long id) { return entries[id]; }
};
using ee_tech_tree = EETechTree;
using ee_tech = EETechTreeNode;
using ee_button = EEButtonObject;
static ee_tech *tech_tree_lookup(ee_tech_tree *t, int i) { return t->Get(i); }
static ee_button *tech_get_button(ee_tech *n) { return n->mButton; }
static int button_get_slot(ee_button *b) { return b->mPosition; }
static void button_set_slot(ee_button *b, int i) { b->mPosition = i; }
static void log_line(const char *, ...) {}

static struct EESEACreateRandomMap *queued;
struct EESEACreateRandomMap {
    unsigned long size, type;
    EESEACreateRandomMap(unsigned long s, unsigned long t) : size(s), type(t) { assert(!queued); queued = this; }
};
using ee_se_random_map = EESEACreateRandomMap;
static unsigned setup_map_scales() { return 6; }
static unsigned map_types_count() { return 2; }
static unsigned map_types_at(unsigned i) { return i; }
static const char *map_type_name_text(unsigned i) { return i ? "other" : "default"; }
static int os_strcmpi(const char *a, const char *b) { return strcasecmp(a, b); }
#include "menu.inc"

int main() {
    long ids[] = {kTechSpaceDock, kTechSpaceTurret, kTechOrbitalSpaceStation, kTechMeteorStorm};
    for (unsigned mask = 0; mask < 16; ++mask) {
        EETechTree tree;
        ee_button buttons[] = {{6}, {22}, {28}, {10}};
        ee_tech nodes[4]{};
        for (int i = 0; i < 4; ++i) {
            if (mask & (1 << i)) nodes[i].mButton = &buttons[i];
            tree.entries[ids[i]] = &nodes[i];
        }
        int ready = reference(&tree);
        long want[4];
        for (int i = 0; i < 4; ++i) want[i] = buttons[i].mPosition;
        long reset[] = {6, 22, 28, 10};
        for (int i = 0; i < 4; ++i) buttons[i].mPosition = reset[i];
        assert(space_buttons_apart(&tree) == ready);
        assert(space_buttons_apart(&tree) == ready);
        for (int i = 0; i < 4; ++i) assert(buttons[i].mPosition == want[i]);
        buttons[1].mPosition = 77;
        tree.entries.erase(ids[0]);
        assert(!space_buttons_apart(&tree) && buttons[1].mPosition == 77);
    }
    char out[256];
    for (auto s : {"-1", "6", "2 missing"}) {
        cmd_edmap(out, s);
        assert(!queued && !strncmp(out, "error:", 6));
    }
    cmd_edmap(out, "5 OTHER");
    assert(queued && queued->size == 5 && queued->type == 1);
    delete queued;
    queued = nullptr;
    cmd_edmap(out, "");
    assert(queued && queued->size == 1 && queued->type == 0);
    delete queued;
}
