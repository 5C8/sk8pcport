// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Juice::SkateFEManager::JuiceSkateFEManager, the front-end state shared with the Juice tool.

#ifndef JUICE_JUICESKATEFEMANAGER_H
#define JUICE_JUICESKATEFEMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xfixed_string.h"
#include "juice/juicedata.h"
namespace Juice {
namespace SkateFEManager {

/// Singleton holding front-end state for the Juice tool: the FE command translators record the
/// current menu and screen, Juice reads them back and sets the unlock-all and create-a-skater
/// asset info switches and the model and material IDs the CaC screens show.
class JuiceSkateFEManager
{
    bool mJuicePopUp;
    bool mJuiceUnlockAll;
    bool mJuiceCaCAssetInfo;
    int mJuiceMenuIndex;
    char mJuiceMenuName[128];
    char mJuiceScreenName[128];
    xcore::xfixed_string<char,64,9,1,0> mModelID;
    xcore::xfixed_string<char,100,9,1,0> mMaterialID;

public:
    // 0x82C0A8E8
    JuiceSkateFEManager()
        : mJuiceUnlockAll(false)
    {
    }

    ~JuiceSkateFEManager();

    // 0x838ECE80
    void SetIsPopUpOpen(bool isOpen)
    {
        mJuicePopUp = isOpen;
    }

    // 0x83834950
    void SetMenuIndex(int index)
    {
        mJuiceMenuIndex = index;
    }

    // 0x83834968
    void SetMenuName(const char *menuName)
    {
        strncpy(mJuiceMenuName, menuName, sizeof(mJuiceMenuName));
    }

    // 0x838365B8
    void SetScreenName(const char *screenName)
    {
        strncpy(mJuiceScreenName, screenName, sizeof(mJuiceScreenName));
    }

    // 0x83836AA0
    void SetModelID(const char *modelID)
    {
        mModelID = modelID;
    }

    // 0x83836AE8
    void SetMaterialID(const char *materialID)
    {
        mMaterialID = materialID;
    }

    // 0x82A989F8
    void EnableUnlockAll(bool unlock)
    {
        mJuiceUnlockAll = unlock;
    }

    // 0x82A98A08
    void EnableCaCAssetInfo(bool enabled)
    {
        mJuiceCaCAssetInfo = enabled;
    }

    // 0x82A98A18
    const bool GetIsPopUpOpen()
    {
        return mJuicePopUp;
    }

    // 0x829E7D28
    const bool GetUnlockAll()
    {
        return mJuiceUnlockAll;
    }

    // 0x838392D0
    const bool GetCaCAssetInfo()
    {
        return mJuiceCaCAssetInfo;
    }

    // 0x82A98A28
    const int GetMenuIndex()
    {
        return mJuiceMenuIndex;
    }

    // 0x82A98A38
    const char *GetMenuName()
    {
        return mJuiceMenuName;
    }

    // 0x82A98A48
    const char *GetScreenName()
    {
        return mJuiceScreenName;
    }

    // 0x82AC0610
    xcore::xfixed_string<char,64,9,1,0> GetModelID()
    {
        return mModelID;
    }

    // 0x82AC0698
    xcore::xfixed_string<char,100,9,1,0> GetMaterialID()
    {
        return mMaterialID;
    }
};

} // namespace SkateFEManager
} // namespace Juice

#endif // JUICE_JUICESKATEFEMANAGER_H
