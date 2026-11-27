// (c) Electronic Arts. All Rights Reserved.

/// \file
/// SplashMan: the splash screen (legal and loading texture) shown while the game starts and loads.

#ifndef MAIN_SPLASHMAN_H
#define MAIN_SPLASHMAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "assman/assetid.h"

namespace renderengine {

class Texture;

} // namespace renderengine

namespace Sk8 {

/// Loads the splash texture pack (mSplashTexPackID) and fades the splash and legal screens in and
/// out (mAlpha, mAlphaDir, mLegalAlpha) while enabled; ShowLoad switches it to the loading screen.
class SplashMan
{
    bool mbLoaded;
    bool mbLoadPending;
    bool mbUnloadPending;
    assman::cAssetID mSplashTexPackID;
    renderengine::Texture *mSplashTexture;
    bool mbShowLoad;
    bool mbEnabled;
    float mAlpha;
    float mAlphaDir;
    float mLegalAlpha;

public:
    SplashMan();

    ~SplashMan();

    void Load();

    void Unload();

    // 0x82BE9FE8
    bool IsLoaded()
    {
        return mbLoaded;
    }

    bool IsLoading();

    bool IsUnloading();

    void Enable(bool enable);

    void Update();

    void Render();

    // 0x82BE9FF8
    void ShowLoad()
    {
        mbShowLoad = true;
    }
};

} // namespace Sk8

#endif // MAIN_SPLASHMAN_H
