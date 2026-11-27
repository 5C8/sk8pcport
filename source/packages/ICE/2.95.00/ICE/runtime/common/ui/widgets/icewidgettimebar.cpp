// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE time bar widget: draws the timeline of a take with its interval segments, cursor, marks,
/// tangent bars and the frame number, scrub speed, FPS and time read-outs.

#include "icewidgettimebar.h"

#include <stdio.h>
#include <string.h>

#include "ICE/runtime/common/icecameramover.h"
#include "ICE/runtime/common/interfaces/iicerender.h"
#include "ICE/runtime/common/icemath.h"  // ICE::Poly

// Height of a main (non-reference) bar: 20.5. The binary keeps it in .data next to MAIN_BAR_X/Y and
// loads it at every use, so its initializer was an expression of other constants (folded at
// compile time, as for MAIN_BAR_X/Y), not a literal. Defined in this file: only the time bar reads
// it, and the other objects that include icewidgettimebar.h (ICESource, ice_lib) have no copy. The
// expression is a reconstruction: bar, border gap and range bar make up the 30 pixels that
// MAIN_BAR_Y leaves above the title-safe bottom edge.
static const float BAR_HEIGHT = 30.0f - BAR_BORDER_WIDTH - BAR_RANGEBAR_HEIGHT;

// Layout of the bar on screen (folded to literals in the binary).
#define BAR_LEFT_OFFSET     (BAR_ICON_WIDTH + BAR_BORDER_WIDTH)  // from mX to the start of the bar
#define BAR_HALF_BORDER     (BAR_BORDER_WIDTH * 0.5f)
#define BAR_DIGIT_WIDTH     11.0f   // width of one digit of a frame number
#define BAR_TEXT_GAP        3.0f    // gap between a mark and its frame number
#define BAR_MARKER_SIZE     (BAR_ARROW_WIDTH * 0.5f)  // half the cursor arrow width: size of the arrows and edit mark
#define BAR_TANGENT_SCALE   20.0f   // pixels per unit of tangent length
#define BAR_TANGENT_UNSET   -1.0f   // mLowerTangentLength when only one tangent is shown

/**
  \brief Resets the segment: grey colours, no hard cut, starting at parameter 0.
*/
// 0x83945C90
void TimeBarElement::Init()
{
    mStartParameter = 0.0;
    mLowerFillColor = &Grey;
    mUpperFillColor = &Grey;
    mIsHardCut = false;
    mLowerBorderColor = &Grey;
    mUpperBorderColor = &Grey;
}

/**
  \brief A time bar at (x, y), with no segments and no marks.
  \param x            Left edge on screen (the icon; the bar itself starts BAR_LEFT_OFFSET further right).
  \param y            Top edge on screen.
  \param length       Length of the bar on screen.
  \param isReference  True for the thin reference bar drawn under the main bar (no icon, no read-outs).
*/
// 0x8394EEE0
ICEWidgetTimeBar::ICEWidgetTimeBar(float x, float y, float length, bool isReference)
: mNumElements(0),
  mEditMarkerPosition(eICE_BAR_START_KEY),
  mFlashDotVisible(false),
  mFlashDotCounter(0),
  mTanPostion(0),
  mMarkIn(-1.0f),
  mMarkOut(-1.0f),
  mMarkInFrameNum(0),
  mMarkOutFrameNum(0),
  mTakeSegmentLength(length),
  mLength(length),
  mX(x),
  mY(y),
  mIsReference(isReference)
{
    Reset();
}

