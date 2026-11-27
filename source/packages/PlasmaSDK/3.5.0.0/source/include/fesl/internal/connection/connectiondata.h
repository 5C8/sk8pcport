// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionData: the account and login data a Plasma connection keeps between its states.

#ifndef FESL_INTERNAL_CONNECTION_CONNECTIONDATA_H
#define FESL_INTERNAL_CONNECTION_CONNECTIONDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/connection.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/util.h"

namespace Fesl {

class CreateAccountCountryListImpl;
class CreateAccountSuggestedNameListImpl;
class SubAccountListImpl;

/// What the connection states share (2288 bytes): the country and suggested-name lists and the
/// sub-account list fetched for account creation, the connection parameters, the encrypted login
/// info, the authenticated sub-account name, the LAN name and the Terms of Service text (allocated
/// with AllocateTOSBuffer).
class ConnectionData : public HeapStore
{
    CreateAccountCountryListImpl *mAccountCountryList;
    CreateAccountSuggestedNameListImpl *mAccountSuggestedNameList;
    CreateAccountSuggestedNameListImpl *mSubAccountSuggestedNameList;
    SubAccountListImpl *mSubAccountList;
    ConnectionParameters mConnParams;
    char mEncryptedLoginInfo[1024];
    char mSubAccountName[32];
    char mLANName[128];
    char *mTOSText;

public:
    ConnectionData();

    ~ConnectionData();

    // 0x832A8798
    CreateAccountCountryListImpl *GetCreateAccountCountryList() const
    {
        return mAccountCountryList;
    }

    // 0x832A8C88
    CreateAccountSuggestedNameListImpl *GetCreateAccountSuggestedNameList() const
    {
        return mAccountSuggestedNameList;
    }

    // 0x832A90B0
    CreateAccountSuggestedNameListImpl *GetCreateSubAccountSuggestedNameList() const
    {
        return mSubAccountSuggestedNameList;
    }

    // 0x832A8DD8
    SubAccountListImpl *GetSubAccountList() const
    {
        return mSubAccountList;
    }

    // 0x832A6BA8
    const ConnectionParameters *GetConnectionParameters() const
    {
        return &mConnParams;
    }

    // 0x832A6CC8
    void SetConnectionParameters(const ConnectionParameters *params)
    {
        mConnParams = *params;
    }

    // 0x832A92A0
    const char *GetEncryptedLoginInfo() const
    {
        return mEncryptedLoginInfo;
    }

    void SetEncryptedLoginInfo(const char *info);

    // 0x832A8820
    const char *GetTOSBuffer() const
    {
        return mTOSText != NULL ? mTOSText : "";
    }

    char *AllocateTOSBuffer(int tosSize);

    void FreeTOSBuffer();

    // 0x832A8F18
    void SetAuthenticatedSubAccountName(const char *subacct)
    {
        Utilities::StringCopy(mSubAccountName, sizeof(mSubAccountName), subacct);
    }

    // 0x832A92D0
    const char *GetAuthenticatedSubAccountName() const
    {
        return mSubAccountName;
    }

    // 0x832A6E28
    void SetLANName(const char *name)
    {
        Utilities::StringCopy(mLANName, sizeof(mLANName), name);
    }

    // 0x832A6E90
    const char *GetLANName() const
    {
        return mLANName;
    }

    void Clear();
};

} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_CONNECTIONDATA_H
