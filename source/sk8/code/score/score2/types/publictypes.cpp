// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Score public types of score2: the static table of every scorable (ids, category, trick type,
/// name), the queries on it, and the hash map from animation names to scorable ids.

#include "publictypes.h"

#include "score/trickpattern.h"

/*
    Every scorable, in id order: SCORABLE(id, consumed id, base id, category, trick type), each
    written without its enum prefix (eScorableID_, eScorableIDCategory_, eTrickType). The consumed id
    is the trick this one replaces when it is reached from it (kickflip2 consumes kickflip), the base
    id the family it belongs to (kickflip for kickflip2..4, ollie for the late flips). gScorableInfo
    and AnimScorableIDInitializer are both built from this list.

    The list and the table are not where the binary's line records put the original code (the
    functions below start at line 14): the #line after them restores those lines, which the
    asserts report.
*/
#define SCORABLE_INFO_LIST(SCORABLE) \
    SCORABLE(fspowerslide, INVALID, INVALID, GROUND, Slide)           \
    SCORABLE(bspowerslide, INVALID, INVALID, GROUND, Slide)           \
    SCORABLE(nosemanual, INVALID, INVALID, GROUND, Manual)            \
    SCORABLE(tailmanual, INVALID, INVALID, GROUND, Manual)            \
    SCORABLE(fsrevert, INVALID, INVALID, GROUND, Revert)              \
    SCORABLE(bsrevert, INVALID, INVALID, GROUND, Revert)              \
    SCORABLE(bs_5_o, INVALID, INVALID, GRINDS, Grind)                 \
    SCORABLE(bs_50_50, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(bs_blunt, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(bs_board, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(bs_crook, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(bs_feeble, INVALID, INVALID, GRINDS, Grind)              \
    SCORABLE(bs_lip, INVALID, INVALID, GRINDS, Grind)                 \
    SCORABLE(bs_noseblunt, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(bs_nosegrind, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(bs_noseslide, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(bs_overcrook, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(bs_overwilly, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(bs_salad, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(bs_smith, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(bs_tailslide, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(bs_willy, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(fs_5_o, INVALID, INVALID, GRINDS, Grind)                 \
    SCORABLE(fs_50_50, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(fs_blunt, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(fs_board, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(fs_crook, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(fs_feeble, INVALID, INVALID, GRINDS, Grind)              \
    SCORABLE(fs_lip, INVALID, INVALID, GRINDS, Grind)                 \
    SCORABLE(fs_noseblunt, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(fs_nosegrind, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(fs_noseslide, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(fs_overcrook, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(fs_overwilly, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(fs_salad, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(fs_smith, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(fs_tailslide, INVALID, INVALID, GRINDS, Grind)           \
    SCORABLE(fs_willy, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(grind5_o, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(grind5050, INVALID, INVALID, GRINDS, Grind)              \
    SCORABLE(grindcrooks, INVALID, INVALID, GRINDS, Grind)            \
    SCORABLE(grindfeeble, INVALID, INVALID, GRINDS, Grind)            \
    SCORABLE(grindnose, INVALID, INVALID, GRINDS, Grind)              \
    SCORABLE(grindovercrooks, INVALID, INVALID, GRINDS, Grind)        \
    SCORABLE(grindoverwilly, INVALID, INVALID, GRINDS, Grind)         \
    SCORABLE(grindsalad, INVALID, INVALID, GRINDS, Grind)             \
    SCORABLE(grindsmith, INVALID, INVALID, GRINDS, Grind)             \
    SCORABLE(grindwilly, INVALID, INVALID, GRINDS, Grind)             \
    SCORABLE(slideblunt, INVALID, INVALID, GRINDS, Grind)             \
    SCORABLE(slideboard, INVALID, INVALID, GRINDS, Grind)             \
    SCORABLE(slidelip, INVALID, INVALID, GRINDS, Grind)               \
    SCORABLE(slidenblunt, INVALID, INVALID, GRINDS, Grind)            \
    SCORABLE(slidenose, INVALID, INVALID, GRINDS, Grind)              \
    SCORABLE(slidetail, INVALID, INVALID, GRINDS, Grind)              \
    SCORABLE(bsgrab, INVALID, INVALID, GRABS, Grab)                   \
    SCORABLE(bsgrab_down, INVALID, INVALID, GRABS, Grab)              \
    SCORABLE(bsgrab_left, INVALID, INVALID, GRABS, Grab)              \
    SCORABLE(bsgrab_right, INVALID, INVALID, GRABS, Grab)             \
    SCORABLE(bsgrab_up, INVALID, INVALID, GRABS, Grab)                \
    SCORABLE(christ_air, INVALID, INVALID, GRABS, Grab)               \
    SCORABLE(coffin, INVALID, INVALID, GRABS, Grab)                   \
    SCORABLE(dblgrab, INVALID, INVALID, GRABS, Grab)                  \
    SCORABLE(fsgrab, INVALID, INVALID, GRABS, Grab)                   \
    SCORABLE(fsgrab_down, INVALID, INVALID, GRABS, Grab)              \
    SCORABLE(fsgrab_left, INVALID, INVALID, GRABS, Grab)              \
    SCORABLE(fsgrab_right, INVALID, INVALID, GRABS, Grab)             \
    SCORABLE(fsgrab_up, INVALID, INVALID, GRABS, Grab)                \
    SCORABLE(gnd_bsgrab, INVALID, INVALID, GRABS, Grab)               \
    SCORABLE(gnd_dblgrab, INVALID, INVALID, GRABS, Grab)              \
    SCORABLE(gnd_fsgrab, INVALID, INVALID, GRABS, Grab)               \
    SCORABLE(mutegrab, INVALID, INVALID, GRABS, Grab)                 \
    SCORABLE(mutegrab_down, INVALID, INVALID, GRABS, Grab)            \
    SCORABLE(mutegrab_left, INVALID, INVALID, GRABS, Grab)            \
    SCORABLE(mutegrab_up, INVALID, INVALID, GRABS, Grab)              \
    SCORABLE(nosegrab, INVALID, INVALID, GRABS, Grab)                 \
    SCORABLE(nosegrab_left, INVALID, INVALID, GRABS, Grab)            \
    SCORABLE(nosegrab_right, INVALID, INVALID, GRABS, Grab)           \
    SCORABLE(rocketair, INVALID, INVALID, GRABS, Grab)                \
    SCORABLE(stalegrab, INVALID, INVALID, GRABS, Grab)                \
    SCORABLE(stalegrab_down, INVALID, INVALID, GRABS, Grab)           \
    SCORABLE(stalegrab_left, INVALID, INVALID, GRABS, Grab)           \
    SCORABLE(stalegrab_up, INVALID, INVALID, GRABS, Grab)             \
    SCORABLE(tailgrab, INVALID, INVALID, GRABS, Grab)                 \
    SCORABLE(tailgrab_left, INVALID, INVALID, GRABS, Grab)            \
    SCORABLE(tailgrab_right, INVALID, INVALID, GRABS, Grab)           \
    SCORABLE(360flip, INVALID, INVALID, FLIPS, Flip)                  \
    SCORABLE(360hardflip, INVALID, INVALID, FLIPS, Flip)              \
    SCORABLE(360inwardheelflip, INVALID, INVALID, FLIPS, Flip)        \
    SCORABLE(360popshuvit, INVALID, INVALID, FLIPS, Flip)             \
    SCORABLE(fs360popshuvit, INVALID, INVALID, FLIPS, Flip)           \
    SCORABLE(fspopshuvit, INVALID, INVALID, FLIPS, Flip)              \
    SCORABLE(hardflip, INVALID, INVALID, FLIPS, Flip)                 \
    SCORABLE(heelflip, INVALID, INVALID, FLIPS, Flip)                 \
    SCORABLE(heelflip2, heelflip, heelflip, FLIPS, Flip)              \
    SCORABLE(heelflip3, heelflip2, heelflip, FLIPS, Flip)             \
    SCORABLE(inwardheelflip, INVALID, INVALID, FLIPS, Flip)           \
    SCORABLE(kickflip, INVALID, INVALID, FLIPS, Flip)                 \
    SCORABLE(kickflip2, kickflip, kickflip, FLIPS, Flip)              \
    SCORABLE(kickflip3, kickflip2, kickflip, FLIPS, Flip)             \
    SCORABLE(laserflip, INVALID, INVALID, FLIPS, Flip)                \
    SCORABLE(latebackfootheelflip, INVALID, ollie, FLIPS, Flip)       \
    SCORABLE(latebackfootkickflip, INVALID, ollie, FLIPS, Flip)       \
    SCORABLE(latebsshuv, INVALID, ollie, FLIPS, Flip)                 \
    SCORABLE(latefsshuv, INVALID, ollie, FLIPS, Flip)                 \
    SCORABLE(lateheelflip, INVALID, ollie, FLIPS, Flip)               \
    SCORABLE(latekickflip, INVALID, ollie, FLIPS, Flip)               \
    SCORABLE(n_360flip, INVALID, INVALID, FLIPS, Flip)                \
    SCORABLE(n_360hardflip, INVALID, INVALID, FLIPS, Flip)            \
    SCORABLE(n_360inwardheelflip, INVALID, INVALID, FLIPS, Flip)      \
    SCORABLE(n_360popshuvit, INVALID, INVALID, FLIPS, Flip)           \
    SCORABLE(n_fs360popshuvit, INVALID, INVALID, FLIPS, Flip)         \
    SCORABLE(n_fspopshuvit, INVALID, INVALID, FLIPS, Flip)            \
    SCORABLE(n_hardflip, INVALID, INVALID, FLIPS, Flip)               \
    SCORABLE(n_heelflip, INVALID, INVALID, FLIPS, Flip)               \
    SCORABLE(n_heelflip2, n_heelflip, n_heelflip, FLIPS, Flip)        \
    SCORABLE(n_heelflip3, n_heelflip2, n_heelflip, FLIPS, Flip)       \
    SCORABLE(n_inwardheelflip, INVALID, INVALID, FLIPS, Flip)         \
    SCORABLE(n_kickflip, INVALID, INVALID, FLIPS, Flip)               \
    SCORABLE(n_kickflip2, n_kickflip, n_kickflip, FLIPS, Flip)        \
    SCORABLE(n_kickflip3, n_kickflip2, n_kickflip, FLIPS, Flip)       \
    SCORABLE(n_laserflip, INVALID, INVALID, FLIPS, Flip)              \
    SCORABLE(n_popshuvit, INVALID, INVALID, FLIPS, Flip)              \
    SCORABLE(n_varialheelflip, INVALID, INVALID, FLIPS, Flip)         \
    SCORABLE(n_varialkickflip, INVALID, INVALID, FLIPS, Flip)         \
    SCORABLE(popshuvit, INVALID, INVALID, FLIPS, Flip)                \
    SCORABLE(varialheelflip, INVALID, INVALID, FLIPS, Flip)           \
    SCORABLE(varialkickflip, INVALID, INVALID, FLIPS, Flip)           \
    SCORABLE(nollie, INVALID, INVALID, AIR, Air)                      \
    SCORABLE(ollie, INVALID, INVALID, AIR, Air)                       \
    SCORABLE(air_horizontal_distance, INVALID, INVALID, METRIC, None) \
    SCORABLE(air_height_to_peak, INVALID, INVALID, METRIC, None)      \
    SCORABLE(air_total_height_gain, INVALID, INVALID, METRIC, None)   \
    SCORABLE(air_player_spin, INVALID, INVALID, METRIC, None)         \
    SCORABLE(air_player_flip, INVALID, INVALID, METRIC, None)         \
    SCORABLE(heelflip4, heelflip3, heelflip, FLIPS, Flip)             \
    SCORABLE(kickflip4, kickflip3, kickflip, FLIPS, Flip)             \
    SCORABLE(n_heelflip4, n_heelflip3, n_heelflip, FLIPS, Flip)       \
    SCORABLE(n_kickflip4, n_kickflip3, n_kickflip, FLIPS, Flip)       \
    SCORABLE(nofoot_air, INVALID, INVALID, GRABS, Grab)

/// One gScorableInfo row (the name is the id's enumerator without its prefix).
#define SCORABLE_INFO_ROW(id, consumed, base, category, trickType) \
    { Sk8::Score::eScorableID_##id, Sk8::Score::eScorableID_##consumed, Sk8::Score::eScorableID_##base, \
      Sk8::Score::eScorableIDCategory_##category, Sk8::Score::eTrickType##trickType, #id },

/// The scorable table, indexed by EScorableID.
static const Sk8::Score::ScorableInfo gScorableInfo[139] = {
    SCORABLE_INFO_LIST(SCORABLE_INFO_ROW)
};

#undef SCORABLE_INFO_ROW

#line 9
namespace eastl {

/// Hash of an animation name: the sum of its words.
// 0x82F94F88
size_t hash<Util::FastString<36> >::operator()(const Util::FastString<36> &name) const
{
    return name.GetHash();
}

} // namespace eastl

namespace Sk8 {
namespace Score {

/*
    Queries on gScorableInfo. Every scorable id from 0 to eScorableID_nofoot_air has a row; the
    queries that take any id (IsScorableIDATrick, IsScorableIDAMetric, GetScorableIDString) check
    it first, the others assert it.

    IsValidScorableID is defined at the end of the file, but the compiler inlines it into every
    function here (/Ox), as LTCG does in the other score2 units. The asserts keep the expression
    text the binary has.
*/


/**
  \brief The category of scorable s (ground, grind, grab, flip, air or metric).
  \param s  A valid scorable id.
  \return   Its category.
*/
// 0x82F8D260
EScorableIDCategory GetScorableIDCategory(EScorableID s)
{
    XCORE_ASSERT(IsValidScorableID( s ));
    return gScorableInfo[s].mCategory;
}
/// The trick type of scorable s (a valid id).
// 0x82F8D2F8
ETrickType GetTrickType(EScorableID s)
{
    XCORE_ASSERT(IsValidScorableID( s ));
    return gScorableInfo[s].mTrickType;
}
/// True when s is a valid id of a trick (any category but metric).
// 0x82F8D390
bool IsScorableIDATrick(EScorableID s)
{
    if (IsValidScorableID(s))
    {
        return gScorableInfo[s].mCategory != eScorableIDCategory_METRIC;
    }
    return false;
}

/// True when s is a valid id of a metric (air distance, height, spin, flip).
// 0x82F8D3F8
bool IsScorableIDAMetric(EScorableID s)
{
    if (IsValidScorableID(s))
    {
        return gScorableInfo[s].mCategory == eScorableIDCategory_METRIC;
    }
    return false;
}

/// The name of scorable s (its enumerator without the prefix), or "INVALID" for an id out of range.
// 0x82F8D458
const char *GetScorableIDString(EScorableID s)
{
    if (IsValidScorableID(s))
    {
        return gScorableInfo[s].mName;
    }
    return "INVALID";
}



/// The trick that scorable s (a valid id) consumes, or eScorableID_INVALID.
// 0x82F8D4B0
EScorableID GetScorableIDConsumed(EScorableID s)
{
    XCORE_ASSERT(IsValidScorableID( s ));
    return gScorableInfo[s].mTrickConsumed;
}
/// The base id of scorable s (a valid id): its family's first trick, or s itself when it has none.
// 0x82F8D548
EScorableID GetBaseScorableID(EScorableID s)
{
    XCORE_ASSERT(IsValidScorableID( s ));
    EScorableID baseScorable = gScorableInfo[s].mBaseScorable;

    if (IsValidScorableID(baseScorable))
    {
        return baseScorable;
    }
    return s;
}




/// Scorable id of each animation name (filled by animScorableIDInitializerObject).
eastl::fixed_hash_map<Util::FastString<36>,enum EScorableID,139,140,1,eastl::hash<Util::FastString<36> >,eastl::equal_to<Util::FastString<36> >,0,eastl::allocator> animNameToScorableIDHashtable;

/// Adds the name of scorableID to animNameToScorableIDHashtable.
// 0x82F97E40
static void InsertEASTL(EScorableID scorableID)
{
    const Util::FastString<36> animName(GetScorableIDString(scorableID));
    animNameToScorableIDHashtable.insert(eastl::pair<const Util::FastString<36>, EScorableID>(animName, scorableID));
}

/// Inserts every scorable, in id order.
// 0x82F98908
AnimScorableIDInitializer::AnimScorableIDInitializer()
{
#define INSERT_SCORABLE(id, consumed, base, category, trickType) InsertEASTL(eScorableID_##id);
    SCORABLE_INFO_LIST(INSERT_SCORABLE)
#undef INSERT_SCORABLE
}

/*
    Fills animNameToScorableIDHashtable at static initialization. It is defined after the table
    (this file's initializers run in definition order), so the table is constructed first.
*/


static AnimScorableIDInitializer animScorableIDInitializerObject;

/// The scorable id of an animation name (a scorable's name as GetScorableIDString gives it), or
/// eScorableID_INVALID for a name no scorable has.
// 0x82F978E0
EScorableID AnimNameToScorableID(const Util::FastString<36> &name)
{
    // A const_iterator, as in the binary (the iterator find returns is read through its address).
    eastl::fixed_hash_map<Util::FastString<36>,enum EScorableID,139,140,1,eastl::hash<Util::FastString<36> >,eastl::equal_to<Util::FastString<36> >,0,eastl::allocator>::const_iterator it = animNameToScorableIDHashtable.find(name);

    if (it != animNameToScorableIDHashtable.end())
    {
        return it->second;
    }
    return eScorableID_INVALID;
}

/// True when s is an id of the table (eScorableID_fspowerslide to eScorableID_nofoot_air). The PDB puts
/// this function on line 150; the lines above it do not fit there, and nothing here passes __LINE__.
// 0x82F8AC90
bool IsValidScorableID(EScorableID s)
{
    return s >= eScorableID_fspowerslide && s < eScorableID_NUM;
}

} // namespace Score
} // namespace Sk8