/**
  \brief Clears the segments, the cursor, the zoom range and every read-out, and puts the solid icon
         back.
*/
// 0x83949DB8
void ICEWidgetTimeBar::Reset()
{
    for (int i = 0; i < mNumElements; ++i)
        mTimeBarElements[i].Init();

    mNumElements = 0;
    mIsIconVisible = true;
    mCursorPostion = 0.0f;
    mIsCursorVisible = 0.0f;
    mIsRangeBarVisible = false;
    mIsEditMarkVisible = 0.0f;
    mIsScrubInfoVisible = false;
    mScrubSpeedMultiplier = 0.0f;
    mScrubSpeed = 0.0f;
    mIsFPSVisible = false;
    mFPS = 0.0f;
    mIsTimeVisible = false;
    mTimeInfoStr[0] = 0;
    mIsCursorFrameVisible = false;
    mIsFrameNumVisible = false;
    mSelectedElement = 0;
    mSelElemStartFrame = 0;
    mSelElemEndFrame = 0;
    mStartFrame = 0;
    mEndFrame = 0;
    mCursorFrame = 0;
    mUpperTangentLength = 0.0f;
    mLowerTangentLength = 0.0f;
    mTanShowedElemID = -1;
    mTakeSegmentLength = 0.0f;
    mZoomStartParam = 0.0f;
    mZoomEndParam = 1.0f;
    SetIcon(ICE::eSolid, "");
}

/**
  \brief Sets the in mark.
  \param inParameter  Take parameter of the mark.
  \param frameNum     Frame number shown at the mark.
*/
// 0x83945CC0
void ICEWidgetTimeBar::SetMarkIn(float inParameter, int frameNum)
{
    mMarkIn = inParameter;
    mMarkInFrameNum = frameNum;
}

/**
  \brief Sets the out mark; an out mark at or before the in mark moves the in mark there instead.
  \param outParameter  Take parameter of the mark.
  \param frameNum      Frame number shown at the mark.
*/
// 0x83945CD0
void ICEWidgetTimeBar::SetMarkOut(float outParameter, int frameNum)
{
    if (mMarkIn < outParameter)
    {
        mMarkOut = outParameter;
        mMarkOutFrameNum = frameNum;
    }
    else
    {
        mMarkIn = outParameter;
        mMarkInFrameNum = frameNum;
    }
}

/**
  \brief Adds a segment starting at the given take parameter (ignored when the bar is full).
  \param parameter  Take parameter the segment starts at.
*/
// 0x83945CF8
void ICEWidgetTimeBar::AddElement(float parameter)
{
    if (mNumElements < ICE_TIME_BAR_MAX_ELEMENTS)
    {
        mTimeBarElements[mNumElements].mStartParameter = parameter;
        ++mNumElements;
    }
}

/**
  \brief Places the icon left of the bar, centred on it vertically, and sets its texture and name.
  \param iconTexture  ICE::Texture to draw the icon with.
  \param iconName     Name shown on the icon.
*/
// 0x83949F10
void ICEWidgetTimeBar::SetIcon(int iconTexture, const char *iconName)
{
    mIcon.Init(mX, mY - (BAR_ICON_HEIGHT - BAR_HEIGHT) * 0.5f, BAR_ICON_WIDTH, BAR_ICON_HEIGHT, iconTexture, iconName);
}

/**
  \brief Shows the tangent bars of a segment's key.
  \param elementNum          Segment whose key the tangents belong to.
  \param tanPostion          Side the bars extend to: 0 to the right of the cursor, 1 to the left.
  \param upperTangentLength  Length of the upper tangent.
  \param lowerTangentLength  Length of the lower tangent, or -1 to show only the upper one.
*/
// 0x83945D28
void ICEWidgetTimeBar::SetTangentLength(int elementNum, int tanPostion, float upperTangentLength, float lowerTangentLength)
{
    mUpperTangentLength = upperTangentLength;
    mTanShowedElemID = elementNum;
    mLowerTangentLength = lowerTangentLength;
    mTanPostion = tanPostion;
}

/**
  \brief Sets the time read-out to the frame at a take parameter, as "seconds:frames (frame)".
  \param fParam  Take parameter.
  \param length  Length of the take in seconds.
  \param fps     Not used (ICE takes always run at ICE::ICE_FPS).
*/
// 0x83945D40
void ICEWidgetTimeBar::SetRealTimeInfo(float fParam, float length, int fps)
{
    int curr_frame = ICE::TimeToFrame(fParam * length);
    sprintf(mTimeInfoStr, "%d:%2.2d       (%d)", curr_frame / ICE::ICE_FPS, curr_frame % ICE::ICE_FPS, curr_frame);
    mFlashDotVisible = false;
}

