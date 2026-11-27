// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionData: the account creation lists, the login data and the Terms of Service text the
/// connection states share.

#include "fesl/internal/allocimpl.h"
#include "fesl/internal/connection/connectiondata.h"
#include "fesl/internal/connection/connectionlists.h"
#include "fesl/feslgeneral.h"

namespace Fesl {

/**
  \brief Creates the four account creation lists; the parameters start with the defaults.
*/
// 0x8329DC40
ConnectionData::ConnectionData() : mConnParams(FeslLocale::ENGLISH_US, ConnectionParameters::REQUIRES_LOGIN, 0, NULL)
{
    // The account creation lists live as long as the connection data.



    mAccountCountryList = new CreateAccountCountryListImpl;
    mAccountSuggestedNameList = new CreateAccountSuggestedNameListImpl;
    mSubAccountSuggestedNameList = new CreateAccountSuggestedNameListImpl;
    mSubAccountList = new SubAccountListImpl;

    mEncryptedLoginInfo[0] = '\0';
    mSubAccountName[0] = '\0';
    mTOSText = NULL;
}
/// Frees the lists and the Terms of Service text.
// 0x8329DDC0
ConnectionData::~ConnectionData()
{
    Clear();

    delete mAccountCountryList;
    delete mAccountSuggestedNameList;
    delete mSubAccountSuggestedNameList;
    delete mSubAccountList;
}
// 0x8329DF38
void ConnectionData::Clear()
{
    mAccountCountryList->Free();
    mAccountSuggestedNameList->Free();
    mSubAccountSuggestedNameList->Free();
    mSubAccountList->Free();

    FreeTOSBuffer();

    mEncryptedLoginInfo[0] = '\0';
    mSubAccountName[0] = '\0';
}
/// Keeps a copy of the encrypted login info (truncated to the buffer).
// 0x8329DFB8
void ConnectionData::SetEncryptedLoginInfo(const char *info)
{
    Utilities::StringCopy(mEncryptedLoginInfo, sizeof(mEncryptedLoginInfo), info);
}
/// Replaces the Terms of Service buffer with one of tosSize bytes (none when not positive); returns it, or NULL.
// 0x8329DFF0
char *ConnectionData::AllocateTOSBuffer(int tosSize)
{
    AllocNamePusher tempMemPusher("ConnectionData::AllocateTOSBuffer");

    FreeTOSBuffer();
    if (tosSize > 0)
    {
        mTOSText = static_cast<char *>(AllocatorImpl::InternalInstance()->Alloc(tosSize, ALLOCATION_TYPE_DEFAULT));
    }

    return mTOSText;
}
// 0x8329E0C8
void ConnectionData::FreeTOSBuffer()
{
    if (mTOSText != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mTOSText, ALLOCATION_TYPE_DEFAULT);
        mTOSText = NULL;
    }
}

} // namespace Fesl
