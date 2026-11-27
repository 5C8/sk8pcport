// (c) Electronic Arts. All Rights Reserved.

/// \file
/// HUDTweaks: the recognition allowances of the HUD's flip and twist counters, read from the global scoring
/// attributes.

#include "hud_tweakables.h"

#include <math.h>

#include "generated/attribsys/classes/scoring_general.h"
#include "scaffold/util/singletonholder.h"
#include "util/globalattributecollection.h"

namespace Sk8 {
namespace Physics {

typedef SingletonHolder<Sk8::GlobalAttributeCollection, DynamicMemorySingletonTypeTraits<Sk8::GlobalAttributeCollection> > TheGlobalAttributeCollection;

/**
  \brief Reads the board flip, player twist and player flip allowances from the global scoring attributes.
*/
// 0x82D5F0C8
#line 20
HUDTweaks::HUDTweaks()
    : mPlayerTwistFudge(0), mPlayerFlipFudge(0), mBoardFlipFudge(0)
{
    mBoardFlipFudge = TheGlobalAttributeCollection::Get().scoring_general_default->BoardFlipRecognitionAllowance();
    mPlayerTwistFudge = TheGlobalAttributeCollection::Get().scoring_general_default->PlayerTwistRecognitionAllowance();
    mPlayerFlipFudge = TheGlobalAttributeCollection::Get().scoring_general_default->PlayerFlipRecognitionAllowance();
}

/**
  \brief Reads the allowances again (after the attributes changed).
*/
// 0x82D5F1F0
#line 31
void HUDTweaks::RefreshTweaks()
{
    mBoardFlipFudge = TheGlobalAttributeCollection::Get().scoring_general_default->BoardFlipRecognitionAllowance();
    mPlayerTwistFudge = TheGlobalAttributeCollection::Get().scoring_general_default->PlayerTwistRecognitionAllowance();
    mPlayerFlipFudge = TheGlobalAttributeCollection::Get().scoring_general_default->PlayerFlipRecognitionAllowance();
}

/**
  \brief Counts the whole rotations in an angle: a partial rotation counts when it is within fudge of a whole one.
  \param rotation  The rotation angle; its sign is kept.
  \param through   The angle of one rotation.
  \param fudge     How far short of a whole rotation still counts as one (one of the allowances).
  \return          The number of rotations, negative for a negative rotation.
*/
// 0x82D56520
#line 44
int HUDTweaks::NumberOfRotations(float rotation, int through, int fudge)
{
    const int magnitude = (int)fabsf(rotation);
    int rotations = magnitude / through;

    if (magnitude % through > through - fudge)
    {
        ++rotations;
    }
    if (rotation < 0.0f)
    {
        rotations = -rotations;
    }
    return rotations;
}

} // namespace Physics
} // namespace Sk8