/**
  \brief Sets the time read-out to the time at a take parameter and the take's length, as
         "seconds:frames.thousandths / seconds:frames", and starts the flashing dots.
  \param fParam  Take parameter.
  \param length  Length of the take in seconds.
  \param fps     Not used (ICE takes always run at ICE::ICE_FPS).
*/
// 0x83945DD0
void ICEWidgetTimeBar::SetTimeInfo(float fParam, float length, int fps)
{
    float time = fParam * length;
    int frame = ICE::TimeToFrame(time);
    int lengthFrames = ICE::TimeToFrame(length);

    // Thousandths of a frame past the whole frame.
    int frameFraction = ICE::FloatToInt((time - ICE::FrameToTime(frame)) * (ICE::ICE_FPS * 1000));
    sprintf(mTimeInfoStr, "%d:%2.2d.%3.3d / %d:%2.2d", frame / ICE::ICE_FPS, frame % ICE::ICE_FPS, frameFraction,
            lengthFrames / ICE::ICE_FPS, lengthFrames % ICE::ICE_FPS);
    mFlashDotVisible = true;
}

/**
  \brief Sets the frame numbers the bar shows.
  \param startFrame         Frame at the start of the take.
  \param endFrame           Frame at the end of the take.
  \param selElemStartFrame  Frame at the start of the selected segment.
  \param selElemEndFrame    Frame at the end of the selected segment.
  \param cursorFrame        Frame at the cursor.
  \param selectedElem       Index of the selected segment.
*/
// 0x83945ED0
void ICEWidgetTimeBar::SetFrameNum(int startFrame, int endFrame, int selElemStartFrame, int selElemEndFrame, int cursorFrame, int selectedElem)
{
    mStartFrame = startFrame;
    mEndFrame = endFrame;
    mSelElemStartFrame = selElemStartFrame;
    mSelElemEndFrame = selElemEndFrame;
    mCursorFrame = cursorFrame;
    mSelectedElement = selectedElem;
}

