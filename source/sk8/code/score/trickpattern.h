// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Trick patterns of the scoring system: the scorable and trick enums, pattern items (an exact trick
/// or a trick type), patterns of up to four items, and the matchers that follow active patterns as
/// tricks land.
///
/// The inline asserts pass __LINE__ to xcore::FailAssert and the binary has those numbers: the #line
/// directives put each assert on its line of the original file.

#ifndef SCORE_TRICKPATTERN_H
#define SCORE_TRICKPATTERN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/impl/assert.h"

namespace Sk8 {
namespace Debug {

class DebugOverlay;

} // namespace Debug

namespace Score {

class Scorable;
class TrickEntry;

enum
{
    MAX_TRICKS_IN_TRICK_PATTERN = 4  ///< Items a TrickPattern holds (TrickPattern::mItems).
};

/// Score multiplier steps (x1 to x3 in halves).
enum EMultiplier
{
    eMultiplier_One = 0,
    eMultiplier_ThreeHalves = 1,
    eMultiplier_Two = 2,
    eMultiplier_FiveHalves = 3,
    eMultiplier_Three = 4,
    eMultiplier_Max = 5,
};

/// Direction of a revert.
enum ERevertType
{
    eRevertTypeNone = 0,
    eRevertTypeFS = 1,
    eRevertTypeBS = 2,
};

/// Axis of a rotation.
enum ERotationType
{
    eRotationTypeYaw = 0,
    eRotationTypeRoll = 1,
    eRotationTypePitch = 2,
};

/// Every scorable trick (powerslides, manuals, reverts, grinds and slides, grabs, flips, airs).
enum EScorableID
{
    eScorableID_INVALID = -1,
    eScorableID_fspowerslide = 0,
    eScorableID_bspowerslide = 1,
    eScorableID_nosemanual = 2,
    eScorableID_tailmanual = 3,
    eScorableID_fsrevert = 4,
    eScorableID_bsrevert = 5,
    eScorableID_bs_5_o = 6,
    eScorableID_bs_50_50 = 7,
    eScorableID_bs_blunt = 8,
    eScorableID_bs_board = 9,
    eScorableID_bs_crook = 10,
    eScorableID_bs_feeble = 11,
    eScorableID_bs_lip = 12,
    eScorableID_bs_noseblunt = 13,
    eScorableID_bs_nosegrind = 14,
    eScorableID_bs_noseslide = 15,
    eScorableID_bs_overcrook = 16,
    eScorableID_bs_overwilly = 17,
    eScorableID_bs_salad = 18,
    eScorableID_bs_smith = 19,
    eScorableID_bs_tailslide = 20,
    eScorableID_bs_willy = 21,
    eScorableID_fs_5_o = 22,
    eScorableID_fs_50_50 = 23,
    eScorableID_fs_blunt = 24,
    eScorableID_fs_board = 25,
    eScorableID_fs_crook = 26,
    eScorableID_fs_feeble = 27,
    eScorableID_fs_lip = 28,
    eScorableID_fs_noseblunt = 29,
    eScorableID_fs_nosegrind = 30,
    eScorableID_fs_noseslide = 31,
    eScorableID_fs_overcrook = 32,
    eScorableID_fs_overwilly = 33,
    eScorableID_fs_salad = 34,
    eScorableID_fs_smith = 35,
    eScorableID_fs_tailslide = 36,
    eScorableID_fs_willy = 37,
    eScorableID_grind5_o = 38,
    eScorableID_grind5050 = 39,
    eScorableID_grindcrooks = 40,
    eScorableID_grindfeeble = 41,
    eScorableID_grindnose = 42,
    eScorableID_grindovercrooks = 43,
    eScorableID_grindoverwilly = 44,
    eScorableID_grindsalad = 45,
    eScorableID_grindsmith = 46,
    eScorableID_grindwilly = 47,
    eScorableID_slideblunt = 48,
    eScorableID_slideboard = 49,
    eScorableID_slidelip = 50,
    eScorableID_slidenblunt = 51,
    eScorableID_slidenose = 52,
    eScorableID_slidetail = 53,
    eScorableID_bsgrab = 54,
    eScorableID_bsgrab_down = 55,
    eScorableID_bsgrab_left = 56,
    eScorableID_bsgrab_right = 57,
    eScorableID_bsgrab_up = 58,
    eScorableID_christ_air = 59,
    eScorableID_coffin = 60,
    eScorableID_dblgrab = 61,
    eScorableID_fsgrab = 62,
    eScorableID_fsgrab_down = 63,
    eScorableID_fsgrab_left = 64,
    eScorableID_fsgrab_right = 65,
    eScorableID_fsgrab_up = 66,
    eScorableID_gnd_bsgrab = 67,
    eScorableID_gnd_dblgrab = 68,
    eScorableID_gnd_fsgrab = 69,
    eScorableID_mutegrab = 70,
    eScorableID_mutegrab_down = 71,
    eScorableID_mutegrab_left = 72,
    eScorableID_mutegrab_up = 73,
    eScorableID_nosegrab = 74,
    eScorableID_nosegrab_left = 75,
    eScorableID_nosegrab_right = 76,
    eScorableID_rocketair = 77,
    eScorableID_stalegrab = 78,
    eScorableID_stalegrab_down = 79,
    eScorableID_stalegrab_left = 80,
    eScorableID_stalegrab_up = 81,
    eScorableID_tailgrab = 82,
    eScorableID_tailgrab_left = 83,
    eScorableID_tailgrab_right = 84,
    eScorableID_360flip = 85,
    eScorableID_360hardflip = 86,
    eScorableID_360inwardheelflip = 87,
    eScorableID_360popshuvit = 88,
    eScorableID_fs360popshuvit = 89,
    eScorableID_fspopshuvit = 90,
    eScorableID_hardflip = 91,
    eScorableID_heelflip = 92,
    eScorableID_heelflip2 = 93,
    eScorableID_heelflip3 = 94,
    eScorableID_inwardheelflip = 95,
    eScorableID_kickflip = 96,
    eScorableID_kickflip2 = 97,
    eScorableID_kickflip3 = 98,
    eScorableID_laserflip = 99,
    eScorableID_latebackfootheelflip = 100,
    eScorableID_latebackfootkickflip = 101,
    eScorableID_latebsshuv = 102,
    eScorableID_latefsshuv = 103,
    eScorableID_lateheelflip = 104,
    eScorableID_latekickflip = 105,
    eScorableID_n_360flip = 106,
    eScorableID_n_360hardflip = 107,
    eScorableID_n_360inwardheelflip = 108,
    eScorableID_n_360popshuvit = 109,
    eScorableID_n_fs360popshuvit = 110,
    eScorableID_n_fspopshuvit = 111,
    eScorableID_n_hardflip = 112,
    eScorableID_n_heelflip = 113,
    eScorableID_n_heelflip2 = 114,
    eScorableID_n_heelflip3 = 115,
    eScorableID_n_inwardheelflip = 116,
    eScorableID_n_kickflip = 117,
    eScorableID_n_kickflip2 = 118,
    eScorableID_n_kickflip3 = 119,
    eScorableID_n_laserflip = 120,
    eScorableID_n_popshuvit = 121,
    eScorableID_n_varialheelflip = 122,
    eScorableID_n_varialkickflip = 123,
    eScorableID_popshuvit = 124,
    eScorableID_varialheelflip = 125,
    eScorableID_varialkickflip = 126,
    eScorableID_nollie = 127,
    eScorableID_ollie = 128,
    eScorableID_air_horizontal_distance = 129,
    eScorableID_air_height_to_peak = 130,
    eScorableID_air_total_height_gain = 131,
    eScorableID_air_player_spin = 132,
    eScorableID_air_player_flip = 133,
    eScorableID_heelflip4 = 134,
    eScorableID_kickflip4 = 135,
    eScorableID_n_heelflip4 = 136,
    eScorableID_n_kickflip4 = 137,
    eScorableID_nofoot_air = 138,
    eScorableID_NUM = 139,
};

/// Category of a scorable.
enum EScorableIDCategory
{
    eScorableIDCategory_INVALID = -1,
    eScorableIDCategory_GROUND = 0,
    eScorableIDCategory_GRINDS = 1,
    eScorableIDCategory_GRABS = 2,
    eScorableIDCategory_FLIPS = 3,
    eScorableIDCategory_AIR = 4,
    eScorableIDCategory_METRIC = 5,
    eScorableIDCategory_NUM = 6,
};

/// Difficulty of a trick.
enum ETrickDifficulty
{
    eTrickDifficultyBasic = 0,
    eTrickDifficultyMedium = 1,
    eTrickDifficultyHard = 2,
    eTrickDifficultyNone = 3,
};

/// Controller inputs (buttons, sticks, d-pad directions) of the trick system.
enum ETrickInput
{
    eTrickInput_NONE = 0,
    eTrickInput_SELECT = 1,
    eTrickInput_START = 2,
    eTrickInput_NEXT = 3,
    eTrickInput_PREVIOUS = 4,
    eTrickInput_OPTION = 5,
    eTrickInput_MISC = 6,
    eTrickInput_R2 = 7,
    eTrickInput_L2 = 8,
    eTrickInput_L1 = 9,
    eTrickInput_R1 = 10,
    eTrickInput_L3 = 11,
    eTrickInput_R3 = 12,
    eTrickInput_RSTICKUP = 13,
    eTrickInput_RSTICKDOWN = 14,
    eTrickInput_RSTICKLEFT = 15,
    eTrickInput_RSTICKRIGHT = 16,
    eTrickInput_DUP = 17,
    eTrickInput_DDOWN = 18,
    eTrickInput_DLEFT = 19,
    eTrickInput_DRIGHT = 20,
    eTrickInput_LSTICKUP = 21,
    eTrickInput_LSTICKDOWN = 22,
    eTrickInput_LSTICKLEFT = 23,
    eTrickInput_LSTICKRIGHT = 24,
    eTrickInput_Max = 25,
};

/// What a trick metric measures (distance, height, step-up, board roll, player yaw or pitch, time).
enum ETrickMetricType
{
    eTrickMetricTypeNone = 0,
    eTrickMetricTypeDistanceAccumulated = 1,
    eTrickMetricTypeDistanceOverall = 2,
    eTrickMetricTypeHeight = 3,
    eTrickMetricTypeStepUp = 4,
    eTrickMetricTypeBoardRoll = 5,
    eTrickMetricTypePlayerYaw = 6,
    eTrickMetricTypePlayerPitch = 7,
    eTrickMetricTypeTime = 8,
    eTrickMetricTypeMax = 9,
};

/// How a pattern item matches a trick: the exact trick or any trick of a type.
enum ETrickPatterMatchType
{
    eTrickPatterMatchTypeInvalid = 0,
    eTrickPatterMatchTypeExactTrick = 1,
    eTrickPatterMatchTypeTrickType = 2,
    eTrickPatterMatchTypeMax = 3,
};

/// State of a trick in progress.
enum ETrickStatus
{
    eTrickStatusInvalid = 0,
    eTrickStatusInProgress = 1,
    eTrickStatusLanded = 2,
    eTrickStatusTransitioned = 3,
    eTrickStatusWipedOut = 4,
    eTrickStatusMax = 5,
};

/// Type of a trick.
enum ETrickType
{
    eTrickTypeNone = 0,
    eTrickTypeAir = 1,
    eTrickTypeFlip = 2,
    eTrickTypeGap = 3,
    eTrickTypeGrab = 4,
    eTrickTypeGrind = 5,
    eTrickTypeInvert = 6,
    eTrickTypeLip = 7,
    eTrickTypeManual = 8,
    eTrickTypeSlide = 9,
    eTrickTypeSpin = 10,
    eTrickTypeRevert = 11,
    eTrickTypeMax = 12,
};

/// Static description of a scorable: its ids, category, trick type and name.
struct ScorableInfo
{
    EScorableID mTrick;
    EScorableID mTrickConsumed;
    EScorableID mBaseScorable;
    EScorableIDCategory mCategory;
    ETrickType mTrickType;
    const char *mName;
};

/// Points per unit of each of a trick's metrics.
struct TrickMetricPoints
{
    float mPointsPerUnit[7];
};

/// Types of a trick's metrics.
struct TrickMetricTypes
{
    ETrickMetricType mType[7];
};

/// Value of a trick metric, integer or float.
union TrickMetricValue
{
    int intValue;
    float floatValue;
};

/// Value of a pattern item: the trick index of an exact-trick item or the type of a trick-type item.
union TrickPatternItemValue
{
    int mTrickIndex;
    ETrickType mTrickType;

