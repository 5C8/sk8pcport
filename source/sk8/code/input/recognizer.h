// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The stick gesture recognizer: known input patterns and the matcher that recognizes them.

#ifndef INPUT_RECOGNIZER_H
#define INPUT_RECOGNIZER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/bonus/ring_buffer.h"
#include "EASTL/fixed_vector.h"
#include "generated/attribsys/classes/recognizer.h"
#include "rw/math/vpu/vector2.h"
#include "xcore/containers/xring_buffer.h"
#include "xcore/impl/assert.h"
#include "xcore/impl/colour.h"
#include "input/gameinputman.h"
namespace Recognizer {

// (#line: the inline members sit on the lines of the original header, where the bit-field
// setters' asserts report them.)

/// A named stick gesture: the points of its path and how close the input must come to each.
class Pattern
{
public:
    /// A match of the input against a pattern: the pattern, the input's speed relative to it, the
    /// accumulated error and the time taken.
    struct Match
    {
        const Pattern *pattern;
        float _NormalizedSpeed;
        float _error;
        float _time;

        // 0x82A7F5F8
#line 37
        Match() : pattern(NULL), _NormalizedSpeed(0.0f), _error(1000000.0f), _time(0.0f) {}

        // 0x82A7BD40
#line 43
        void Reset()
        {
            _NormalizedSpeed = 0.0f;
            pattern = NULL;
            _time = 0.0f;
            _error = 1000000.0f;
        }
    };

    typedef xcore::xring_buffer<rw::math::vpu::Vector2,46,1> tPatternPointContainer;
    static const int kPatternNameLength = 32;
    static const int kMaxPatternSamples = 6;
private:
    xcore::xring_buffer<rw::math::vpu::Vector2,46,1> mPatternPoints;
    float mSqrToleranceDist;
    char mName[32];

public:
    Pattern(const char *name);

    ~Pattern();

    const char *GetName() const;

    // 0x82A7BD80
#line 64
    const xcore::xring_buffer<rw::math::vpu::Vector2,46,1> &GetPoints() const { return mPatternPoints; }

    // 0x82A7BD78
#line 68
    xcore::xring_buffer<rw::math::vpu::Vector2,46,1> &GetPoints() { return mPatternPoints; }

    // 0x82A7BD88
#line 72
    float GetSqrToleranceDist() const { return mSqrToleranceDist; }
    // 0x82A7BD98
    void SetSqrToleranceDist(float sqrtolerance) { mSqrToleranceDist = sqrtolerance; }
};

/// A known pattern's matching state while the input is followed: whether it is a candidate or
/// finished, the next point to reach, the time spent, and caches of the pattern's tolerance and
/// first point. The counters are bit-fields; their setters assert that the value fits.
struct PatternNode
{
    const Pattern *pattern;
private:
    unsigned int mIsCandidate : 1;
    unsigned int mIsFinished : 1;
    unsigned int mPointIndex : 4;
    unsigned int mTotalPatternTime : 10;
    unsigned int mTimeWaitingOnNextPoint : 6;
    unsigned int mNumPointsInPattern : 4;
    float mTotalError;
    float pattern_sqrtolerancedist_cache;
    rw::math::vpu::Vector2 pattern_firstpoint_cache;

public:
    // 0x82A840F8
#line 84
    PatternNode(const Pattern *pattern)
        : pattern(pattern)
    {
        Reset();
    }

    void Reset();

    bool operator==(const Pattern *) const;

    // 0x82A7BDA8
#line 98
    unsigned int GetPointIndex() const { return mPointIndex; }

    // 0x82A7BDB8
#line 100
    void DecrementPointIndex()
    {   XCORE_ASSERT_MSG(mPointIndex > 0, "mPointIndex is about to wrap! Underflow %d\n", mPointIndex);
        --mPointIndex;
    }

    // 0x82A7BE50
#line 105
    void SetPointIndex(unsigned int val)
    {   mPointIndex = val;
        XCORE_ASSERT_MSG(mPointIndex == val, "Size of bitfield: mPointIndex is too small to hold %d\n", val);
    }

    // 0x82A7BEC8
#line 110
    unsigned int GetTotalPatternTime() const { return mTotalPatternTime; }
    // 0x82A7BED8
    void IncrementTotalPatternTime() { ++mTotalPatternTime; }

    // 0x82A7BEF8
#line 113
    void SetTotalPatternTime(unsigned int val)
    {   mTotalPatternTime = val;
        XCORE_ASSERT_MSG(mTotalPatternTime == val, "Size of bitfield: mPatternTime is too small to hold %d\n", val);
    }

    // 0x82A7BF70
#line 118
    unsigned int GetTimeWaitingOnNextPoint() const { return mTimeWaitingOnNextPoint; }
    // 0x82A7BF80
    void IncrementTimeWaitingOnNextPoint() { ++mTimeWaitingOnNextPoint; }

    // 0x82A7BFA0
#line 121
    void SetTimeWaitingOnNextPoint(unsigned int TicksNotInRangeButMovingTowards)
    {   mTimeWaitingOnNextPoint = TicksNotInRangeButMovingTowards;
        XCORE_ASSERT_MSG(mTimeWaitingOnNextPoint == TicksNotInRangeButMovingTowards, "Size of bitfield: mTimeWaitingOnNextPoint is too small to hold %d\n", TicksNotInRangeButMovingTowards);
    }

