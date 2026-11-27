// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE editor time bar widget: the timeline of a take with its interval segments, cursor, marks and read-outs.

#ifndef ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETTIMEBAR_H
#define ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETTIMEBAR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "icewidgeticon.h"
#include "ICE/runtime/common/icecolor.h"
#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Vector4;

} // namespace ICE

/// Number of interval segments a time bar can show.
enum
{
    ICE_TIME_BAR_MAX_ELEMENTS = 150
};

// Time bar layout: border width, height of a reference bar, width of the cursor arrows, size of the
// icon left of the bar (the reference bar also sits one icon height below the main bar) and height
// of the range bar under it. The ICEEditor unity build has them as one block of constants in this
// order (0x8248638C..0x824863A0); icecontroller.cpp reads BAR_ICON_HEIGHT above its line 40 (the
// REF_BAR_Y initializer), so they were in a header it includes, and ICESource.obj, which includes
// this header too, names none of them in code (no S_CONSTANT records).
const float BAR_BORDER_WIDTH = 3.5f;
const float BAR_REFERENCE_HEIGHT = 14.0f;
const float BAR_ARROW_WIDTH = 12.0f;
const float BAR_ICON_WIDTH = 32.0f;
const float BAR_ICON_HEIGHT = 32.0f;
const float BAR_RANGEBAR_HEIGHT = 6.0f;

/// Which end of the selected interval a time bar's edit mark is on: its start key or its end key.
enum eICEBarKeySide
{
    eICE_BAR_START_KEY = 0,
    eICE_BAR_END_KEY = 1,
};

/// One segment (take interval) of a time bar: fill and border colours of its upper and lower half,
/// whether it starts with a hard cut, and the take parameter it starts at.
struct TimeBarElement
{
    const ICE::Vector4 *mUpperFillColor;
    const ICE::Vector4 *mLowerFillColor;
    const ICE::Vector4 *mUpperBorderColor;
    const ICE::Vector4 *mLowerBorderColor;
    bool mIsHardCut;
    float mStartParameter;

    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int);

    static void operator delete(void *, void *);

    static void operator delete(void *, unsigned int);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    TimeBarElement()
    {
        Init();
    }

    void Init();
};