    // 0x827ED5D0
    TrickPatternItemValue(ETrickType trickType)
        : mTrickIndex(trickType)
    {
    }

    // 0x82F7FB90
    TrickPatternItemValue(int trickIndex)
        : mTrickIndex(trickIndex)
    {
    }

    TrickPatternItemValue();
};

/// One item of a trick pattern: how it matches (exact trick or trick type) and what it matches.
class TrickPatternItem
{
    ETrickPatterMatchType mMatchType;
    TrickPatternItemValue mValue;

public:
    TrickPatternItem();

    ~TrickPatternItem();

    bool MatchesTrick(const Scorable &scorable) const;

    bool MatchesTrick(const TrickEntry *trick) const;

    bool MatchesTrick(ETrickType trickType, int trickIndex, bool allowTrickSubstitution) const;

    bool CanSubstituteTrick(int trickIndex) const;

    ETrickType GetTrickTypeRegardlessOfMatchType() const;

    void GetString(char *outText, unsigned int outTextLength) const;

    // 0x827ED5E0
    void SetTrickPatternMatchType(ETrickPatterMatchType type)
    {
#line 90
        XCORE_ASSERT((type >= eTrickPatterMatchTypeInvalid) && (type < eTrickPatterMatchTypeMax));
        mMatchType = type;
    }

