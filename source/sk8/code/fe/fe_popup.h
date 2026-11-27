// (c) Electronic Arts. All Rights Reserved.
/// \file
/// The description of a front-end popup message box (text, options, callbacks, timeout).

#ifndef FE_FE_POPUP_H
#define FE_FE_POPUP_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fe_thumbnail.h"
#include "fe/apt/aptvariableintegration.h"
namespace Sk8 {
namespace FE {

/// Popup limits (S_CONSTANT records of the PDB): option buttons, and the buffer sizes of the title/option and
/// description strings.
const unsigned char FE_POPUP_BUTTONS = 7;
const unsigned int POPUP_STRING_LENGTH = 128;
const unsigned int POPUP_STRING_BODY_LENGTH = 256;

/// A popup message box to open (FrontEndManager::OpenPopup, StateManagerBackEnd::OpenPopup): title,
/// description, up to 7 option labels, the callbacks for a selection, each update and the timeout,
/// the timeout in milliseconds, an id and user data passed back to the callbacks, the style, the
/// default selection and whether the player can cancel it.
struct sPopupInfo
{
private:
    char mTitle[128];
    char mDescription[256];
    int mNumOptions;
    char mOptions[7][128];
    void (*mPopupSelectCallback)(int, int, void *);
    void (*mPopupUpdateCallback)(int, int, void *);
    void (*mPopupTimeoutCallback)(int, int, void *);
    unsigned int mTimeoutMs;
    int mId;
    void *mUserData;
    eSk8FEPopupStyle mStyle;
    int mDefaultSelection;
    bool mIsCancellable;

public:
    sPopupInfo();

    void SetStyle(eSk8FEPopupStyle style);

    eSk8FEPopupStyle GetStyle();

    void SetIsCancellable(bool isCancellable);

    bool GetIsCancellable();

    void SetTitle(const char *pTitle);

    const char *GetTitle();

    void SetDescription(const char *pDescription);

    const char *GetDescription();

    void SetNumOptions(int numOptions);

    int GetNumOptions();

    void SetOption(int index, const char *pOption);

    const char *GetOption(int index);

    // 0x82C1A968
    void SetUserData(void *data)
    {
        mUserData = data;
    }

    // 0x838ED030
    void *GetUserData() const
    {
        return mUserData;
    }

    void SetSelectCallBack(void (*cb)(int, int, void *));

    void SetUpdateCallBack(void (*cb)(int, int, void *));

    void SetTimeoutCallBack(void (*cb)(int, int, void *));

    // 0x83836A20
    void SetDefaultSelection(int selection)
    {
        mDefaultSelection = selection;
    }

    // 0x838ED050
    int GetDefaultSelection()
    {
        return mDefaultSelection;
    }

    void (*GetSelectCallBack())(int, int, void *);

    void (*GetUpdateCallBack())(int, int, void *);

    void (*GetTimeoutCallBack())(int, int, void *);

    // 0x83836A38
    void SetTimeoutMs(unsigned int timeout)
    {
        mTimeoutMs = timeout;
    }

    // 0x838ED040
    unsigned int GetTimeoutMs() const
    {
        return mTimeoutMs;
    }

    void SetId(int id);

    int GetId();
};

} // namespace FE
} // namespace Sk8

#endif // FE_FE_POPUP_H
