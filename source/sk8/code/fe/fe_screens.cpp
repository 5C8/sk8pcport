// (c) Electronic Arts. All Rights Reserved.
/// \file
/// sScreenCallBack: the setters and getters of a front-end screen's callbacks.

#include "fe_screens.h"

#include <stddef.h>

namespace Sk8 {
namespace FE {

/// No id reference, callback object or callbacks.
// 0x83809D88
sScreenCallBack::sScreenCallBack()
{
    mScreenId = NULL;
    mpObject = NULL;
    mLoadedCallBack = NULL;
    mIntroCallBack = NULL;
    mOutroCallBack = NULL;
}

// 0x83809DD0
void sScreenCallBack::SetIdReference(int *id)
{
    mScreenId = id;
}

// 0x83809DE8
int *sScreenCallBack::GetIdReference()
{
    return mScreenId;
}

// 0x83809DF8
void sScreenCallBack::SetCallBackObject(void *object)
{
    mpObject = object;
}

// 0x83809E10
void *sScreenCallBack::GetCallBackObject() const
{
    return mpObject;
}

// 0x83809E20
void sScreenCallBack::SetLoadedCallBack(void (*cb)(int, void *))
{
    mLoadedCallBack = cb;
}

// 0x83809E38
void (*sScreenCallBack::GetLoadedCallBack() const)(int, void *)
{
    return mLoadedCallBack;
}

// 0x83809E48
void sScreenCallBack::SetIntroCallBack(void (*cb)(int, void *))
{
    mIntroCallBack = cb;
}

// 0x83809E60
void (*sScreenCallBack::GetIntroCallBack() const)(int, void *)
{
    return mIntroCallBack;
}

// 0x83809E70
void sScreenCallBack::SetOutroCallBack(void (*cb)(int, void *))
{
    mOutroCallBack = cb;
}

// 0x83809E88
void (*sScreenCallBack::GetOutroCallBack() const)(int, void *)
{
    return mOutroCallBack;
}

} // namespace FE
} // namespace Sk8