    // 0x827ED670
    void SetTrickPatternItemValue(TrickPatternItemValue value)
    {
        mValue = value;
    }

    // 0x827ED680
    ETrickType GetTrickType() const
    {
#line 117
        XCORE_ASSERT(mMatchType == eTrickPatterMatchTypeTrickType);
        return mValue.mTrickType;
    }

    // 0x827ED6F0
    int GetTrickIndex() const
    {
#line 123
        XCORE_ASSERT(mMatchType == eTrickPatterMatchTypeExactTrick);
        return mValue.mTrickIndex;
    }

    // 0x838E92B8
    void SetTrickType(ETrickType tricktype)
    {
#line 111
        XCORE_ASSERT(mMatchType == eTrickPatterMatchTypeTrickType);
        mValue.mTrickIndex = tricktype;
    }

    // 0x838E9318
    void SetTrickIndex(int index)
    {
#line 129
        XCORE_ASSERT(mMatchType == eTrickPatterMatchTypeExactTrick);
        mValue.mTrickIndex = index;
    }

    // 0x827ED660
    ETrickPatterMatchType GetTrickPatternMatchType() const
    {
        return mMatchType;
    }

    // 0x838E9298
    TrickPatternItemValue GetTrickPatternItemValue() const
    {
        return mValue;
    }
};

/// A sequence of up to MAX_TRICKS_IN_TRICK_PATTERN items to land in order.
class TrickPattern
{
    int mLength;
    TrickPatternItem mItems[4];

public:
    TrickPattern(const TrickPattern &rhs);

