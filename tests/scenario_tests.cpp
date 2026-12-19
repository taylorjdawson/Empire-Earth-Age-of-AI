#include <algorithm>
#include <cassert>
#include <climits>
#include <string>
#include <vector>
#include "api/layer.h"
#include "game/api/native_scenario.h"

struct UWideString {
    std::string s;
    operator const char*() const { return s.c_str(); }
};
struct EESMTConditionWrapper { unsigned long mValue{}; long mOperator{}; bool mIsNot{}; };
struct EESMTEffectWrapper { long mOperator{}; unsigned long mDelay{}, mEffectIndex{}; };
struct EESMTrigger {
    UWideString mName, mText;
    std::vector<EESMTConditionWrapper*> mConditions;
    std::vector<EESMTEffectWrapper*> mEffects;
    unsigned long mID{}, mConditionDuration{}, mConditionStartTime{};
    bool mIsOn{}, mHasFired{}, mIsLooping{};
};
struct EESMCondition {
    UWideString mChatText;
    unsigned long mType{}, mPlayer{}, mOtherPlayer{}, mAttribute{}, mOtherAttribute{}, mOperator{}, mAmount{},
        mTrigger{}, mTechnology{}, mObjectIndex{}, mMinTime{}, mMaxTime{}, mDifficulty{}, mDiplomacy{}, mHour{};
    bool mIsTriggerOn{}, mHasTriggerFired{}, mUsesElapsedTime{}, mUsesHour{}, mUsesDifficulty{}, mUsesPlayerAttribute{};
    bool Evaluate() { return mType == 7; }
    int GetPlayerValue(long player, unsigned long attr) { return 100 * player + attr; }
};
struct EESMEffect {
    UWideString mMessage;
    unsigned long mType{}, mObjectAction{}, mPlayerAction{}, mTriggerState{}, mMediaAction{}, mGameAction{}, mAIAction{},
        mPlayerAttribute{}, mDiplomacy{}, mMessagePlayer{}, mNewOwner{}, mPlayer{}, mDiplomacyPlayer{}, mAIAttribute{},
        mAIToggle{}, mAttributeMode{}, mTargetArea{}, mTargetObject{}, mPlacedEffect{}, mPlaceArea{}, mPlaceObject{},
        mDaylightHour{}, mCycleTime{}, mDuration{}, mTextObject{}, mAttribute{}, mAttributeAmount{}, mObject{},
        mStance{}, mTaskAction{}, mTaskArea{}, mTaskObject{}, mCivPoints{}, mPlayerAttributeMode{}, mPlayerAttributeAmount{},
        mLocationArea{}, mLocationObject{}, mTrigger{};
    long mIntValue1{}, mIntValue2{}, mTechnology{};
    float mFloatValue{};
    bool mIsOn{}, mUsesTargetArea{}, mIsAttack{}, mUsesFavorites{}, mIsAddTarget{}, mIsClearText{}, mUsesLocationArea{},
        mUsesPercent{}, mIsAddTechnology{}, mUsesPlaceArea{};
    int ran{};
    void Execute(bool cinematic) { assert(!cinematic); ++ran; }
};
struct EESMObject {
    UWideString mName;
    std::vector<unsigned long> mUnits;
    unsigned long mOwner{}, mFamily{}, mClass{}, mMinCount{}, mMaxCount{}, mArea{}, mNearMode{}, mNearObject{}, mParent{},
        mAttribute{}, mAttributeMin{}, mAttributeMax{}, mSelectedByPlayer{}, mState{}, mInAreaCheck{}, mNearCheck{},
        mHasAttributeCheck{}, mVisibleByCheck{}, mHasStateCheck{}, mSelectedByCheck{};
    bool mIsSelectOnMap{}, mIsDynamic{}, mIsAttributePercent{};
    bool Evaluate(bool dead) { return !dead; }
    bool AcceptsClass(unsigned long type) { return type == mClass; }
};
struct EESMArea {
    UWideString mName;
    struct { long mX, mY; } mAnchor;
    unsigned long mID{}, mSelectMode{};
    bool ContainsUnit(ee_unit*) { return true; }
};
struct EESMTimedEffect { unsigned long index, time; bool cinematic, done; };
struct EEScenarioManager {
    std::vector<EESMTrigger*> mTriggers;
    std::vector<EESMCondition*> mConditions;
    std::vector<EESMEffect*> mEffects;
    std::vector<EESMObject*> mObjects;
    std::vector<EESMArea*> mAreas;
    std::vector<EESMTimedEffect> mTimedEffects;
    UWideString mLastChatText;
    float mTime{};
    bool mismatch{};
    EESMTrigger* GetTrigger(unsigned long i) { return i < mTriggers.size() ? mTriggers[i] : nullptr; }
    EESMCondition* GetCondition(unsigned long i) { return i < mConditions.size() ? mConditions[i] : nullptr; }
    EESMEffect* GetEffect(unsigned long i) { return i < mEffects.size() && !mismatch ? mEffects[i] : nullptr; }
    EESMObject* GetScenarioObject(unsigned long i) { return i < mObjects.size() ? mObjects[i] : nullptr; }
    EESMArea* GetArea(unsigned long i) { return i < mAreas.size() ? mAreas[i] : nullptr; }
    long ChoosePlayer(long spec, void* players, bool single) { assert(!players && single); return spec; }
};
static struct { EEScenarioManager* mScenarioManager; } gWorld;
static bool aoc;
extern "C" int native_economy_aoc() { return aoc; }
#include "scenario.inc"
extern "C" const char* command(const char*);

