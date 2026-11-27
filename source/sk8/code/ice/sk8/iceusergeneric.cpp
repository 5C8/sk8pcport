// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICEGenericManager: the game's ICE generic manager (scene names for the editor; no camera groups).

#include "iceusergeneric.h"

#include "ICE/runtime/common/icemath.h"

/**
  \brief Sets up the camera groups: the game has none.
*/
// 0x82A6AA88
void User_ICEGenericManager::InitCameraGroups()
{
}

/**
  \brief Name of a scene from its hash: only the debug scene is known.
  \param hash  ICE string hash of the scene name.
  \param name  Receives "Debug" or "Unknown".
*/
// 0x82A6AA90
void User_ICEGenericManager::GetNameOfSceneHash(unsigned int hash, char *name)
{
    if (hash == ICE::StringHash("Debug"))
        ICE::StrCpy(name, "Debug");
    else
        ICE::StrCpy(name, "Unknown");
}
