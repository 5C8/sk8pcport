// (c) Electronic Arts. All Rights Reserved.

/// \file
/// sScreenCallBack, the callbacks the front end registers for a screen.

#ifndef FE_FE_SCREENS_H
#define FE_FE_SCREENS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Sk8 {
namespace FE {

/// Callbacks of a front-end screen: where its id is kept, the object passed to the callbacks, and the
/// loaded, intro and outro callbacks (each called with the screen id and that object).
struct sScreenCallBack
{
private:
    int *mScreenId;
    void *mpObject;
    void (*mLoadedCallBack)(int, void *);
    void (*mIntroCallBack)(int, void *);
    void (*mOutroCallBack)(int, void *);

public:
    sScreenCallBack();

    void SetIdReference(int *id);

    int *GetIdReference();

    void SetCallBackObject(void *object);

    void *GetCallBackObject() const;

    void SetLoadedCallBack(void (*cb)(int, void *));

    void (*GetLoadedCallBack() const)(int, void *);

    void SetIntroCallBack(void (*cb)(int, void *));

    void (*GetIntroCallBack() const)(int, void *);

    void SetOutroCallBack(void (*cb)(int, void *));

    void (*GetOutroCallBack() const)(int, void *);
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_SCREENS_H
