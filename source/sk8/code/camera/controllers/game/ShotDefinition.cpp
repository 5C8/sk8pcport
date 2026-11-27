// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ShotDefinition: a named camera shot (its parameter collection) from the shot database.

#include "shotdefinition.h"

#include "shotdatabase.h"

#include <string.h>

namespace Sk8 {
namespace Camera {

/**
  \brief An unnamed shot with default parameters.
  \param shotDatabase     The database the shot belongs to.
  \param isSnapshotProxy  Whether the shot stands in for a snapshot of another.
*/
// 0x829A5308
#line 10
ShotDefinition::ShotDefinition(ShotDatabase *shotDatabase, bool isSnapshotProxy)
    : ShotParameterCollection(shotDatabase), mIsSnapshotProxy(isSnapshotProxy)
{
    mName[0] = 0;
}

/**
  \brief Renames the shot.
  \param name  The new name, shorter than ShotParameter::mMaxNameLength.
*/
// 0x8296A610
#line 16
void ShotDefinition::SetName(const char *name)
{
    XCORE_ASSERT(strlen( name ) < (unsigned int) ShotParameter::mMaxNameLength);
    strcpy(mName, name);
}

/**
  \brief Whether this shot is the given shot or blends it, directly or through its blend shots.
  \param shot  The shot to look for.
  \return      True when this shot depends on it.
*/
// 0x8299CE68
#line 22
bool ShotDefinition::GetDependsOn(ShotDefinition *shot)
{
    if (shot == this)
    {
        return true;
    }

    bool dependsOn = false;
    if (GetType() == ST_BLENDED)
    {
        for (int i = 0; i < 5; ++i)
        {
            ShotDefinition *blendShot = GetShotChoiceParameterValue(static_cast<ShotParameterID>(BlendShot1 + i));
            if (blendShot != NULL)
            {
                dependsOn |= blendShot->GetDependsOn(shot);
            }
        }
    }

    return dependsOn;
}

} // namespace Camera
} // namespace Sk8