/**
  \brief Draws the bar: the segments (upper and lower half in their fill and border colours, hard
         cuts and too-narrow segments marked), the range bar with the zoom range, the frame numbers,
         the in/out marks, the reference bar's take segment, the cursor with its tangent bars or the
         edit mark, and the tangent, scrub speed, FPS and time read-outs above the bar.
*/
// 0x83949F90
void ICEWidgetTimeBar::Render()
{
    if (mNumElements != 0)
    {
        ICE::Poly poly;

        // A take parameter p is drawn at x = p * scale + offset: the zoom range fills the bar's length.
        float barX = mX + BAR_LEFT_OFFSET;
        float zoomScale = 1.0f / (mZoomEndParam - mZoomStartParam);
        float scale = zoomScale * mLength;
        float offset = barX - mZoomStartParam * scale;
        float barHeight;

        if (mIsReference)
            barHeight = BAR_REFERENCE_HEIGHT;
        else
            barHeight = BAR_HEIGHT;

        if (!mIsReference && mIsIconVisible)
            mIcon.Render();

        if (mNumElements < ICE_TIME_BAR_MAX_ELEMENTS)
        {
            // Borders: each segment's upper and lower half in its border colours.
            for (int i = 0; i < mNumElements; ++i)
            {
                poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 8.0f;
                float left = ICE::Clamp(mTimeBarElements[i].mStartParameter * scale + offset, barX, mLength + barX);
                float right;
                if (i == mNumElements - 1)
                    right = mLength + barX;
                else
                    right = ICE::Clamp(mTimeBarElements[i + 1].mStartParameter * scale + offset, barX, mLength + barX);

                poly.Vertices[0].x = poly.Vertices[3].x = left - BAR_HALF_BORDER;
                poly.Vertices[1].x = poly.Vertices[2].x = right + BAR_HALF_BORDER;
                poly.Vertices[0].y = poly.Vertices[1].y = mY - (mIsReference ? 0.0f : BAR_HALF_BORDER);
                poly.Vertices[2].y = poly.Vertices[3].y = barHeight * 0.5f + mY;
                TheICERenderer->RenderPoly(&poly, mTimeBarElements[i].mUpperBorderColor,
                                           mTimeBarElements[i].mUpperBorderColor, ICE::eSolid, NULL);

                poly.Vertices[0].x = poly.Vertices[3].x = left - BAR_HALF_BORDER;
                poly.Vertices[1].x = poly.Vertices[2].x = right + BAR_HALF_BORDER;
                poly.Vertices[0].y = poly.Vertices[1].y = barHeight * 0.5f + mY;
                poly.Vertices[2].y = poly.Vertices[3].y = mY + (mIsReference ? 0.0f : BAR_HALF_BORDER) + barHeight;
                TheICERenderer->RenderPoly(&poly, mTimeBarElements[i].mLowerBorderColor,
                                           mTimeBarElements[i].mLowerBorderColor, ICE::eSolid, NULL);
            }

            // Fills, inside the borders, and a marker at each visible segment boundary that is a hard
            // cut or that ends a segment too narrow to see.
            for (int i = 0; i < mNumElements; ++i)
            {
                float left = ICE::Clamp(mTimeBarElements[i].mStartParameter * scale + offset, barX, mLength + barX);
                float right;
                if (i == mNumElements - 1)
                    right = mLength + barX;
                else
                    right = ICE::Clamp(mTimeBarElements[i + 1].mStartParameter * scale + offset, barX, mLength + barX);

                poly.Vertices[0].x = poly.Vertices[3].x = left + BAR_HALF_BORDER;
                poly.Vertices[1].x = poly.Vertices[2].x = right - BAR_HALF_BORDER;
                poly.Vertices[0].y = poly.Vertices[1].y = mY + (mIsReference ? 0.0f : BAR_HALF_BORDER);
                poly.Vertices[2].y = poly.Vertices[3].y = barHeight * 0.5f + mY;
                poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
                TheICERenderer->RenderPoly(&poly, mTimeBarElements[i].mUpperFillColor,
                                           mTimeBarElements[i].mUpperFillColor, ICE::eSolid, NULL);

                poly.Vertices[0].x = poly.Vertices[3].x = left + BAR_HALF_BORDER;
                poly.Vertices[1].x = poly.Vertices[2].x = right - BAR_HALF_BORDER;
                poly.Vertices[0].y = poly.Vertices[1].y = barHeight * 0.5f + mY;
                poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight - (mIsReference ? 0.0f : BAR_HALF_BORDER);
                poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
                TheICERenderer->RenderPoly(&poly, mTimeBarElements[i].mLowerFillColor,
                                           mTimeBarElements[i].mLowerFillColor, ICE::eSolid, NULL);

                // Only where the next segment starts inside the bar (its start is not clamped).
                if (i + 1 < mNumElements && right == mTimeBarElements[i + 1].mStartParameter * scale + offset)
                {
                    if (right - left < 3.0f)  // too narrow to see
                    {
                        poly.Vertices[0].x = poly.Vertices[3].x = right - BAR_HALF_BORDER;
                        poly.Vertices[1].x = poly.Vertices[2].x = right + BAR_HALF_BORDER;
                        poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_HALF_BORDER;
                        poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight + BAR_HALF_BORDER;
                        poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 5.0f;
                        TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);
                    }
                    else if (mTimeBarElements[i].mIsHardCut)
                    {
                        poly.Vertices[0].x = poly.Vertices[3].x = right - BAR_HALF_BORDER;
                        poly.Vertices[1].x = poly.Vertices[2].x = right + BAR_HALF_BORDER;
                        poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_HALF_BORDER;
                        poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight + BAR_HALF_BORDER;
                        poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 6.0f;
                        TheICERenderer->RenderPoly(&poly, &GreyBright, &GreyBright, ICE::eSolid, NULL);
                    }
                }
            }
        }
        else
        {
            // Too many segments to draw: one yellow bar over the whole take.
            float left = ICE::Clamp(0.0f * scale + offset, barX, mLength + barX);
            float right = ICE::Clamp(1.0f * scale + offset, barX, mLength + barX);
            poly.Vertices[0].x = poly.Vertices[3].x = left - BAR_HALF_BORDER;
            poly.Vertices[1].x = poly.Vertices[2].x = right + BAR_HALF_BORDER;
            poly.Vertices[0].y = poly.Vertices[1].y = mY - (mIsReference ? 0.0f : BAR_HALF_BORDER);
            poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight;
            TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);
        }

        // Range bar under the bar, with the zoom range in yellow when zoomed in.
        if (!mIsReference || mIsRangeBarVisible)
        {
            float rangeTop = mY + barHeight + BAR_BORDER_WIDTH;
            float rangeBottom = rangeTop + BAR_RANGEBAR_HEIGHT;
            poly.Vertices[0].x = poly.Vertices[3].x = barX - BAR_HALF_BORDER;
            poly.Vertices[1].x = poly.Vertices[2].x = mLength + barX + BAR_HALF_BORDER;
            poly.Vertices[0].y = poly.Vertices[1].y = rangeTop;
            poly.Vertices[2].y = poly.Vertices[3].y = rangeBottom;
            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 8.0f;
            TheICERenderer->RenderPoly(&poly, &BlackAlpha, &BlackAlpha, ICE::eAlpha, NULL);

            if (mZoomStartParam > 0.0f || mZoomEndParam < 1.0f)
            {
                poly.Vertices[0].x = poly.Vertices[3].x = mLength * mZoomStartParam + barX;
                poly.Vertices[1].x = poly.Vertices[2].x = mLength * mZoomEndParam + barX;
                poly.Vertices[0].y = poly.Vertices[1].y = rangeTop + 2.0f;
                poly.Vertices[2].y = poly.Vertices[3].y = rangeBottom - 2.0f;
                poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 7.0f;
                TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);
            }
        }

        // Width of one digit in take parameter units: a frame number is drawn only where it does not
        // overlap the cursor's or another number.
        float digitWidth = BAR_DIGIT_WIDTH / scale;

        if (mIsFrameNumVisible)
        {
            int textY = (int)(mIsReference ? mY - 1.0f : mY + 2.5f);
            float cursorDigits = (float)GetNumDigits(mCursorFrame);
            float startDigits = (float)GetNumDigits(mStartFrame);
            float endDigits = (float)GetNumDigits(mEndFrame);
            float selStartDigits = (float)GetNumDigits(mSelElemStartFrame);
            float selEndDigits = (float)GetNumDigits(mSelElemEndFrame);

            // The selected segment's start and end frames, inside the segment.
            if (!mIsReference)
            {
                float selStart = mTimeBarElements[mSelectedElement].mStartParameter;
                float selEnd;
                if (mSelectedElement + 1 < mNumElements)
                    selEnd = mTimeBarElements[mSelectedElement + 1].mStartParameter;
                else
                    selEnd = 1.0f;
                float selLength = selEnd - selStart;

                if (selLength > (selEndDigits + selStartDigits) * digitWidth &&
                    (cursorDigits * digitWidth + mCursorPostion < selStart || mCursorPostion > selStartDigits * digitWidth + selStart) &&
                    selStart > startDigits * digitWidth + mZoomStartParam)
                {
                    float x = ICE::Clamp(selStart * scale + offset, barX, mLength + barX);
                    TheICERenderer->ScrPrintf((int)(x + BAR_TEXT_GAP), textY, &White, "%d", mSelElemStartFrame);
                }
                if (selLength > (selEndDigits + selStartDigits) * digitWidth &&
                    (cursorDigits * digitWidth + mCursorPostion < selEnd - selEndDigits * digitWidth || mCursorPostion > selEnd) &&
                    selEnd < mZoomEndParam - endDigits * digitWidth)
                {
                    float x = ICE::Clamp(selEnd * scale + offset, barX, mLength + barX);
                    TheICERenderer->ScrPrintf((int)(x - selEndDigits * BAR_DIGIT_WIDTH), textY, &White, "%d", mSelElemEndFrame);
                }
            }

            // The take's start and end frames at the ends of the bar.
            if (mCursorPostion - mZoomStartParam > startDigits * digitWidth || mIsCursorVisible == 0.0f)
                TheICERenderer->ScrPrintf((int)(barX + BAR_TEXT_GAP), textY, &White, "%d", mStartFrame);
            if (mZoomEndParam - mCursorPostion > (endDigits + cursorDigits) * digitWidth || mIsCursorVisible == 0.0f)
                TheICERenderer->ScrPrintf((int)(mLength + barX - endDigits * BAR_DIGIT_WIDTH), textY, &White, "%d", mEndFrame);
        }

        // In/out marks: black ticks at the marks and the marked range in translucent white (up to the
        // cursor while there is no out mark), with their frame numbers.
        if (!mIsReference && IsMarkedIn())
        {
            float markInDigits = (float)GetNumDigits(mMarkInFrameNum);
            float markOutDigits = (float)GetNumDigits(mMarkOutFrameNum);
            float cursorDigits = (float)GetNumDigits(mCursorFrame);
            float markInX = mMarkIn * scale + offset;
            float markOutX = scale * mMarkOut + offset;

            float markIn = ICE::Clamp(markInX, barX, mLength + barX);
            if (markInX == markIn)
            {
                poly.Vertices[0].x = poly.Vertices[3].x = markIn - BAR_HALF_BORDER;
                poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_HALF_BORDER;
                poly.Vertices[1].x = poly.Vertices[2].x = markIn + BAR_HALF_BORDER;
                poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 4.0f;
                poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight + BAR_HALF_BORDER;
                TheICERenderer->RenderPoly(&poly, &Black, &Black, ICE::eSolid, NULL);
            }

            float rangeEnd;
            if (IsMarkedOut())
                rangeEnd = ICE::Clamp(markOutX, barX, mLength + barX);
            else
                rangeEnd = ICE::Clamp(mCursorPostion * scale + offset, markInX + BAR_BORDER_WIDTH, mLength + barX);
            poly.Vertices[0].x = poly.Vertices[3].x = markIn + BAR_HALF_BORDER;
            poly.Vertices[1].x = poly.Vertices[2].x = rangeEnd - BAR_HALF_BORDER;
            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 4.0f;
            poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_HALF_BORDER;
            poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight;
            TheICERenderer->RenderPoly(&poly, &WhiteAlpha, &WhiteAlpha, ICE::eAlpha, NULL);

            if (IsMarkedOut())
            {
                float markOut = ICE::Clamp(markOutX, barX, mLength + barX);
                if (markOutX == markOut)
                {
                    poly.Vertices[0].x = poly.Vertices[3].x = markOut - BAR_HALF_BORDER;
                    poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_HALF_BORDER;
                    poly.Vertices[1].x = poly.Vertices[2].x = markOut + BAR_HALF_BORDER;
                    poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 4.0f;
                    poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight + BAR_HALF_BORDER;
                    TheICERenderer->RenderPoly(&poly, &Black, &Black, ICE::eSolid, NULL);
                }

                // The out frame number, left of the out mark.
                if (mMarkOut <= mZoomEndParam)
                {
                    float textStart = mMarkOut - markOutDigits * digitWidth;
                    if (textStart > mZoomStartParam &&
                        mMarkOut - mMarkIn > (markOutDigits + markInDigits) * digitWidth &&
                        (cursorDigits * digitWidth + mCursorPostion < textStart || mCursorPostion > mMarkOut))
                    {
                        TheICERenderer->ScrPrintf((int)(markOut - markOutDigits * BAR_DIGIT_WIDTH), (int)(mY + 2.5f),
                                                  &Black, "%d", mMarkOutFrameNum);
                    }
                }
            }

            // The in frame number, right of the in mark.
            if (mMarkIn >= mZoomStartParam)
            {
                float textEnd = markInDigits * digitWidth + mMarkIn;
                if (textEnd < mZoomEndParam &&
                    ((IsMarkedOut() && mMarkOut - mMarkIn > (markOutDigits + markInDigits) * digitWidth) || !IsMarkedOut()) &&
                    (cursorDigits * digitWidth + mCursorPostion < mMarkIn || mCursorPostion > textEnd))
                {
                    TheICERenderer->ScrPrintf((int)(markIn + BAR_TEXT_GAP), (int)(mY + 2.5f), &Black, "%d", mMarkInFrameNum);
                }
            }
        }

        // The reference bar shows the take segment that starts at the cursor.
        if (mIsReference && mTakeSegmentLength > 0.0f)
        {
            float segmentStart = ICE::Clamp(mCursorPostion * scale + offset, barX, mLength + barX);
            float segmentEnd = ICE::Clamp((mCursorPostion + mTakeSegmentLength) * scale + offset, barX, mLength + barX);
            poly.Vertices[0].x = poly.Vertices[3].x = segmentStart + BAR_HALF_BORDER;
            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 4.0f;
            poly.Vertices[1].x = poly.Vertices[2].x = segmentEnd - BAR_HALF_BORDER;
            poly.Vertices[0].y = poly.Vertices[1].y = mY + BAR_HALF_BORDER;
            poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight;
            TheICERenderer->RenderPoly(&poly, &WhiteAlpha, &WhiteAlpha, ICE::eAlpha, NULL);
        }

        if (mIsCursorVisible != 0.0f)
        {
            // Cursor: its frame number, a black line across the bar and yellow arrows (or the
            // tangent bars) above and below it.
            int textX = (int)(ICE::Clamp(mCursorPostion * scale + offset, barX, mLength + barX) + BAR_TEXT_GAP);
            float textY = mIsReference ? mY - 1.0f : mY + 2.5f;
            TheICERenderer->ScrPrintf(textX, (int)textY, &White, "%d", mCursorFrame);

            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 3.0f;
            float cursorX = ICE::Clamp(mCursorPostion * scale + offset, barX, mLength + barX);
            poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_HALF_BORDER;
            poly.Vertices[0].x = poly.Vertices[3].x = cursorX - BAR_HALF_BORDER;
            poly.Vertices[1].x = poly.Vertices[2].x = cursorX + BAR_HALF_BORDER;
            poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight + BAR_HALF_BORDER;
            TheICERenderer->RenderPoly(&poly, &Black, &Black, ICE::eSolid, NULL);

            if (!mIsReference)
            {
                if (mTanShowedElemID == -1)
                {
                    // Arrows pointing at the bar from above and below.
                    poly.Vertices[0].x = cursorX - BAR_MARKER_SIZE;
                    poly.Vertices[1].x = cursorX + BAR_MARKER_SIZE;
                    poly.Vertices[2].x = poly.Vertices[3].x = cursorX;
                    poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_MARKER_SIZE;
                    poly.Vertices[2].y = poly.Vertices[3].y = mY;
                    TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);

                    poly.Vertices[0].x = cursorX - BAR_MARKER_SIZE;
                    poly.Vertices[1].x = cursorX + BAR_MARKER_SIZE;
                    poly.Vertices[2].x = poly.Vertices[3].x = cursorX;
                    poly.Vertices[0].y = poly.Vertices[1].y = mY + barHeight + BAR_MARKER_SIZE;
                    poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight;
                    TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);
                }
                else
                {
                    // Tangent bars (3 pixels thick), to the right of the cursor (mTanPostion 0) or to the left (1).
                    float tangentLength = mUpperTangentLength * BAR_TANGENT_SCALE + BAR_HALF_BORDER;
                    poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_MARKER_SIZE;
                    poly.Vertices[2].y = poly.Vertices[3].y = mY - 3.0f;
                    poly.Vertices[0].x = poly.Vertices[3].x = cursorX - mTanPostion * tangentLength;
                    poly.Vertices[1].x = poly.Vertices[2].x = (1 - mTanPostion) * tangentLength + cursorX;
                    TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);

                    if (mLowerTangentLength != BAR_TANGENT_UNSET)
                        tangentLength = mLowerTangentLength * BAR_TANGENT_SCALE + BAR_HALF_BORDER;
                    poly.Vertices[0].y = poly.Vertices[1].y = mY + barHeight + BAR_MARKER_SIZE;
                    poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight + 3.0f;
                    poly.Vertices[0].x = poly.Vertices[3].x = cursorX - mTanPostion * tangentLength;
                    poly.Vertices[1].x = poly.Vertices[2].x = (1 - mTanPostion) * tangentLength + cursorX;
                    TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);
                }
            }
        }
        else if (mIsEditMarkVisible != 0.0f && !mIsReference)
        {
            // Edit mark: flags above and below the cursor, on the side of the selected key (left of
            // the cursor for an end key, right of it for a start key).
            int endKey = (mEditMarkerPosition != eICE_BAR_START_KEY);
            poly.Vertices[0].z = poly.Vertices[1].z = poly.Vertices[2].z = poly.Vertices[3].z = 3.0f;
            float cursorX = ICE::Clamp(mCursorPostion * scale + offset, barX, mLength + barX);
            float left = cursorX - endKey * BAR_MARKER_SIZE;
            float right = (1 - endKey) * BAR_MARKER_SIZE + cursorX;

            poly.Vertices[0].y = poly.Vertices[1].y = mY - BAR_MARKER_SIZE;
            poly.Vertices[2].y = poly.Vertices[3].y = mY;
            poly.Vertices[0].x = poly.Vertices[3].x = left;
            poly.Vertices[1].x = poly.Vertices[2].x = right;
            TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);

            poly.Vertices[0].x = poly.Vertices[3].x = left;
            poly.Vertices[1].x = poly.Vertices[2].x = right;
            poly.Vertices[0].y = poly.Vertices[1].y = mY + barHeight + BAR_MARKER_SIZE;
            poly.Vertices[2].y = poly.Vertices[3].y = mY + barHeight;
            TheICERenderer->RenderPoly(&poly, &Yellow, &Yellow, ICE::eSolid, NULL);
        }
    }

    // Read-outs above the main bar.
    int textY = (int)(mY - 25.0f);
    if (!mIsReference)
    {
        if (mTanShowedElemID != -1)
        {
            // The upper tangent's length goes one line higher when the lower one is shown too.
            int upperY = textY - 18;
            if (mLowerTangentLength == BAR_TANGENT_UNSET)
                upperY = textY;
            int tangentX = (int)(mX + 200.0f);
            TheICERenderer->ScrShadowPrintf(tangentX, upperY, &White, &Black, "<%.1f>", mUpperTangentLength);
            if (mLowerTangentLength != BAR_TANGENT_UNSET)
                TheICERenderer->ScrShadowPrintf(tangentX, textY, &White, &Black, "<%.1f>", mLowerTangentLength);
        }
        if (mIsScrubInfoVisible)
        {
            int scrubX = (int)(mX + 100.0f);
            TheICERenderer->ScrShadowPrintf(scrubX, textY, &White, &Black, "(x%.1f)", mScrubSpeedMultiplier);
            TheICERenderer->ScrShadowPrintf(scrubX + 90, textY, &White, &Black, "%.1f x", mScrubSpeed);
        }
        if (mIsFPSVisible)
            TheICERenderer->ScrShadowPrintf((int)(mX + 190.0f), textY, &White, &Black, "%.1f fps", mFPS);
        if (mIsTimeVisible && mTimeInfoStr[0] != 0)
            TheICERenderer->ScrShadowPrintf((int)(mX + 260.0f), textY, &White, &Black, mTimeInfoStr);
        if (mFlashDotVisible)
        {
            // Dots running along under the time read-out while playing.
            TheICERenderer->ScrShadowPrintf((int)(mX + 260.0f) + 6 * mFlashDotCounter, textY + 8, &White, &Black, "--");
            if (++mFlashDotCounter > 18)
                mFlashDotCounter = 0;
        }
    }
}

/**
  \brief Number of decimal digits of a number (1 for 0).
  \param number  The number.
  \return        How many digits it is printed with, not counting a minus sign.
*/
// 0x83945EF0
int ICEWidgetTimeBar::GetNumDigits(int number)
{
    if (number == 0)
        return 1;

    int numDigits = 0;
    do
    {
        ++numDigits;
        number /= 10;
    }
    while (number != 0);
    return numDigits;
}
