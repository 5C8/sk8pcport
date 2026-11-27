// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::Scene::SceneError: the result of a scene operation.

#ifndef SCENE_SCENEERROR_H
#define SCENE_SCENEERROR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/string.h"

namespace Sk8 {
namespace Scene {

/// The result of a scene operation: an error ID (SCENE_ERROR_NONE for success), printable through
/// the error string table.
class SceneError
{
public:
    enum eSceneErrorID
    {
        SCENE_ERROR_NONE = 0,
        SCENE_ERROR_GENERIC = 1,
        SCENE_ERROR_INVALID_ARG = 2,
        SCENE_ERROR_INVALID_HANDLE = 3,
        SCENE_ERROR_INVALID_STATE = 4,
        SCENE_ERROR_FILE_MISSING = 5,
        SCENE_ERROR_FILE_CORRUPT = 6,
        SCENE_ERROR_MAX = 7,
    };

    enum eSceneErrorStringLength
    {
        SCENE_ERROR_STRING_LENGTH = 32,
    };

private:
    int mErrorID;
    static char smErrorStringTable[7][32];

public:
    SceneError(SceneError::eSceneErrorID errorID)
    : mErrorID(errorID)
    {
    }

    ~SceneError()
    {
    }

    // 0x82A69AB0
    bool IsSuccess()
    {
        return mErrorID == SCENE_ERROR_NONE;
    }

    bool IsError();

    void PrintError();

    static void GetErrorString(SceneError::eSceneErrorID, eastl::basic_string<char,eastl::allocator> &);
};

} // namespace Scene
} // namespace Sk8

#endif // SCENE_SCENEERROR_H