    TrickPattern();

    ~TrickPattern();

    bool DoesContainTrickType(ETrickType trickType) const;

    // 0x827ED760
    int GetLength() const
    {
        return mLength;
    }

    // 0x827ED770
    const TrickPatternItem &GetItem(int index) const
    {
#line 168
        XCORE_ASSERT((index >= 0) && (index < mLength));
        return mItems[index];
    }

    // 0x827ED800
    void SetLength(int length)
    {
#line 174
        XCORE_ASSERT((length >= 0) && (length <= MAX_TRICKS_IN_TRICK_PATTERN));
        mLength = length;
    }

    // 0x827ED880
    void SetItem(int index, ETrickPatterMatchType type, TrickPatternItemValue value)
    {
#line 180
        XCORE_ASSERT((index >= 0) && (index < mLength));
        mItems[index].SetTrickPatternMatchType(type);
        mItems[index].SetTrickPatternItemValue(value);
    }

    void DebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int &outY, unsigned int patternIndex) const;
};

/// Follows one active trick pattern: which of its items have matched so far, as tricks are added.
class TrickPatternMatcher
{
    static const unsigned int MAX_MATCHES_TRACKED = 3;
    TrickPattern mPattern;
    bool mMatches[3];
    bool mIsActive;

public:
    TrickPatternMatcher(const TrickPattern &trickPattern);

