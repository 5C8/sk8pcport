// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ICE scene manager interface: the scenes, avatars and markers of the game that ICE cameras work with.

#ifndef ICE_RUNTIME_COMMON_INTERFACES_IICESCENEMANAGER_H
#define ICE_RUNTIME_COMMON_INTERFACES_IICESCENEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ICE/runtime/common/icelist.h"

namespace ICE {

struct Matrix4;
struct Vector3;

} // namespace ICE

class ICEScene;

/// Scene database ICE queries: the game's scenes (by name hash), their markers, the avatars to frame
/// and the active scene; loads and releases scenes. Implemented by the game (User_ICESceneManager,
/// vtable 0x8220C650; slot order matches).
class ICESceneManager
{
public:
    static void *operator new(unsigned int, void *);

    // 0x82F61D20
    static void *operator new(unsigned int size)
    {
        return Sk8::UserICEAlloc(size, "ICESceneManager");
    }

    static void operator delete(void *, void *);

    // 0x82F61D30
    static void operator delete(void *mem, unsigned int size)
    {
        Sk8::UserICEFree(mem);
    }

    static void *operator new[](unsigned int);

    static void operator delete[](void *, unsigned int);

    // 0x82F55098
    ICESceneManager()
    {
    }

    // 0x82F550B0
    virtual ~ICESceneManager()
    {
    }

    virtual int GetMaxSceneNameLength() = 0;

    virtual int GetAvatarCount() = 0;

    virtual const char *GetAvatarName(int index) = 0;

    virtual ICE::Matrix4 *GetAvatarOrientation(int index, bool lockToRenderCar) = 0;

    virtual ICE::Vector3 *GetAvatarPosition(int index, bool lockToRenderCar) = 0;

    virtual int GetSceneMarkerSlot(unsigned int sceneHash) = 0;

    virtual const char *GetNameOfMarker(int slot) = 0;

    virtual int GetMarkerSlotCount(int slot) = 0;

    virtual unsigned int GetSceneCount() = 0;

    virtual unsigned int GetSceneHash(unsigned int index) = 0;

    virtual void GetNameOfSceneHash(unsigned int sceneHash, char *name) = 0;

    virtual ICEScene *GetActiveScene() = 0;

    virtual bool LoadScene(unsigned int sceneHash, int markerIndex) = 0;

    virtual void ReleaseScene() = 0;

    virtual int GetSceneContext(unsigned int sceneHash) = 0;

    virtual void PeekCameraAnchorMatrix(ICE::Matrix4 *anchorToWorld, unsigned int sceneHash, int index) = 0;
};

#endif // ICE_RUNTIME_COMMON_INTERFACES_IICESCENEMANAGER_H