int main()
{
    auto expect = [](const char* cmd, const char* fragment) {
        std::string result = command(cmd);
        assert(result.find(fragment) != std::string::npos);
    };
    expect("list", "no scenario manager");
    EEScenarioManager mgr;
    gWorld.mScenarioManager = &mgr;
    expect("check", "0 mismatches");
    EESMCondition c;
    EESMEffect effect;
    EESMTrigger trigger;
    EESMTConditionWrapper condition{0, 0, true};
    EESMTEffectWrapper action{0, 3, 0}, separator{2, 0, 0}, invalid{0, 1, 100};
    c.mType = 7;
    c.mChatText.s = "hello";
    effect.mType = 4;
    effect.mMediaAction = 3;
    effect.mMessage.s = "fixture";
    trigger.mName.s = "Alpha";
    trigger.mText.s = "first trigger";
    trigger.mConditions = {nullptr, &condition};
    trigger.mEffects = {&separator, nullptr, &invalid, &action};
    mgr.mTriggers = {&trigger, nullptr};
    mgr.mEffects = {&effect};
    mgr.mConditions = {&c};
    mgr.mTime = 2500;
    mgr.mTimedEffects.resize(2);
    mgr.mLastChatText.s = "message";
    expect("desc", "first trigger");
    expect("list", "scenario time 2.5 s");
    expect("list", "not c0 chat");
    expect("list", "e0 chat+3s");
    expect("effects", "fixture");
    expect("eval", "chat: true");
    expect("check", "0 mismatches");
    expect("check", "chat \"message\"");
    assert(native_sm_queued_bytes(scenario_manager()) == 2 * sizeof(EESMTimedEffect));
    mgr.mismatch = true;
    expect("check", "1 mismatches");
    mgr.mismatch = false;
    expect("fire alpha", "1 effects ran");
    assert(trigger.mHasFired && effect.ran == 1);
    expect("off 0", "trigger 0 off");
    expect("reset 0", "trigger 0 reset");
    assert(trigger.mIsOn && !trigger.mHasFired && !trigger.mConditionStartTime);
    expect("fire 4294967296", "error");
    expect("effect -1", "error");
    expect("effect invalid", "error");
    expect("effect 4294967296", "error");
    assert(effect.ran == 1);
    expect("effect 0", "category 4");
    assert(effect.ran == 2);
    expect("attr 1 4", "104");
    EESMArea area;
    area.mAnchor = {-10000, 27};
    mgr.mAreas = {&area};
    expect("areas", "at -10000,27");
    EESMObject obj;
    obj.mUnits = {41, 0xfffffffb};
    obj.mFamily = 72;
    mgr.mObjects = {&obj};
    expect("objects", "class rps 0");
    expect("objects", "holds, 2 units 41 -5");
    aoc = true;
    expect("objects", "class family 56");
    assert(sm_class_rps(0) == 76 && sm_class_group(0) == 117);
    auto view = sm_triggers(scenario_manager());
    mgr.mTriggers.clear();
    assert(!view.get(view.entries, 0) && !view.get(view.entries, -1));
}
