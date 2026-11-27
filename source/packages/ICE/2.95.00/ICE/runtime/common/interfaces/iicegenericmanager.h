// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE generic manager interface: the game's camera groups of the Generic context and their names.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICEGENERICMANAGER_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICEGENERICMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

/// Game side of the Generic ICE context: creates its camera groups and names the scene hash of each;
/// implemented by the game (User_ICEGenericManager, vtable 0x8220C764).
class ICEGenericManager
{
public:
    static void *operator new(unsigned int, void *);

    // 0x82F63710
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICEGenericManager");
    }

    static void operator delete(void *, void *);

    // 0x82F63720
    static void operator delete(void *mem, unsigned int)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82F57110
    ICEGenericManager()
    {
    }

    // 0x82F57128
    virtual ~ICEGenericManager()
    {
    }

    virtual void InitCameraGroups() = 0;

    virtual void GetNameOfSceneHash(unsigned int, char *) = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICEGENERICMANAGER_H
