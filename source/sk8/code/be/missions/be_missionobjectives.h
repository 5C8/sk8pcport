// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BE::ChallengeObjectiveItem: one objective of a challenge.

#ifndef BE_MISSIONS_BE_MISSIONOBJECTIVES_H
#define BE_MISSIONS_BE_MISSIONOBJECTIVES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/be_online.h"

namespace Sk8 {
namespace BE {

/// One objective of a challenge: its type, the trick pattern it asks for (up to three items), the metric it
/// counts and the current, target and maximum values, with the HAL (localised) strings that describe it and
/// the result text shown for it.
class ChallengeObjectiveItem
{
protected:
    Sk8::Score::TrickPatternItem mTrickPatternItem[3];
    ObjectiveType mObjectiveType;
    bool mbComplete;
    eastl::basic_string<char,eastl::allocator> mHALString;
    eastl::basic_string<char,eastl::allocator> mHALPluralString;
    ObjectiveMetricUnit mObjectiveMetricUnit;
    Sk8::Score::ETrickMetricType mObjectiveTrickMetricType;
    int mObjectiveMaxValue;
    int mObjectiveCurrentValue;
    int mObjectiveTargetValue;
    static char mScratchBuffer[128];
    bool mForceCheckboxObjectiveResultStyle;

public:
    ChallengeObjectiveItem();

    ~ChallengeObjectiveItem();

    ObjectiveType GetObjectiveType();

    void SetObjectiveType(ObjectiveType objtype);

    bool IsObjectiveComplete();

    void SetObjectiveComplete(bool bState);

    ObjectiveMetricUnit GetObjectiveMetric();

    void SetObjectiveMetric(ObjectiveMetricUnit objUnit);

    int GetObjectiveMaxValue();

    void SetObjectiveMaxValue(int value);

    int GetObjectiveCurrentValue();

    void SetObjectiveCurrentValue(int value);

    void AddObjectiveCurrentValue(int value);

    int GetObjectiveTargetValue();

    void SetObjectiveTargetValue(int value);

    Sk8::Score::ETrickPatterMatchType GetTrickMatchType(int index);

    void SetTrickMatchType(int index, Sk8::Score::ETrickPatterMatchType matchType);

    Sk8::Score::TrickPatternItemValue GetTrickPatternItemValue(int index);

    void SetTrickPatternItemValue(int index, Sk8::Score::TrickPatternItemValue itemValue);

    Sk8::Score::ETrickMetricType GetObjectiveTrickMetricType();

    void SetObjectiveTrickMetricType(Sk8::Score::ETrickMetricType trick);

    Sk8::Score::ETrickType GetObjectiveTrickType(int index);

    void SetObjectiveTrickType(int index, Sk8::Score::ETrickType tricktype);

    int GetObjectiveTrickIndex(int index);

    void SetObjectiveTrickIndex(int index, int trickindex);

    const char *GetObjectiveTitle();

    const char *GetObjectiveMetricText();

    const char *GetObjectiveResult();

    bool GetObjectiveStatus();

    bool GetObjectiveResultStyle();

    void Reset();

    void SetHALString(eastl::basic_string<char,eastl::allocator> halstring);

    void SetHALPluralString(eastl::basic_string<char,eastl::allocator> halstring);

    // 0x838E9F30
    void SetForceCheckboxObjectiveResultStyle(bool forceCheckBox)
    {
        mForceCheckboxObjectiveResultStyle = forceCheckBox;
    }

private:
    int UpdateUnitValue(int value);
};

extern Sk8::Score::sTrickCategory gTrickCategory[12];

} // namespace BE
} // namespace Sk8

#endif // BE_MISSIONS_BE_MISSIONOBJECTIVES_H
