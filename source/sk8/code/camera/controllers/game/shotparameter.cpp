// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ShotChoiceShotParameter: a shot parameter whose value is another shot, held by name and resolved
/// through the shot database.

#include "shotparameter.h"

#include "shotdatabase.h"
#include "shotdefinition.h"

#include <string.h>

namespace Sk8 {
namespace Camera {

/**
  \brief Resolves the shot name to its definition the first time it is needed.
*/
// 0x8297E510
void ShotChoiceShotParameter::UpdateCachedPointer() const
{
    if (mShotDefinition == NULL && mName[0] != 0)
    {
        mShotDefinition = mShotDatabase->FindShot(mName);
    }
}

/**
  \brief Sets the value to a shot (NULL for none).
  \param shot  The shot.
*/
// 0x8296C818
void ShotChoiceShotParameter::Set(ShotDefinition *shot)
{
    mShotDefinition = shot;
    if (shot != NULL)
    {
        strcpy(mName, shot->GetName());
    }
    else
    {
        mName[0] = 0;
    }
}

/**
  \brief Sets the value to a shot by name; the definition is looked up when next needed.
  \param name  The shot's name.
*/
// 0x8296C8B8
void ShotChoiceShotParameter::Set(const char *name)
{
    strcpy(mName, name);
    mShotDefinition = NULL;
}

} // namespace Camera
} // namespace Sk8