/// ICE editor widget that draws the timeline of a take: its interval segments, the play cursor, the
/// mark in/out range, the zoom range, an icon and the scrub speed, FPS, time and frame number read-outs.
class ICEWidgetTimeBar
{
    TimeBarElement mTimeBarElements[ICE_TIME_BAR_MAX_ELEMENTS];
    int mNumElements;
    ICEWidgetIcon mIcon;
    bool mIsIconVisible;
    float mCursorPostion;
    float mIsCursorVisible;
    bool mIsRangeBarVisible;
    float mIsEditMarkVisible;
    eICEBarKeySide mEditMarkerPosition;
    bool mIsScrubInfoVisible;
    float mScrubSpeedMultiplier;
    float mScrubSpeed;
    bool mIsFPSVisible;
    float mFPS;
    bool mIsTimeVisible;
    char mTimeInfoStr[30];
    bool mFlashDotVisible;
    int mFlashDotCounter;
    bool mIsCursorFrameVisible;
    bool mIsFrameNumVisible;
    int mSelectedElement;
    int mSelElemStartFrame;
    int mSelElemEndFrame;
    int mStartFrame;
    int mEndFrame;
    int mCursorFrame;
    float mUpperTangentLength;
    float mLowerTangentLength;
    int mTanShowedElemID;
    int mTanPostion;
    float mMarkIn;
    float mMarkOut;
    int mMarkInFrameNum;
    int mMarkOutFrameNum;
    float mTakeSegmentLength;
    float mLength;
    float mZoomStartParam;
    float mZoomEndParam;
    float mX;
    float mY;
    bool mIsReference;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEWidgetTimeBar");
    }

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    ICEWidgetTimeBar(float x, float y, float length, bool isReference);

    void SetCursorPostion(float cursorPostion)
    {
        mCursorPostion = cursorPostion;
    }

    void AddElement(float parameter);

    void SetIconVisible(bool isVisible)
    {
        mIsIconVisible = isVisible;
    }

    void SetIcon(int iconTexture, const char *iconName);

    void SetRangeBarVisible(bool isVisible)
    {
        mIsRangeBarVisible = isVisible;
    }

    void SetUpperFillColorForElem(int i, const ICE::Vector4 *upperFillColor)
    {
        if (i < ICE_TIME_BAR_MAX_ELEMENTS)
            mTimeBarElements[i].mUpperFillColor = upperFillColor;
    }

    void SetLowerFillColorForElem(int i, const ICE::Vector4 *lowerFillColor)
    {
        if (i < ICE_TIME_BAR_MAX_ELEMENTS)
            mTimeBarElements[i].mLowerFillColor = lowerFillColor;
    }

    void SetUpperBorderColorForElem(int i, const ICE::Vector4 *upperBorderColor)
    {
        if (i < ICE_TIME_BAR_MAX_ELEMENTS)
            mTimeBarElements[i].mUpperBorderColor = upperBorderColor;
    }

    void SetLowerBorderColorForElem(int i, const ICE::Vector4 *lowerBorderColor)
    {
        if (i < ICE_TIME_BAR_MAX_ELEMENTS)
            mTimeBarElements[i].mLowerBorderColor = lowerBorderColor;
    }

    void SetTangentLength(int elementNum, int tanPostion, float upperTangentLength, float lowerTangentLength);

    void SetScrubInfoVisible(bool isVisible)
    {
        mIsScrubInfoVisible = isVisible;
    }

    void SetScrubSpeedMultiplier(float multiplier)
    {
        mScrubSpeedMultiplier = multiplier;
    }

    void SetScrubSpeed(float speed)
    {
        mScrubSpeed = speed;
    }

    void SetFPSVisible(bool isVisible)
    {
        mIsFPSVisible = isVisible;
    }

    void SetFPS(float fps)
    {
        mFPS = fps;
    }

    void SetTimeVisible(bool isVisible)
    {
        mIsTimeVisible = isVisible;
    }

    void SetTimeInfo(float fParam, float length, int fps);

    void SetRealTimeInfo(float fParam, float length, int fps);

    void SetFrameNum(int startFrame, int endFrame, int selElemStartFrame, int selElemEndFrame, int cursorFrame, int selectedElem);

    void SetFrameNumVisible(bool isVisible)
    {
        mIsFrameNumVisible = isVisible;
        mIsCursorFrameVisible = true;
    }

    void SetCursorFrameVisible(bool isVisible)
    {
        mIsCursorFrameVisible = isVisible;
    }

    void SetHardCut(int elementNum)
    {
        if (elementNum < ICE_TIME_BAR_MAX_ELEMENTS)
            mTimeBarElements[elementNum].mIsHardCut = true;
    }

    bool IsMarkedIn()
    {
        return mMarkIn >= 0.0f;
    }

    bool IsMarkedOut()
    {
        return mMarkOut >= 0.0f;
    }

    float GetMarkedIn()
    {
        return mMarkIn;
    }

    float GetMarkedOut()
    {
        return mMarkOut;
    }

    void SetMarkIn(float inParameter, int frameNum);

    void SetMarkOut(float outParameter, int frameNum);

    void SetMarkInFrameNum(int);

    void SetMarkOutFrameNum(int);

    void ResetMarkingParam()
    {
        mMarkIn = -0.1f;
        mMarkOut = -0.1f;
    }

    void SetTakeSegmentLength(float length)
    {
        mTakeSegmentLength = length;
    }

    void SetPostion(float, float);

    float GetLength();

    void SetZoomRange(float startParameter, float endParamenter)
    {
        mZoomStartParam = startParameter;
        mZoomEndParam = endParamenter;
    }

    void SetCursorVisible(bool isVisible)
    {
        // The cursor and edit mark visibility flags are floats (1.0f when shown).
        mIsCursorVisible = (float)isVisible;
    }

    void SetEditMark(eICEBarKeySide editMarkerPosition)
    {
        mEditMarkerPosition = editMarkerPosition;
        mIsEditMarkVisible = 1.0f;
    }

    void Render();

    void Reset();

private:
    int GetNumDigits(int number);
};

#endif // ICE_RUNTIME_COMMON_UI_WIDGETS_ICEWIDGETTIMEBAR_H
