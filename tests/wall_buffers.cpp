#include <cassert>
#include <climits>
#include <cstdint>

struct Array {
    virtual ~Array() = default;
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
    Array *frames[1], *polygons[2], **mVertexArrays = frames, **mPolygonArrays = polygons;
    Material *materials[1], **mMaterials = materials;
};
using ee_model = GEModel;
namespace layer {
template<typename T> T *obj(T *p) { return p; }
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
    a.mIndices = nullptr;
    assert(!native_wall_buffers(&m));
}