    TrickPatternMatcher();

    ~TrickPatternMatcher();

    void ActivatePattern(const TrickPattern &trickPattern);

    void DeactivatePattern();

    void Reset();

    bool AddTrick(ETrickType trickType, int trickIndex, bool allowTrickSubstitution);

    bool AddTrick(const TrickEntry *trick, bool allowTrickSubstitution);

    void DebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int &outY, unsigned int matcherIndex) const;

private:
    // 0x82F7FBA0
    bool GetMatch(int index) const
    {
#line 221
        XCORE_ASSERT((index>=0) && (index < static_cast<int>(MAX_MATCHES_TRACKED)));
        XCORE_ASSERT(index < (mPattern.GetLength() - 1));
        return mMatches[index];
    }

    // 0x82F7FC40
    void SetMatch(int index, bool value)
    {
#line 228
        XCORE_ASSERT((index>=0) && (index < static_cast<int>(MAX_MATCHES_TRACKED)));
        XCORE_ASSERT(index < (mPattern.GetLength() - 1));
        mMatches[index] = value;
    }
};

/// The trick patterns active at once (up to MAX_TRICK_PATTERNS_ACTIVE), each followed by its own
/// matcher; adding a trick or scorable reports which of them matched.
class TrickPatternMatcherGroup
{
public:
    /// Per active pattern: whether the last trick added matched it.
    struct MatchResults
    {
        bool DidMatch[3];

        MatchResults();

        void Reset();
    };

    static const unsigned int MAX_TRICK_PATTERNS_ACTIVE = 3;
private:
    TrickPatternMatcher mTrickPatternMatchers[3];

public:
    TrickPatternMatcherGroup();

    ~TrickPatternMatcherGroup();

    void ResetAll();

    TrickPatternMatcherGroup::MatchResults AddScorable(EScorableID scorableId, bool allowTrickSubstitution);

    TrickPatternMatcherGroup::MatchResults AddTrick(ETrickType trickType, int trickIndex, bool allowTrickSubstitution);

    void ActivatePattern(unsigned int index, const TrickPattern &trickPattern);

    void DeactivatePattern(unsigned int index);

    void DebugDraw(Sk8::Debug::DebugOverlay &debugOverlay, int x, int &outY) const;
};

/// Powerslide direction of the skater, if powersliding.
enum ePowerslideState
{
    POWERSLIDE_STATE_NOT_POWERSLIDING = 0,
    POWERSLIDE_STATE_FRONTSIDE = 1,
    POWERSLIDE_STATE_BACKSIDE = 2,
    POWERSLIDE_STATE_NUM = 3,
};

/// A trick category's name and its singular and plural HAL (localized text) names.
struct sTrickCategory
{
    const char *mTrickName;
    const char *mTrickTypeHALSingle;
    const char *mTrickTypeHALPlural;
};

ETrickPatterMatchType GetMatchTypeEnum(int intMatchType);

ETrickType GetTypeTrickPatternEnum(const char *TrickName);

TrickPatternItemValue GetTypeTrickPattern(const char *TrickName);

TrickPatternItemValue GetSpecificTrickPattern(const char *TrickName);

TrickPatternItemValue GetTrickPatternItemValue(int intMatchType, const char *TrickName);

} // namespace Score
} // namespace Sk8

#endif // SCORE_TRICKPATTERN_H
