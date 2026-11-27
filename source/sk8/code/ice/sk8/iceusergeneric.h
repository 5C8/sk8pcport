// (c) Electronic Arts. All Rights Reserved.

/// \file
/// User_ICEGenericManager: the game's ICE generic manager.

#ifndef ICE_SK8_ICEUSERGENERIC_H
#define ICE_SK8_ICEUSERGENERIC_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/interfaces/iicegenericmanager.h"
#include "ice/sk8/iceusercamera.h"
/// The game's implementation of the ICE generic manager: no camera groups; GetNameOfSceneHash knows only "Debug".
class User_ICEGenericManager : public ICEGenericManager
{
public:
    User_ICEGenericManager()
    {
    }

    virtual ~User_ICEGenericManager()
    {
    }

    virtual void InitCameraGroups();

    virtual void GetNameOfSceneHash(unsigned int hash, char *name);
};

#endif // ICE_SK8_ICEUSERGENERIC_H