    // 0x82A7C018
#line 126
    int GetNumPointsInPattern() const { return mNumPointsInPattern; }

    // 0x82A7C028
#line 128
    void SetNumPointsInPattern(unsigned int numpoints)
    {   mNumPointsInPattern = numpoints;
        XCORE_ASSERT_MSG(mNumPointsInPattern == numpoints, "Size of bitfield: time is too small to hold %d\n", numpoints);
    }

    // 0x82A7C0A0
#line 133
    bool IsCandidate() const { return mIsCandidate; }

    /// Makes the node a candidate (or not) with no time or error accumulated yet.
    // 0x82A7F630
#line 135
    void SetIsCandidate(bool iscandidate)
    {
        mIsCandidate = iscandidate;
        SetTotalPatternTime(0);
        SetTimeWaitingOnNextPoint(0);
        mTotalError = 0.0f;
    }

    // 0x82A7C0B0
#line 142
    bool IsFinished() const { return mIsFinished != 0; }
    // 0x82A7C0C0
    void SetIsFinished(bool isfinished) { mIsFinished = isfinished; }

    // 0x82A7C0E0
#line 145
    float GetTotalError() const { return mTotalError; }
    // 0x82A7C0F0
    void SetTotalError(float val) { mTotalError = val; }

    // 0x82A7C100
#line 148
    const rw::math::vpu::Vector2 &GetPatternFirstPointCache() const { return pattern_firstpoint_cache; }
    // 0x82A7C110
    float GetPatternSqrToleranceDistCache() const { return pattern_sqrtolerancedist_cache; }
};

/// The patterns the recognizer knows (loaded from a file), at most kMaxPatternsInList.
class KnownPatterns
{
    typedef eastl::fixed_vector<PatternNode,80,0,eastl::allocator> PatternList;
public:
    static const int kMaxPatternsInList = 80;
private:
    eastl::fixed_vector<PatternNode,80,0,eastl::allocator> mPatternList;
    float mDefaultSqrToleranceDist;

public:
    KnownPatterns();

    ~KnownPatterns();

    void Purge();

    void Load(const char *filename);

    const Pattern *FindPattern(const char *name) const;

    Pattern *AddPattern(const char *name);

    void ResetPatternCaches();

    int GetCount() const;

    const Pattern *operator[](int) const;

    const Pattern *GetPattern(int) const;

    // 0x82A7C120
#line 207
    const eastl::fixed_vector<PatternNode,80,0,eastl::allocator> &GetPatternList() const { return mPatternList; }
};

/// Follows the stick input history and finds the known pattern it traces (with debug drawing of
/// the match); its tuning comes from the recognizer attributes.
class Matcher
{
    typedef eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> > tInputHistory;
public:
    /// The name of a pattern the input is holding at its end.
    struct HeldPattern
    {
        const char *heldpatternname;
    };

    /// How to draw a matched pattern and the input over it.
    struct DebugDrawInfo
    {
        const Pattern::Match *_MatchedPattern;
        rw::math::vpu::Vector2 _Centre;
        xcore::tRGBA _MatchedPatternColour;
        xcore::tRGBA _UserInputColour;
        int _LifeTime;
        bool _DrawUserInput;
        float _PixelsInScale;
    };

    /// One step of the input: its position, the previous position and the difference.
    struct SEGMENT
    {
        rw::math::vpu::Vector2 pos;
        rw::math::vpu::Vector2 prev;
        rw::math::vpu::Vector2 delta;

        SEGMENT(rw::math::vpu::Vector2 _prev, rw::math::vpu::Vector2 _pos);
    };

    typedef eastl::fixed_vector<PatternNode,80,0,eastl::allocator> tPatternContainer;
private:
    Attrib::Gen::recognizer mAttribs;
    unsigned int mMatchWasFoundLastUpdate : 1;
    const Pattern *mpLastMatchedPattern;
    const eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> > &mInputHistoryBuffer;
    eastl::fixed_vector<PatternNode,80,0,eastl::allocator> mPatternList;

public:
    Matcher(const KnownPatterns *patterns, unsigned __int64 collectionkey, const eastl::ring_buffer<rw::math::vpu::Vector2,eastl::vector<rw::math::vpu::Vector2,eastl::allocator> > &_InputHistory);

    ~Matcher();

    bool FindMatch(Pattern::Match &match);

    bool IsHoldingLastMatchedPattern(Matcher::HeldPattern &held);

    void DebugDrawMatchedPattern(const Matcher::DebugDrawInfo &drawinfo) const;

private:
    void DebugOutputCandidatesAndFinished(const Matcher::SEGMENT &state);

    bool FindMatchPattern(Matcher::SEGMENT &state, Pattern::Match &match);

    void UpdatePatterns(const Matcher::SEGMENT &state);

    void RemoveAllCandidates();

    PatternNode *PickWinner();
};

float CompareSquareDistance(const rw::math::vpu::Vector2 &a, const rw::math::vpu::Vector2 &b, float sqr_r);

} // namespace Recognizer

#endif // INPUT_RECOGNIZER_H
