// (c) Electronic Arts. All Rights Reserved.
/// \file
/// sPopupInfo: the setters and getters of a front-end popup message box description.

#include "fe_popup.h"

#include "rw/core/stdc/string.h"
#include "xcore/impl/assert.h"

#include <string.h>

namespace Sk8 {
namespace FE {

/// Placeholder texts, no options or callbacks, no timeout, id -1, the default style, not cancellable.
// 0x83809E98
sPopupInfo::sPopupInfo()
{
    SetTitle("#TODO");
    SetDescription("#DESCRIPTION");
    SetNumOptions(0);
    SetSelectCallBack(NULL);
    SetUpdateCallBack(NULL);
    SetTimeoutCallBack(NULL);
    SetId(-1);
    SetTimeoutMs(0);
    SetUserData(NULL);
    SetStyle(eSk8FEPopupStyle_Default);
    SetDefaultSelection(0);
    SetIsCancellable(false);
}

// 0x83809F58
void sPopupInfo::SetStyle(eSk8FEPopupStyle style)
{
    mStyle = style;
}

// 0x83809F70
eSk8FEPopupStyle sPopupInfo::GetStyle()
{
    return mStyle;
}

// 0x83809F80
void sPopupInfo::SetIsCancellable(bool isCancellable)
{
    mIsCancellable = isCancellable;
}

// 0x83809F98
bool sPopupInfo::GetIsCancellable()
{
    return mIsCancellable;
}

// 0x83809FA8
void sPopupInfo::SetId(int id)
{
    mId = id;
}

// 0x83809FC0
int sPopupInfo::GetId()
{
    return mId;
}

// 0x83809FD0
void sPopupInfo::SetTitle(const char *pTitle)
{
    XCORE_ASSERT(pTitle);
    XCORE_ASSERT(strlen(pTitle)<POPUP_STRING_LENGTH);
    rw::core::stdc::Snprintf(mTitle, POPUP_STRING_LENGTH, "%s", pTitle);
}

// 0x8380A060
const char *sPopupInfo::GetTitle()
{
    return mTitle;
}

// 0x8380A070
void sPopupInfo::SetDescription(const char *pDescription)
{
    XCORE_ASSERT(pDescription);
    XCORE_ASSERT(strlen(pDescription)<POPUP_STRING_BODY_LENGTH);
    rw::core::stdc::Snprintf(mDescription, POPUP_STRING_BODY_LENGTH, "%s", pDescription);
}

// 0x8380A108
const char *sPopupInfo::GetDescription()
{
    return mDescription;
}

// 0x8380A118
void sPopupInfo::SetNumOptions(int numOptions)
{
    XCORE_ASSERT(numOptions>=0 && numOptions<=FE_POPUP_BUTTONS);
    mNumOptions = numOptions;
}

// 0x8380A180
int sPopupInfo::GetNumOptions()
{
    return mNumOptions;
}

// 0x8380A190
void sPopupInfo::SetOption(int index, const char *pOption)
{
    XCORE_ASSERT(strlen(pOption)<POPUP_STRING_LENGTH); // the binary checks neither index nor a NULL pOption here
    rw::core::stdc::Snprintf(mOptions[index], POPUP_STRING_LENGTH, "%s", pOption);
}

// 0x8380A210
const char *sPopupInfo::GetOption(int index)
{
    XCORE_ASSERT(index>=0 && index<FE_POPUP_BUTTONS);
    return mOptions[index];
}

// 0x8380A280
void sPopupInfo::SetSelectCallBack(void (*cb)(int, int, void *))
{
    mPopupSelectCallback = cb;
}

// 0x8380A298
void (*sPopupInfo::GetSelectCallBack())(int, int, void *)
{
    return mPopupSelectCallback;
}

// 0x8380A2A8
void sPopupInfo::SetUpdateCallBack(void (*cb)(int, int, void *))
{
    mPopupUpdateCallback = cb;
}

// 0x8380A2C0
void (*sPopupInfo::GetUpdateCallBack())(int, int, void *)
{
    return mPopupUpdateCallback;
}

// 0x8380A2D0
void sPopupInfo::SetTimeoutCallBack(void (*cb)(int, int, void *))
{
    mPopupTimeoutCallback = cb;
}

// 0x8380A2E8
void (*sPopupInfo::GetTimeoutCallBack())(int, int, void *)
{
    return mPopupTimeoutCallback;
}

} // namespace FE
} // namespace Sk8
