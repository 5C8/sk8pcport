// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The stick gesture recognizer: loads the known patterns from a token file and matches the stick
/// input history against them point by point.

#include "recognizer.h"

#include "coreallocator/icoreallocator_interface.h"
#include "debug/debugoverlay.h"
#include "rw/math/fpu/scalar.h"
#include "scaffold/core/confman/consolevar.h"
#include "scaffold/core/memory/memcategories.h"
#include "scaffold/util/singletonholder.h"
#include "util/TokenFile.h"
#include "xcore/impl/print.h"

#include <math.h>

typedef SingletonHolder<Sk8::Debug::DebugOverlay, DynamicMemorySingletonTypeTraits<Sk8::Debug::DebugOverlay> > TheDebugOverlay;

/// One hour on a clock face in radians (pi / 6): "clock" points give a direction as an hour.
#define RECOGNIZER_CLOCK_HOUR_RADIANS 0.5235988f

/// The squared distance a pattern's points accept when the file sets no tolerance.
static const float DEFAULT_SQR_TOLERANCE_DIST = 0.4f * 0.4f;

namespace Recognizer {

/**
  \brief The squared distance between a and b minus a squared radius.
  \param a      First point.
  \param b      Second point.
  \param sqr_r  Squared radius.
  \return       Zero or less when a lies within the radius of b.
*/
// 0x82A7F7F0
#line 30
float CompareSquareDistance(const rw::math::vpu::Vector2 &a, const rw::math::vpu::Vector2 &b, float sqr_r)
{
    return rw::math::vpu::MagnitudeSquared(a - b) - sqr_r;
}

/**
  \brief A step of the input from the previous position to the current one.
  \param _prev  The previous input position.
  \param _pos   The current input position.
*/
// 0x82A7F860
#line 40
Matcher::SEGMENT::SEGMENT(rw::math::vpu::Vector2 _prev, rw::math::vpu::Vector2 _pos)
{

    prev = _prev;

    pos = _pos;
    delta = pos - prev;
}

/**
  \brief Starts the node over: not a candidate, aiming at the pattern's last point, with the
         pattern's first point and tolerance cached. Patterns are traced from the back of their
         point buffer to the front.
*/
// 0x82A83778
#line 49
void PatternNode::Reset()
{
    SetIsCandidate(false);


    SetIsFinished(false);
    const unsigned int numPoints = pattern->GetPoints().size();
    if (numPoints > 0)
    {
        SetPointIndex(numPoints - 1);
    }
    else
    {
        SetPointIndex(0);
    }
    pattern_firstpoint_cache = pattern->GetPoints().back();

    pattern_sqrtolerancedist_cache = pattern->GetSqrToleranceDist();
    SetTotalPatternTime(0);
    SetTimeWaitingOnNextPoint(0);
    SetNumPointsInPattern(numPoints);
}

/**
  \brief Creates an empty pattern.
  \param name  The pattern's name (truncated to kPatternNameLength).
*/
// 0x82A88F98
#line 72
Pattern::Pattern(const char *name)
    : mPatternPoints(kMaxPatternSamples)
{
    rw::core::stdc::StringnCopy(mName, name, kPatternNameLength);

    mSqrToleranceDist = DEFAULT_SQR_TOLERANCE_DIST;
}

/**
  \brief Destroys the pattern.
*/
// 0x82A859B0
#line 80
Pattern::~Pattern()
{
}

/**
  \brief The pattern's name.
*/
// 0x82A7C208
#line 84
const char *Pattern::GetName() const
{
    return mName;
}

/**
  \brief Creates an empty pattern list.
*/
// 0x82A84340
#line 89
KnownPatterns::KnownPatterns()
    : mDefaultSqrToleranceDist(DEFAULT_SQR_TOLERANCE_DIST)
{
}

/**
  \brief Destroys the list (the patterns are freed by Purge).
*/
// 0x82A83988
#line 94
KnownPatterns::~KnownPatterns()
{
}

/**
  \brief Deletes every known pattern and empties the list.
*/
// 0x82A86E08
#line 98
void KnownPatterns::Purge()
{

    for (unsigned int i = 0, count = mPatternList.size(); i < count; ++i)
    {
        delete mPatternList[i].pattern;
    }

    mPatternList.clear();
}

/**
  \brief Replaces the known patterns with those of a pattern file. The file is a list of tokens:
         global settings, then "pattern <name>" followed by the pattern's points ("clock <hour>
         <radius>" or "coord <x> <y>") and settings.
  \param filename  The pattern file.
*/
// 0x82A893F8
#line 109
void KnownPatterns::Load(const char *filename)
{
    Purge();

    TokenFile file(filename);

    // The pattern the points and settings that follow belong to.
    Pattern *pattern = NULL;
    const char *token = file.ReadStr();

    // Each point is pushed to the front of the pattern's buffer, so the buffer holds the
    // pattern back to front (the matcher traces it from the back).
    // The global time, speed and anticipation settings and the per-pattern minimum time are
    // read and ignored.

    while (token != NULL)
    {
        // Global settings.


        if (rw::core::stdc::StringCompare(token, "global_tolerance_dist") == 0)
        {
            const float dist = file.ReadFloat();
            mDefaultSqrToleranceDist = dist * dist;
        }
        else if (rw::core::stdc::StringCompare(token, "global_tolerance_time") == 0)
        {
            file.ReadFloat();
        }
        else if (rw::core::stdc::StringCompare(token, "global_tolerance_speed") == 0)
        {
            file.ReadFloat();
        }
        else if (rw::core::stdc::StringCompare(token, "global_anticipation_delay") == 0)
        {
            file.ReadFloat();
        }
        else if (rw::core::stdc::StringCompare(token, "pattern") == 0)
        {
            const char *name = file.ReadStr();
            pattern = AddPattern(name);
            pattern->SetSqrToleranceDist(mDefaultSqrToleranceDist);
        }
        else if (rw::core::stdc::StringCompare(token, "clock") == 0)
        {
            const int hour = file.ReadInt();
            const float radius = file.ReadFloat();
            rw::math::vpu::Vector2 snapshot;
            if (hour == 0)
            {
                // Hour 0 is the centre; otherwise 12 o'clock is up (-y), 3 o'clock right (+x).
                snapshot[0] = 0.0f; snapshot[1] = 0.0f;
            }
            else
            {
                const float angle = static_cast<float>(hour) * RECOGNIZER_CLOCK_HOUR_RADIANS;
                snapshot[0] = sinf(angle) * radius;
                snapshot[1] = -(cosf(angle) * radius);
            }
            pattern->GetPoints().push_front(snapshot);
        }
        else if (rw::core::stdc::StringCompare(token, "coord") == 0)
        {
            rw::math::vpu::Vector2 snapshot;
            snapshot[0] = file.ReadFloat();
            snapshot[1] = file.ReadFloat();
            pattern->GetPoints().push_front(snapshot);
        }
        else if (rw::core::stdc::StringCompare(token, "min_time") == 0)
        {
            file.ReadFloat();
        }
        else if (rw::core::stdc::StringCompare(token, "tolerance_dist") == 0)
        {
            XCORE_ASSERT(pattern);
            const float dist = file.ReadFloat();
            pattern->SetSqrToleranceDist(dist * dist);
        }
        else
        {
            XCORE_ASSERT(0);    // an unknown token
        }
        token = file.ReadStr();
    }
}

/**
  \brief Finds a known pattern by name.
  \param name  The pattern's name.
  \return      The pattern, or NULL when none has that name.
*/
// 0x82A7F898
#line 194
const Pattern *KnownPatterns::FindPattern(const char *name) const
{
    PatternList::const_iterator it = mPatternList.begin();
    PatternList::const_iterator end = mPatternList.end();
    for (; it != end; ++it)
    {
        const Pattern *pattern = it->pattern;
        if (rw::core::stdc::StringCompare(pattern->GetName(), name) == 0)
        {
            return pattern;
        }
    }

    return NULL;
}

/**
  \brief Resets every pattern's node (and so refreshes its caches of the pattern).
*/
// 0x82A83990
#line 210
void KnownPatterns::ResetPatternCaches()
{
    PatternList::iterator it = mPatternList.begin();
    PatternList::iterator end = mPatternList.end();
    for (; it != end; ++it)
    {
        it->Reset();
    }
}

/**
  \brief Creates a pattern and adds it to the list.
  \param name  The pattern's name.
  \return      The new pattern.
*/
// 0x82A89010
#line 220
Pattern *KnownPatterns::AddPattern(const char *name)
{
    Pattern *pattern = new (kMemCategory_System, "Recognizer::Pattern", EA::Allocator::MEM_PERM) Pattern(name);
    mPatternList.push_back(PatternNode(pattern));

    return pattern;
}

/**
  \brief Creates a matcher of the known patterns against an input history.
  \param patterns       The known patterns (the matcher copies their nodes).
  \param collectionkey  The recognizer attribute collection.
  \param _InputHistory  The input history (most recent position at the front).
*/
// 0x82A89108
#line 231
Matcher::Matcher(const KnownPatterns *patterns, unsigned __int64 collectionkey, const eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> > &_InputHistory)
    : mAttribs(collectionkey, 0), mMatchWasFoundLastUpdate(false), mpLastMatchedPattern(NULL), mInputHistoryBuffer(_InputHistory)
    , mPatternList(patterns->GetPatternList())
{
    RemoveAllCandidates();
}

/**
  \brief Destroys the matcher.
*/
// 0x82A839F8
#line 238
Matcher::~Matcher()
{
}

/**
  \brief Whether the input still holds the end of the last matched pattern.
  \param held  Receives the pattern's name when it does.
  \return      True while the input stays within tolerance of the pattern's front point.
*/
// 0x82A7F910
#line 243
bool Matcher::IsHoldingLastMatchedPattern(Matcher::HeldPattern &held)
{
    bool isHolding = false;
    if (mpLastMatchedPattern != NULL)
    {
        if (CompareSquareDistance(mInputHistoryBuffer.front(), mpLastMatchedPattern->GetPoints().front(), mpLastMatchedPattern->GetSqrToleranceDist()) <= 0.0f)
        {
            // Within tolerance of the point the pattern ends on.
            held.heldpatternname = mpLastMatchedPattern->GetName();
            isHolding = true;
        }
        else
        {
            // The input has left the pattern's end: it is no longer held.


            mpLastMatchedPattern = NULL;
        }
    }
    return isHolding;
}

/**
  \brief Advances the matching by the latest input step and reports a recognized pattern.
  \param match  Receives the recognized pattern.
  \return       True when a pattern was recognized this update.
*/
// 0x82A87828
#line 262
bool Matcher::FindMatch(Pattern::Match &match)
{
    if (mMatchWasFoundLastUpdate)
    {
        RemoveAllCandidates();

        mMatchWasFoundLastUpdate = false;
    }
    else if (mInputHistoryBuffer.size() > 1)
    {
        SEGMENT state(mInputHistoryBuffer[1], mInputHistoryBuffer[0]);


        if (FindMatchPattern(state, match))
        {
            // Start over on the next update.
            mpLastMatchedPattern = match.pattern;
            mMatchWasFoundLastUpdate = true;
            return true;
        }
    }

    return false;
}

static cVarBoolRef kOutputOnlyFinishedPatterns("Input", "kOutputOnlyFinishedPatterns", "Output only finished Patterns", true, NULL);

/**
  \brief Prints the candidate and finished patterns (gesture debug output).
  \param state  The input step being matched.
*/
// 0x82A85A78
#line 289
void Matcher::DebugOutputCandidatesAndFinished(const Matcher::SEGMENT &state)
{
    // Print only with more patterns than this (tweakable in the debugger).
    static unsigned int gosize = 10;
    if (mPatternList.size() > gosize)
    {
        // Count the candidates and the finished patterns.


        int numCandidates = 0;
        int numFinished = 0;
        for (tPatternContainer::iterator it = mPatternList.begin(), end = mPatternList.end(); it != end; ++it)
        {

            if (it->IsCandidate())
            {
                ++numCandidates;
            }
            if (it->IsFinished())
            {
                ++numFinished;
            }
        }

        if (numCandidates + numFinished > 0)
        {
            if (!kOutputOnlyFinishedPatterns)
            {
                XCORE_PRINT("Input", "I = (%0.2f, %0.2f -> %0.4f)", static_cast<float>(state.pos.GetX()), static_cast<float>(state.pos.GetY()), static_cast<float>(rw::math::vpu::MagnitudeSquared(state.delta)));
                if (numCandidates > 0)
                {
                    XCORE_PRINT("Input", "\tC = { ");
                    tPatternContainer::iterator it = mPatternList.begin();
                    tPatternContainer::iterator end = mPatternList.end();
                    for (; it != end; ++it)
                    {
                        if (it->IsCandidate())
                        {
                            // The candidate's pattern, the point it is heading for, the number of
                            // points and the time spent, then that point.
                            const Pattern *pattern = it->pattern;
                            const unsigned int pointIndex = it->GetPointIndex();



                            XCORE_PRINT("Input", ", %s (%d, %d) (t=%d) (%0.2f, %0.2f)", pattern->GetName(), it->GetPointIndex(), it->GetNumPointsInPattern(), it->GetTotalPatternTime(), static_cast<float>(pattern->GetPoints()[pointIndex].GetX()), static_cast<float>(pattern->GetPoints()[pointIndex].GetY()));
                        }
                    }
                    XCORE_PRINT("Input", "}\n");
                }
            }

            if (numFinished > 0)
            {
                if (kOutputOnlyFinishedPatterns)
                {
                    XCORE_PRINT("Input", "Finished: Pattern, Error, Time, NumPoints\n");
                }
                else
                {
                    XCORE_PRINT("Input", "\tF = { ");
                }

                tPatternContainer::iterator it = mPatternList.begin();
                tPatternContainer::iterator end = mPatternList.end();
                for (; it != end; ++it)
                {
                    if (it->IsFinished())
                    {
                        // Error, time and number of points, and the time per point (alone and
                        // weighted by the error).
                        const int time = it->GetTotalPatternTime();
                        const int numPoints = it->GetNumPointsInPattern();
                        const float timePerPoint = static_cast<float>(time) / static_cast<float>(numPoints);

                        if (kOutputOnlyFinishedPatterns)
                        {
                            XCORE_PRINT("Input", "%s, %0.3f, %d, %d\n", it->pattern->GetName(), it->GetTotalError(), time, numPoints);
                        }
                        else
                        {
                            XCORE_PRINT("Input", ", %s (e=%0.2f, t=%d, n=%d, t/n=%0.4f, e*t/n=%0.4f)", it->pattern->GetName(), it->GetTotalError(), time, numPoints, timePerPoint, it->GetTotalError() * timePerPoint);
                        }
                    }
                }
                XCORE_PRINT("Input", "}\n");
            }
        }
    }
}

// Gesture debug output, and the speed range of a recognized gesture (time per pattern point).
static cVarBoolRef kDisplayGestureDebug("Input", "kDisplayGestureDebug", "Display Gestures Info", false, NULL);
static cVarFloatRef kFastestGestureRatio("Input", "kFastestGestureRatio", "Fastest Ratio", 1.75f, 0.0f, 3.0f, NULL);
static cVarFloatRef kSlowestGestureRatio("Input", "kSlowestGestureRatio", "Slowest Ratio", 4.4f, 0.0f, 10.0f, NULL);
static cVarFloatRef kRemapGestureRatio("Input", "kRemapGestureRatio", "Remap Ratio", 0.5f, 0.0f, 1.0f, NULL);

/**
  \brief Advances every pattern by an input step and picks the best finished one.
  \param state  The input step.
  \param match  Receives the winning pattern, its error, time and normalized speed.
  \return       True when a pattern finished.
*/
// 0x82A86EF0
#line 386
bool Matcher::FindMatchPattern(Matcher::SEGMENT &state, Pattern::Match &match)
{

    UpdatePatterns(state);


    if (kDisplayGestureDebug)
    {
        DebugOutputCandidatesAndFinished(state);
    }



    match.Reset();


    PatternNode *winner = PickWinner();
    if (winner == NULL)
    {
        return false;
    }

    // The match reports the pattern, the time it took, its error and the input's speed: the
    // time per pattern point mapped from 1 (kFastestGestureRatio or faster) to 0 (kSlowestGestureRatio or slower).
    match.pattern = winner->pattern;
    match._time = static_cast<float>(winner->GetTotalPatternTime());
    match._error = winner->GetTotalError();





    const float ratio = match._time / winner->GetNumPointsInPattern();




    if (ratio <= kFastestGestureRatio)
    {


        match._NormalizedSpeed = 1.0f;



    }
    else if (ratio >= kSlowestGestureRatio)
    {

        match._NormalizedSpeed = 0.0f;
    }
    else
    {
        const float scale = 1.0f / (kFastestGestureRatio - kSlowestGestureRatio);
        const float offset = -(kSlowestGestureRatio * scale);
        match._NormalizedSpeed = scale * ratio + offset;
    }




    return true;
}

/**
  \brief Makes every pattern a non-candidate, not finished.
*/
// 0x82A7F9D8
#line 450
void Matcher::RemoveAllCandidates()
{
    tPatternContainer::iterator it = mPatternList.begin();
    tPatternContainer::iterator end = mPatternList.end();
    for (; it != end; ++it)
    {


        it->SetIsCandidate(false);
        it->SetIsFinished(false);
    }
}

static cVarFloatRef kSqInputDeltaRequiredForTimeIncrement("Input", "kSqInputDeltaRequiredForTimeIncrement", "Square Delta for Time Increment", 0.05f, 0.0f, 3.0f, NULL);

/**
  \brief Advances every pattern by an input step: a pattern becomes a candidate when the input
         comes within tolerance of its first point, then follows the input point by point
         (accumulating error and time) until it finishes on its last point, or is culled after
         waiting too long for the input to reach its next point.
  \param state  The input step.
*/
// 0x82A85F38
#line 468
void Matcher::UpdatePatterns(const Matcher::SEGMENT &state)
{
    tPatternContainer::iterator it = mPatternList.begin();
    tPatternContainer::iterator end = mPatternList.end();
    for (; it != end; ++it)
    {

        if (it->IsCandidate())
        {
            if (!it->IsFinished())
            {
                const Pattern *pattern = it->pattern;

                // The point the candidate is heading for and the one it last reached.
                const rw::math::vpu::Vector2 &nextPoint = pattern->GetPoints()[it->GetPointIndex()];
                const rw::math::vpu::Vector2 &lastPoint = pattern->GetPoints()[it->GetPointIndex() + 1];


                const float tolerance = it->GetPatternSqrToleranceDistCache();



                const float sqrDistNext = rw::math::vpu::MagnitudeSquared(nextPoint - state.pos);
                const float sqrDistLast = rw::math::vpu::MagnitudeSquared(lastPoint - state.pos);













                if (sqrDistNext > tolerance)
                {
                    // Not at the next point yet: time runs, unless the input still stays on the first point.
                    if (it->GetNumPointsInPattern() - it->GetPointIndex() != 2 || sqrDistLast > tolerance)
                    {








                        it->IncrementTotalPatternTime();
                        it->IncrementTimeWaitingOnNextPoint();
                    }

                    if (it->GetTimeWaitingOnNextPoint() > mAttribs.NumTicksPatternNotInRangeBeforeCulling())
                    {
                        // Waited too long: the pattern drops out.
                        it->SetIsCandidate(false);
                        it->SetIsFinished(false);
                    }

                }
                else
                {
                    // Reached the next point: add its error, then aim at the point after it, or
                    // finish on the last one.

                    it->SetTotalError(it->GetTotalError() + sqrDistNext);
                    it->IncrementTotalPatternTime();

                    if (it->GetPointIndex() > 0)
                    {
                        it->DecrementPointIndex();
                        it->SetTimeWaitingOnNextPoint(0);
                    }
                    else
                    {
                        it->SetIsFinished(true);
                    }
                }
            }
        }
        else
        {
            // Not a candidate yet: it becomes one when the input comes within tolerance of the
            // pattern's first point, and heads for the second.
            const rw::math::vpu::Vector2 &pos = state.pos;
            const float sqrDist = rw::math::vpu::MagnitudeSquared(it->GetPatternFirstPointCache() - pos);
            if (sqrDist <= it->GetPatternSqrToleranceDistCache())
            {
                it->SetIsCandidate(true);
                it->SetPointIndex(it->GetNumPointsInPattern() - 2);
                it->SetTotalError(sqrDist);
                it->IncrementTotalPatternTime();
            }
        }
    }
}

#line 612
static cVarFloatRef kMinError("Input", "kMinError", "Minimum Error", 0.15f, 0.0001f, 1.0f, NULL);
static cVarFloatRef kMaxError("Input", "kMaxError", "Maximum Error", 0.15f, 0.0001f, 2.0f, NULL);

/**
  \brief The best finished pattern: most points for the least time and error per point.
  \return The winning node, or NULL when no pattern finished.
*/
// 0x82A7FA58
#line 627
PatternNode *Matcher::PickWinner()
{
    // score = points^4 / (error per point * time), with the error per point clamped to
    // [kMinError / points, kMaxError] (kMinError bounds the total error).

    PatternNode *winner = NULL;
    float bestScore = 0.0f;
    for (tPatternContainer::iterator it = mPatternList.begin(), end = mPatternList.end(); it != end; ++it)
    {

        if (it->IsFinished())
        {


            const float totalError = it->GetTotalError();
            const float numPoints = static_cast<float>(it->GetNumPointsInPattern());
            const float errorPerPoint = rw::math::fpu::Min<float>(kMaxError, rw::math::fpu::Max<float>(kMinError, totalError) / numPoints);




            const float score = (numPoints * numPoints * numPoints * numPoints) / (errorPerPoint * it->GetTotalPatternTime());

            if (winner == NULL || score > bestScore)
            {







                winner = &*it;
                bestScore = score;
            }
        }
    }

    if (winner != NULL && kDisplayGestureDebug)
    {
        XCORE_PRINT("Input", "*********\n");
        XCORE_PRINT("Input", "Pattern %s matched (e=%0.2f, t=%d, n=%d, score=%0.3f)\n", winner->pattern->GetName(), winner->GetTotalError(), winner->GetTotalPatternTime(), winner->GetNumPointsInPattern(), bestScore);
        XCORE_PRINT("Input", "*********\n");
    }


    return winner;
}

/// Pixels between the lines of the matched pattern's text.
enum { kTextLineHeight = 15 };

/**
  \brief Draws the matched pattern and the input history over it, with the pattern's name, the
         input's speed and an accuracy rating.
  \param drawinfo  The match, where and how to draw it.
*/
// 0x82A86318
#line 677
void Matcher::DebugDrawMatchedPattern(const Matcher::DebugDrawInfo &drawinfo) const
{

    Sk8::Debug::DebugOverlay &overlay = TheDebugOverlay::Get();

    const Pattern::tPatternPointContainer &points = drawinfo._MatchedPattern->pattern->GetPoints();


    for (int i = 1, count = points.size(); i < count; ++i)
    {
        rw::math::vpu::Vector2 line_start = drawinfo._Centre + points[i - 1] * drawinfo._PixelsInScale;
        rw::math::vpu::Vector2 line_end = drawinfo._Centre + points[i] * drawinfo._PixelsInScale;

        overlay.DrawLine2D(line_start, line_end, 1, drawinfo._MatchedPatternColour, drawinfo._LifeTime);
    }



    if (drawinfo._DrawUserInput)
    {
        // The input, over the pattern.

        for (int i = 1; i < mInputHistoryBuffer.size(); ++i)
        {
            rw::math::vpu::Vector2 line_start = drawinfo._Centre + mInputHistoryBuffer[i - 1] * drawinfo._PixelsInScale;
            rw::math::vpu::Vector2 line_end = drawinfo._Centre + mInputHistoryBuffer[i] * drawinfo._PixelsInScale;

            overlay.DrawLine2D(line_start, line_end, 1, drawinfo._UserInputColour, drawinfo._LifeTime);
        }
    }



    // The text goes below the left end of the drawing area.
    const rw::math::vpu::Vector2 textLeft = drawinfo._Centre - drawinfo._PixelsInScale * rw::math::vpu::GetVector2_XAxis();
    const rw::math::vpu::Vector2 textBottom = drawinfo._PixelsInScale * rw::math::vpu::GetVector2_YAxis() + drawinfo._Centre;
    int textX = rw::math::vpu::IntCeil(static_cast<float>(textLeft.GetX()));
    int textY = rw::math::vpu::IntCeil(static_cast<float>(textBottom.GetY()));






    textY += kTextLineHeight;
    overlay.DrawText2DPersistent(textX, textY, xcore::tRGBA::kYellow, false, drawinfo._LifeTime, "Trick : %s", drawinfo._MatchedPattern->pattern->GetName());





    textY += kTextLineHeight;
    overlay.DrawText2DPersistent(textX, textY, xcore::tRGBA::kYellow, false, drawinfo._LifeTime, "Speed : %0.2f", drawinfo._MatchedPattern->_NormalizedSpeed);

    // The accuracy rating of the match's error.

    textY += kTextLineHeight;
    const char *accuracy;
    if (drawinfo._MatchedPattern->_error < 0.15f)
    {
        accuracy = "Perfect";
    }
    else if (drawinfo._MatchedPattern->_error < 0.4f)
    {
        accuracy = "Good";
    }
    else if (drawinfo._MatchedPattern->_error < 0.55f)
    {
        accuracy = "Average";
    }
    else if (drawinfo._MatchedPattern->_error < 0.7f)
    {
        accuracy = "Sloppy";
    }
    else
    {
        accuracy = "Bad";
    }

    overlay.DrawText2DPersistent(textX, textY, xcore::tRGBA::kYellow, false, drawinfo._LifeTime, "Accuracy : %s", accuracy);



}

} // namespace Recognizer
