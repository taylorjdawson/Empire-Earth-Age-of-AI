// Real dispatch, bottom-edge extrusion, buffer checks and publication, with
// a one-triangle synthetic mesh and a synchronous, injectable loader.
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include "ee/EEMediaModel.h"

struct UString : std::string {
    using std::string::string;
    size_t GetLength() const { return size(); }
};
struct vec3 { float x, y, z; };
struct ee_vertex { vec3 point, normal; float u, v; };
struct Array {
    inline static int alive;
    unsigned long size;
    Array(unsigned n) : size(n) { ++alive; }
    virtual ~Array() { --alive; }
    unsigned long GetSize() const { return size; }
};
struct DX7StandardVertexArray : Array {
    ee_vertex *mVertices;
    DX7StandardVertexArray(unsigned n) : Array(n), mVertices(new ee_vertex[n]{}) {}
    ~DX7StandardVertexArray() { delete[] mVertices; }
    int GetType() const { return 0; }
};
struct DX7PolygonArray : Array {
    uint16_t *mIndices;
    unsigned long mIndexCount;
    DX7PolygonArray(unsigned n) : Array(n), mIndices(new uint16_t[n*3]{}), mIndexCount(n*3) {}
    ~DX7PolygonArray() { delete[] mIndices; }
};
struct Counter {
    unsigned refs = 1;
    unsigned GetReferenceCount() const { return refs; }
};
struct GEMaterial : Counter {
    unsigned long mLODCount = 1, mVertexStartingIndex = 0, mVertexRangeLength = 3;
    unsigned long first = 0, count = 1;
    unsigned long *mPolygonStartingIndices = &first, *mPolygonRangeLengths = &count;
};
struct GEModel : Counter {
    unsigned long mFrameCount = 2, mLODCount = 1, mVertexCount = 3, mPolygonCount = 1, mMaterialCount = 1;
    std::map<unsigned long,long> mSharedFrames{{1, -1}};
    Array *frames[2], *polygons[1], **mVertexArrays = frames, **mPolygonArrays = polygons;
    GEMaterial mat, *materials[2]{&mat, &mat}, **mMaterials = materials;
    GEModel() {
        auto *v = new DX7StandardVertexArray(3);
        frames[0] = frames[1] = v;
        v->mVertices[0].point = {0, -1, 0};
        v->mVertices[1].point = {0, 1, 0};
        v->mVertices[2].point = {0, 0, 1};
        auto *p = new DX7PolygonArray(1);
        polygons[0] = p;
        p->mIndices[1] = 1;
        p->mIndices[2] = 2;
    }
    ~GEModel() { delete frames[0]; delete polygons[0]; }
};
struct GERasterizer {
    bool refuseVertices{}, refuseIndices{};
    inline static GERasterizer *active;
    static GERasterizer *GetActiveRasterizer() { return active; }
};
using ee_rasterizer = GERasterizer;
using ee_model = GEModel;
using ee_material = GEMaterial;
using GEVertexArray = Array;
using GEPolygonArray = Array;
using ee_vertices = Array;
using ee_polygons = Array;
namespace layer {
template<class T> static T *obj(T *p) { return p; }
template<class T> static const T *obj(const T *p) { return p; }
template<class T> static T as(T p) { return p; }
}
#include "buffers.inc"
#include "lod.inc"
#define internal static
#define EE_MOD_NATIVE 1
#define display_vb_vertices() 0x98au
#define model_get_frames(m) ((m)->mFrameCount)
#define model_get_lods(m) ((m)->mLODCount)
#define model_get_vertex_count(m) ((m)->mVertexCount)
#define model_get_material_count(m) ((m)->mMaterialCount)
#define model_get_materials(m) ((m)->mMaterials)
#define model_get_vertices(m) ((m)->mVertexArrays)
#define model_get_polygons(m) ((m)->mPolygonArrays)
#define model_set_vertex_count(m,n) ((m)->mVertexCount = (n))
#define model_set_polygon_count(m,n) ((m)->mPolygonCount = (n))
#define vertices_get_data(v) static_cast<DX7StandardVertexArray*>(v)->mVertices
#define vertex_at(ptr,i) ((ptr) + (i))
#define vertex_point_at(ptr) (&(ptr)->point)
#define vertex_normal_at(ptr) (&(ptr)->normal)
#define vertex_size() sizeof(ee_vertex)
#define vertex_get_u(ptr) ((ptr)->u)
#define vertex_get_v(ptr) ((ptr)->v)
#define vertex_set_u(ptr,val) ((ptr)->u = (val))
#define vertex_set_v(ptr,val) ((ptr)->v = (val))
#define polygons_get_indices(p) static_cast<DX7PolygonArray*>(p)->mIndices
#define polygons_get_count(p) ((p)->GetSize())
#define material_get_vertex_first(p) ((p)->mVertexStartingIndex)
#define material_get_vertex_count(p) ((p)->mVertexRangeLength)
#define material_set_vertex_first(p,n) ((p)->mVertexStartingIndex = (n))
#define material_set_vertex_count(p,n) ((p)->mVertexRangeLength = (n))
#define os_stricmp strcasecmp
static const char *model_texture_name(GEModel*, unsigned) { std::abort(); }
static Array *rasterizer_create_vertex_array(GERasterizer *r, unsigned, unsigned n) {
    return r->refuseVertices ? nullptr : new DX7StandardVertexArray(n);
}
static Array *rasterizer_create_polygon_array(GERasterizer *r, unsigned n) {
    return r->refuseIndices ? nullptr : new DX7PolygonArray(n);
}
struct EEGraphicObject {
    long mMediaIndex = 4;
    UString *mModelNames[14]{};
    GEModel *AcquireMediaModel(const EEMediaModel&);
    int users{}, failed{}, fits{};
};
struct UnitClass { EEGraphicObject *mModel; };
static UnitClass **gUnitClassTable;
static unsigned long gUnitClassTableSize;
struct ws_piece { EEGraphicObject *gfx; };
static int dmg_model_acquire(EEGraphicObject *g) { ++g->users; return g->failed; }
static void dmg_model_release(EEGraphicObject *g) { assert(g->users > 0); --g->users; }
static int ws_fit_loaded(const ws_piece *p, float *m) {
    assert(p->gfx && p->gfx->users > 0);
    ++p->gfx->fits;
    return m != nullptr;
}
#define calloc(n,size) static_cast<uint32_t *>(std::calloc(n,size))
#include "policy.inc"
#undef calloc
static GEModel *stock, *candidate;
static unsigned attempts;
static bool loseRasterizer;
static GEModel *sNext_media_model(EEGraphicObject *, const EEMediaModel& request) {
    if (!request.mPrepare) return stock;
    ++attempts;
    if (loseRasterizer) GERasterizer::active = nullptr;
    assert(request.mFrames.at(2) == -1);
    return request.mPrepare(candidate, request.mContext) ? candidate : stock;
}
#include "media.inc"

