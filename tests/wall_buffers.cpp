#include <cassert>
#include <climits>
#include <map>
#include <cstdint>

struct Array {
    inline static int deleted;
    virtual ~Array() { ++deleted; }
    unsigned long size = 3;
    unsigned long GetSize() { return size; }
};
struct DX7StandardVertexArray : Array {
    float storage[3]{}, *mVertices = storage;
    int GetType() { return 0; }
};
struct DX7PolygonArray : Array {
    unsigned short storage[9]{}, *mIndices = storage;
    unsigned long mIndexCount = 9;
};
struct Material {
    unsigned long mLODCount = 2, mVertexStartingIndex = 0, mVertexRangeLength = 3;
    unsigned long first[2] = {0, 1}, count[2] = {3, 2};
    unsigned long *mPolygonStartingIndices = first, *mPolygonRangeLengths = count;
};
struct GEModel {
    unsigned long mFrameCount = 1, mLODCount = 2, mVertexCount = 3, mMaterialCount = 1;
    std::map<unsigned long, long> mSharedFrames;
    Array *frames[2], *polygons[2], **mVertexArrays = frames, **mPolygonArrays = polygons;
    Material *materials[1], **mMaterials = materials;
};
using ee_model = GEModel;
using GEVertexArray = Array;
using GEPolygonArray = Array;
using ee_vertices = Array;
using ee_polygons = Array;
namespace layer {
template<typename T> T *obj(T *p) { return p; }
template<typename T> T as(T p) { return p; }
}
#include "buffers.inc"

int main()
{
    Array other;
    DX7StandardVertexArray vertices;
    DX7PolygonArray a, b;
    Material mat;
    GEModel m;
    m.mVertexArrays[0] = &vertices;
    m.mPolygonArrays[0] = &a;
    m.mPolygonArrays[1] = &b;
    m.mMaterials[0] = &mat;
    assert(!native_wall_buffers(nullptr));
    assert(native_wall_buffers(&m));
    b.mIndexCount = 8;
    assert(!native_wall_buffers(&m));
    b.mIndexCount = 9;
    m.mPolygonArrays[1] = &other;
    assert(!native_wall_buffers(&m));
    m.mPolygonArrays[1] = nullptr;
    assert(!native_wall_buffers(&m));
    mat.count[1] = 0;
    assert(native_wall_buffers(&m));
    mat.first[0] = ULONG_MAX;
    assert(!native_wall_buffers(&m));
    mat.first[0] = 0;
    mat.mVertexRangeLength = ULONG_MAX;
    assert(!native_wall_buffers(&m));
    mat.mVertexRangeLength = 3;
    m.mVertexArrays[0] = &other;
    assert(!native_wall_buffers(&m));
    m.mVertexArrays[0] = &vertices;
    vertices.mVertices = nullptr;
    assert(!native_wall_buffers(&m));
    vertices.mVertices = vertices.storage;
    a.storage[7] = 3;
    assert(!native_wall_buffers(&m));
    a.storage[7] = 2;
    m.mFrameCount = 2;
    m.frames[1] = &vertices;
    assert(!native_wall_buffers(&m));
    m.mSharedFrames[1] = LONG_MIN;
    assert(!native_wall_buffers(&m));
    m.mSharedFrames[1] = -1;
    assert(native_wall_buffers(&m));
    m.polygons[1] = &a;
    assert(!native_wall_buffers(&m));
    m.polygons[1] = nullptr;
    a.mIndices = nullptr;
    assert(!native_wall_buffers(&m));
    assert(!native_wall_indices(&a, 3) && !native_wall_vertices(&other, 3));
    assert(native_wall_vertices(&vertices, 3) && !native_wall_vertices(&vertices, 4));
    assert(native_wall_indices(&b, 3) && !native_wall_indices(&b, 4));

    auto *old = new DX7StandardVertexArray;
    auto *oldFaces = new DX7PolygonArray;
    m.frames[0] = m.frames[1] = old;
    m.polygons[0] = oldFaces;
    assert(native_wall_buffers(&m));
    Array *v[2] = {new DX7StandardVertexArray, nullptr};
    v[1] = v[0];
    Array *p[2] = {};
    assert(!native_wall_finish(&m, v, p, 0));
    assert(Array::deleted == 1 && m.frames[0] == old && !v[0] && !v[1]);
    v[0] = new DX7StandardVertexArray;
    v[1] = new DX7StandardVertexArray;
    p[0] = new DX7PolygonArray;
    assert(!native_wall_finish(&m, v, p, 1));  // would split a shared frame
    assert(Array::deleted == 4 && m.polygons[0] == oldFaces);
    auto *replacement = new DX7StandardVertexArray;
    v[0] = v[1] = replacement;
    p[0] = new DX7PolygonArray;
    assert(native_wall_finish(&m, v, p, 1));
    assert(Array::deleted == 6 && m.frames[0] == replacement && m.frames[1] == replacement);
    assert(!v[0] && !v[1] && !p[0] && native_wall_buffers(&m));
    delete m.frames[0];
    delete m.polygons[0];
    assert(Array::deleted == 8);
}
