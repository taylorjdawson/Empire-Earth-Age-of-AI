// Exercise EEGraphicObject::LoadMedia with a deterministic second owner
// at the two lock boundaries. No graphics, actual assets or sleeping.
#include <cassert>
#include <map>
#include "ee/EEMediaModel.h"
#include <string>
#include <vector>

static unsigned transforms, waits;
struct Lock {
    bool held{};
    unsigned enters{};
    void (*beforeSecond)(){};
    void Enter() {
        assert(!held);
        if (++enters == 2 && beforeSecond) beforeSecond();
        held = true;
    }
    void Leave() { assert(held); held = false; }
};
static Lock lock;
static struct { Lock *mLock = &lock; } sDatabaseLock;
static void PlatSleep(int);
struct GETransformation { GETransformation() { assert(!lock.held); ++transforms; } };
struct GETextureDescription {
    int mPixelDepth, mNumMipLevelsToDrop, mSurfaceVolatility, mFrameFormat;
    bool mIs3DRenderable, mIsTransparencyEnabled, mHasAlpha, mCreateMIPMaps;
};
static int gTexturePixelDepth, gTextureMipLevelsToDrop;
struct UString : std::string {
    using std::string::string;
    int GetLength() const { return size(); }
};
struct GEModel {
    int refs{};
    void Dereference() { assert(lock.held && refs > 0); --refs; }
    void Reference() { assert(!lock.held); ++refs; }
};
struct Manager {
    int calls{};
    GEModel model;
    GEModel *AcquireModel(const UString& name, std::map<unsigned long, long>& frames, bool (*prepare)(GEModel*,void*), void *ctx) {
        assert(!prepare && !ctx);
        auto *result = LoadModel(name, frames);
        if (result) result->Reference();
        return result;
    }
    GEModel *LoadModel(const UString& name, const std::map<unsigned long, long>&) {
        assert(!lock.held);
        ++calls;
        return name == "absent" ? nullptr : &model;
    }
};
static Manager manager, *gModelManager = &manager;
struct Sound {
    void LoadMedia() { assert(!lock.held); }
    void UnloadMedia() { assert(lock.held); }
};
struct EETagPointList { void Clear() { assert(lock.held); } };
struct EEGraphicObject {
    unsigned long mMediaCount{}, mFrameCounts[14]{}, mStartFrames[14]{}, mLastFrames[14]{};
    bool mIsLoading{}, mHasAlpha{}, mSharesFrames[14]{}, mCreateMipMaps{}, mIsDrawn{};
    int mNumMipLevelsToDrop{}, mMaxMipLevelsToDrop{}, tagCalls{}, parts{};
    UString *mModelNames[14]{}, *mTextureNames[14]{}, *mFileName{}, *mShadowModelName{}, *mTextureName{}, *mShadowTextureName{};
    GEModel *mModel{}, *mModels[14]{}, *mShadowModel{}, *mTexture{}, *mTextures[14]{}, *mShadowTexture{};
    Sound *mSounds1[14]{}, *mSounds2[14]{};
    void LoadTexture(UString&, GEModel*&, GETextureDescription&, bool) { assert(false); }
    void CollectTagPoints(unsigned long, GEModel *, const GETransformation&) {
        assert(mIsLoading && !lock.held);
        ++tagCalls;
    }
    void CollectParts(GEModel *, const GETransformation&) {
        assert(mIsLoading && !lock.held);
        ++parts;
    }
    GEModel *AcquireMediaModel(const EEMediaModel&);
    EETagPointList *mTagPoints[14]{};
    std::map<long, std::map<const GEModel*, EETagPointList*>*> mTagPointMaps;
    std::vector<int *> mOrbitals, mTurretParts, mWheels, mColorGroups[14];
    long LoadMedia();
    long UnloadMedia();
};
static EEGraphicObject *waiting;
static void PlatSleep(int ms) {
    assert(!lock.held && ms == 1 && waiting->mMediaCount == 2 && waiting->mIsLoading);
    ++waits;
    waiting->mIsLoading = false;
}
#include "media.inc"

int main() {
    UString model("synthetic"), missing("absent");
    EEGraphicObject first;
    first.mFileName = &model;
    assert(first.LoadMedia() == 0 && first.mMediaCount == 1 && !first.mIsLoading);
    assert(first.tagCalls == 14 && first.parts == 1 && manager.model.refs == 15);
    assert(first.LoadMedia() == 0 && first.mMediaCount == 2);
    assert(transforms == 1 && manager.calls == 1 && !lock.held);

    EEGraphicObject slow;
    waiting = &slow;
    slow.mMediaCount = 1;
    slow.mIsLoading = true;
    assert(slow.LoadMedia() == 0 && waits == 1 && transforms == 1 && !lock.held);

    EEGraphicObject raced;
    waiting = &raced;
    lock.enters = 0;
    lock.beforeSecond = [] { waiting->mMediaCount = 1; waiting->mIsLoading = true; };
    assert(raced.LoadMedia() == 0 && waits == 2 && transforms == 2 && !lock.held);
    assert(manager.calls == 1 && !raced.parts);

    EEGraphicObject failed;
    failed.mShadowModelName = &missing;
    assert(failed.LoadMedia() == 9 && !failed.mIsLoading && !lock.held);
    assert(failed.mMediaCount == 1 && manager.calls == 2);
    assert(failed.LoadMedia() == 0 && failed.mMediaCount == 2 && manager.calls == 2);

    // Last release and retry use real UnloadMedia. A pending load can
    // finish only while the database lock is dropped by the waiter.
    waiting = &first;
    first.mIsLoading = true;
    assert(first.UnloadMedia() == 0 && waits == 3 && first.mMediaCount == 1 && manager.model.refs == 15);
    assert(first.UnloadMedia() == 0 && !first.mMediaCount && !manager.model.refs && !lock.held);
    assert(!first.mModel);
    for (auto *part : first.mModels) assert(!part);

    assert(failed.UnloadMedia() == 0 && failed.mMediaCount == 1);
    assert(failed.UnloadMedia() == 0 && !failed.mMediaCount);
    failed.mShadowModelName = &model;
    failed.mModelNames[9] = &missing;
    assert(failed.LoadMedia() == 9 && failed.mMediaCount == 1 && manager.model.refs == 1);
    assert(failed.UnloadMedia() == 0 && !manager.model.refs && !failed.mShadowModel);
    failed.mModelNames[9] = &model;
    assert(failed.LoadMedia() == 0 && manager.model.refs == 2 && failed.mModels[9]);
    assert(failed.UnloadMedia() == 0 && !manager.model.refs && !lock.held);
}