int main() {
    EEGraphicObject wall, other;
    other.mMediaIndex = 7;
    UnitClass unit{&wall};
    UnitClass *table[] = {nullptr, &unit};
    gUnitClassTable = table;
    gUnitClassTableSize = 2;
    const int types[] = {-1, 0, 1, 2};
    UString name("synthetic");
    std::map<unsigned long, long> frames{{2,-1}};
    EEMediaModel request{name, frames, 9};
    GERasterizer ras;
    {
        GEModel shared, fresh;
        stock = &shared;
        candidate = &fresh;
        auto load = [&] { return wall.AcquireMediaModel(request); };
        native_wall_catalog(types, 4, 1u << 9);
        assert(!patch_media_load(nullptr) && load() == stock);
        assert(patch_media_load(ws_prepare_media) && load() == stock);
        GERasterizer::active = &ras;
        assert(other.AcquireMediaModel(request) == stock);
        request.mPart = EEMediaModel::kShadow;
        assert(load() == stock);
        request.mPart = 8;
        assert(load() == stock);
        request.mPart = EEMediaModel::kRoot;
        wall.mModelNames[9] = &name;
        assert(load() == stock);
        assert(!editing.test_and_set());
        request.mPart = 9;
        assert(load() == stock);
        editing.clear();
        assert(!attempts);
        request.mPrepare = [](GEModel *, void *ctx) { return ctx != nullptr; };
        assert(load() == stock && attempts == 1);
        request.mPrepare = nullptr;
        loseRasterizer = true;
        assert(load() == stock);
        loseRasterizer = false;
        GERasterizer::active = &ras;
        fresh.refs = 2;
        assert(load() == stock);
        fresh.refs = 1;
        fresh.mat.refs = 2;
        assert(load() == stock);
        fresh.mat.refs = 1;
        fresh.mMaterialCount = 2;
        assert(load() == stock);
        fresh.mMaterialCount = 1;
        auto *initial = fresh.frames[0];
        auto *indices = fresh.polygons[0];
        ras.refuseVertices = true;
        assert(load() == stock);
        ras.refuseVertices = false;
        ras.refuseIndices = true;
        assert(load() == stock && Array::alive == 4);
        assert(fresh.frames[0] == initial && fresh.polygons[0] == indices && fresh.mat.count == 1);
        ras.refuseIndices = false;
        polygons_get_indices(indices)[2] = 4;
        assert(load() == stock && fresh.frames[0] == initial);
        polygons_get_indices(indices)[2] = 2;
        assert(load() == candidate && !request.mContext && !request.mPrepare);
        assert(fresh.mVertexCount == 7 && fresh.mPolygonCount == 3 && fresh.mat.count == 3);
        assert(fresh.frames[0] == fresh.frames[1] && fresh.mat.mVertexRangeLength == 7);
        assert(native_wall_buffers(&fresh) && Array::alive == 4);
        auto *v = vertices_get_data(fresh.frames[0]);
        assert(v[5].point.z == -1 && v[6].point.z == -1 && v[6].u == WS_UV_MARGIN);
        assert(shared.mat.count == 1 && shared.mVertexCount == 3 && shared.mPolygonCount == 1);
        GEModel root;
        candidate = &root;
        request.mPart = EEMediaModel::kRoot;
        wall.mModelNames[9] = nullptr;
        assert(load() == candidate && root.mVertexCount == 7);
        native_wall_catalog(nullptr, 0, 0);
        auto count = attempts;
        assert(load() == stock && count == attempts);
    }
    assert(!Array::alive);
    float matrix[12]{};
    ws_piece piece{&wall};
    wall.failed = 9;
    assert(!ws_fit_piece(&piece, matrix) && !wall.users && !wall.fits);
    wall.failed = 0;
    assert(!ws_fit_piece(&piece, nullptr) && !wall.users && wall.fits == 1);
    wall.users = 1;
    assert(ws_fit_piece(&piece, matrix) && wall.users == 1 && wall.fits == 2);
}
