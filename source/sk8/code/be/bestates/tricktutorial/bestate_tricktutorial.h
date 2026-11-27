// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The trick tutorial (trick book) back-end state: trick lists by type and difficulty with the player's
/// counts, and a marquee skater demonstrating the selected trick.

#ifndef BE_BESTATES_TRICKTUTORIAL_BESTATE_TRICKTUTORIAL_H
#define BE_BESTATES_TRICKTUTORIAL_BESTATE_TRICKTUTORIAL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "rwmovie/renderable.h"

namespace Schema {

class MarqueeSkaterLoader;

} // namespace Schema

namespace Sk8 {
namespace FE {

class FECamera;

} // namespace FE

/// Back-end state of the trick tutorial screen: lists the tricks of a type and difficulty, loads a marquee
/// skater and camera to demonstrate the selected trick, and tracks the list's scroll and check boxes.
class BackEndState_TrickTutorial : public BackEndState
{
public:
    /// One trick as the screen lists it: names, type, difficulty, the player's counts, lock state and the
    /// button inputs (regular and goofy), plus the sort key.
    struct sTrickDetail
    {
        const char *name;
        const char *nameHal;
        const char *descHal;
        Score::ETrickType type;
        Score::ETrickDifficulty difficulty;
        unsigned int attemptCount;
        unsigned int successCount;
        unsigned int wipeoutCount;
        bool locked;
        Score::ETrickInput inputs[7];
        Score::ETrickInput inputsGoofy[7];
        unsigned int sortValue;
    };

    /// Loading state of the demonstration skater.
    enum eTrickTutorialStatus
    {
        eTrickTutorialStatus_LoadingCharacter = 0,
        eTrickTutorialStatus_Idle = 1,
        eTrickTutorialStatus_UnloadingCharacter = 2,
        eTrickTutorialStatus_Unloaded = 3,
    };

    static const int KMaxTrickButtonInputs = 7;
    static const int kMaxTricksDisplayed = 100;
private:
    static const Schema::eMarqueeRecipe mTTCharacterID;
    Schema::MarqueeSkaterLoader *mCharacter;
    FE::FECamera *mCamera;
    BackEndState_TrickTutorial::eTrickTutorialStatus mStatus;
    bool mPopSelfAfterUnload;
    char mSelectedTrickName[128];
    char mLastSelectedTrickName[128];
    int mVisibleTricksOffset;
    int mNumTricksDisplayed;
    bool mTrickCheckBoxStates[100];
    char ascall_FunctionName[128];
    float mAnimChangeTimer;

public:
    // 0x838EBC08
    BackEndState_TrickTutorial()
        : mCharacter(NULL),
          mCamera(NULL),
          mStatus(eTrickTutorialStatus_Idle),
          mAnimChangeTimer(60.0f)
    {
    }

    virtual ~BackEndState_TrickTutorial();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual void OnUpdate(unsigned int dT);

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnLoaded();

    virtual bool OnMenuGetItemCheckBoxEnabled(int menuId, int index);

    virtual bool OnMenuGetItemCheckBoxState(int menuId, int index);

    virtual bool OnMenuGetItemEnabled(int menuId, int index);

    // 0x83836338
    void SetVisibleTricksOffset(int offset)
    {
        mVisibleTricksOffset = offset;
    }

    void GetTrickDetails(int category, int difficulty, eastl::vector<BackEndState_TrickTutorial::sTrickDetail,eastl::allocator> &tricks);

    void SetNewTrickName(const char *trickname);

    void PopSelf();

    bool IsInputEnabled();

private:
    void UnloadCharacter();

    void ShutdownCamera();
};

/// Sort predicate for the trick list (by sTrickDetail::sortValue).
struct SortTricks
{
    bool operator()(const BackEndState_TrickTutorial::sTrickDetail trick1, const BackEndState_TrickTutorial::sTrickDetail trick2) const;
};

} // namespace Sk8

#endif // BE_BESTATES_TRICKTUTORIAL_BESTATE_TRICKTUTORIAL_H
