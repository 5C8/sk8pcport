// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::AccountServiceImpl: the Plasma account service "acct" (login, accounts and sub-accounts, Xbox 360 and
/// PS3 accounts, credit cards, user info lookup, owner search, telemetry token), and the readers of its results.

#include "fesl/accountservice.h"
#include "fesl/debug.h"
#include "fesl/feslgeneral.h"
#include "fesl/owner.h"
#include "fesl/transaction.h"
#include "fesl/transactionkind.h"
#include "fesl/transactor.h"
#include "fesl/internal/accountserviceinternal.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/serviceimpl.h"
#include "fesl/internal/util.h"


#include <exception>
#include <stdio.h>
#include <string.h>
#include <xtl.h>

namespace Fesl {

// LookupUserInfo given more than one kind of user key fails with ERR_INVALID_PARAMS (21, fesl/feslgeneral.h).

/// Default age limits of a country list item without them (guessed names).
enum { kDefaultParentalControlAgeLimit = 18, kDefaultRegistrationAgeLimit = 13 };

/// Size of the owner name buffer GetAtIndex fills (guessed name).
enum { kOwnerNameSize = 32 };

/// Service name of the account service's transactions.
const char *ACCOUNT_SERVICE_NAME = "acct";

/// The transactions of the account service; AccountServiceImpl::Init names them (all but the four XBL
/// lookups, which are never named).


TransactionKind ACCOUNT_TXN_LOGIN;
TransactionKind ACCOUNT_TXN_ADD_ACCOUNT;
TransactionKind ACCOUNT_TXN_ADD_SUB_ACCOUNT;
TransactionKind ACCOUNT_TXN_DISABLE_SUB_ACCOUNT;
TransactionKind ACCOUNT_TXN_SEND_ACCOUNT_NAME;
TransactionKind ACCOUNT_TXN_SEND_PASSWORD;
TransactionKind ACCOUNT_TXN_GET_COUNTRY_LIST;
TransactionKind ACCOUNT_TXN_GET_TERMS_OF_SERVICE;
TransactionKind ACCOUNT_TXN_SUGGEST_SCREEN_NAMES;
TransactionKind ACCOUNT_TXN_SUGGEST_SUB_SCREEN_NAMES;
TransactionKind ACCOUNT_TXN_REGISTER_GAME;
TransactionKind ACCOUNT_TXN_LOGIN_SUB_ACCOUNT;
TransactionKind ACCOUNT_TXN_UPDATE_PASSWORD;
TransactionKind ACCOUNT_TXN_GET_ACCOUNT;
TransactionKind ACCOUNT_TXN_GET_SUB_ACCOUNTS;
TransactionKind ACCOUNT_TXN_UPDATE_ACCOUNT;
TransactionKind ACCOUNT_TXN_GAMESPY_PREAUTH;
TransactionKind ACCOUNT_TXN_XBL360_LOGIN;
TransactionKind ACCOUNT_TXN_XBL360_ADD_ACCOUNT;
TransactionKind ACCOUNT_TXN_XBL360_UPDATE_ACCOUNT;
TransactionKind ACCOUNT_TXN_PS3_LOGIN;
TransactionKind ACCOUNT_TXN_PS3_ADD_ACCOUNT;
TransactionKind ACCOUNT_TXN_EXCEPTION;
TransactionKind ACCOUNT_TXN_GET_CREDIT_CARD_TYPES;
TransactionKind ACCOUNT_TXN_UPDATE_CREDIT_CARD_INFO;
TransactionKind ACCOUNT_TXN_GET_CREDIT_CARD_INFO;
TransactionKind ACCOUNT_TXN_XBL_GET_XUID_BY_GAMERTAG;
TransactionKind ACCOUNT_TXN_XBL_GET_XUID_BY_USER_ID;
TransactionKind ACCOUNT_TXN_XBL_GET_USERNAME_BY_USER_ID;
TransactionKind ACCOUNT_TXN_XBL_GET_USER_ID_BY_XUID;
TransactionKind ACCOUNT_TXN_LOOKUP_USER_INFO;
TransactionKind ACCOUNT_TXN_SEARCH_OWNERS;
TransactionKind ACCOUNT_TXN_GET_TELEMETRY_TOKEN;

/// The account service's transaction kinds, NULL-terminated (GetTransactionKind looks a TXN name up in them).
const TransactionKind *gAccountServiceTxnKinds[30] =
{
    &ACCOUNT_TXN_LOGIN,
    &ACCOUNT_TXN_ADD_ACCOUNT,
    &ACCOUNT_TXN_ADD_SUB_ACCOUNT,
    &ACCOUNT_TXN_DISABLE_SUB_ACCOUNT,
    &ACCOUNT_TXN_SEND_ACCOUNT_NAME,
    &ACCOUNT_TXN_SEND_PASSWORD,
    &ACCOUNT_TXN_GET_COUNTRY_LIST,
    &ACCOUNT_TXN_GET_TERMS_OF_SERVICE,
    &ACCOUNT_TXN_SUGGEST_SCREEN_NAMES,
    &ACCOUNT_TXN_SUGGEST_SUB_SCREEN_NAMES,
    &ACCOUNT_TXN_REGISTER_GAME,
    &ACCOUNT_TXN_LOGIN_SUB_ACCOUNT,
    &ACCOUNT_TXN_UPDATE_PASSWORD,
    &ACCOUNT_TXN_GET_ACCOUNT,
    &ACCOUNT_TXN_GET_SUB_ACCOUNTS,
    &ACCOUNT_TXN_UPDATE_ACCOUNT,
    &ACCOUNT_TXN_GAMESPY_PREAUTH,
    &ACCOUNT_TXN_XBL360_LOGIN,
    &ACCOUNT_TXN_XBL360_ADD_ACCOUNT,
    &ACCOUNT_TXN_XBL360_UPDATE_ACCOUNT,
    &ACCOUNT_TXN_PS3_LOGIN,
    &ACCOUNT_TXN_PS3_ADD_ACCOUNT,
    &ACCOUNT_TXN_EXCEPTION,
    &ACCOUNT_TXN_GET_CREDIT_CARD_TYPES,
    &ACCOUNT_TXN_UPDATE_CREDIT_CARD_INFO,
    &ACCOUNT_TXN_GET_CREDIT_CARD_INFO,
    &ACCOUNT_TXN_LOOKUP_USER_INFO,
    &ACCOUNT_TXN_SEARCH_OWNERS,
    &ACCOUNT_TXN_GET_TELEMETRY_TOKEN,
    NULL
};


/// Implementation of the Plasma account service: starts the account transactions (login, add and
/// update account, sub-accounts, Xbox 360 and PS3 accounts, credit cards, user info lookup, owner
/// search, telemetry token) on a Transaction.
class AccountServiceImpl : private AccountServiceInternal, private ServiceImpl
{
    friend Service *CreateAccountService(ServiceHubImpl *shi);
    static bool mInitialized;





    /**
      \brief Creates the account service of a service hub and names its transactions (once for all instances).
      \param shi  The service hub.
    */
    // 0x83253858
    AccountServiceImpl(ServiceHubImpl *shi) : ServiceImpl(shi)
    {
        Init();
    }
    // 0x83253A70
    void Init()
    {
        if (!mInitialized)
        {
            ACCOUNT_TXN_LOGIN.Init(ACCOUNT_SERVICE_NAME, "Login");
            ACCOUNT_TXN_ADD_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "AddAccount");
            ACCOUNT_TXN_ADD_SUB_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "AddSubAccount");
            ACCOUNT_TXN_DISABLE_SUB_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "DisableSubAccount");
            ACCOUNT_TXN_SEND_ACCOUNT_NAME.Init(ACCOUNT_SERVICE_NAME, "SendAccountName");
            ACCOUNT_TXN_SEND_PASSWORD.Init(ACCOUNT_SERVICE_NAME, "SendPassword");
            ACCOUNT_TXN_GET_COUNTRY_LIST.Init(ACCOUNT_SERVICE_NAME, "GetCountryList");
            ACCOUNT_TXN_GET_TERMS_OF_SERVICE.Init(ACCOUNT_SERVICE_NAME, "GetTos");
            ACCOUNT_TXN_SUGGEST_SCREEN_NAMES.Init(ACCOUNT_SERVICE_NAME, "SuggestScreenNames");
            ACCOUNT_TXN_SUGGEST_SUB_SCREEN_NAMES.Init(ACCOUNT_SERVICE_NAME, "SuggestSubScreenNames");
            ACCOUNT_TXN_REGISTER_GAME.Init(ACCOUNT_SERVICE_NAME, "RegisterGame");
            ACCOUNT_TXN_LOGIN_SUB_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "LoginSubAccount");
            ACCOUNT_TXN_UPDATE_PASSWORD.Init(ACCOUNT_SERVICE_NAME, "UpdatePassword");
            ACCOUNT_TXN_GET_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "GetAccount");
            ACCOUNT_TXN_GET_SUB_ACCOUNTS.Init(ACCOUNT_SERVICE_NAME, "GetSubAccounts");
            ACCOUNT_TXN_UPDATE_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "UpdateAccount");
            ACCOUNT_TXN_GAMESPY_PREAUTH.Init(ACCOUNT_SERVICE_NAME, "GameSpyPreAuth");
            ACCOUNT_TXN_XBL360_LOGIN.Init(ACCOUNT_SERVICE_NAME, "XBL360Login");
            ACCOUNT_TXN_XBL360_ADD_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "XBL360AddAccount");
            ACCOUNT_TXN_XBL360_UPDATE_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "XBL360UpdateAccount");
            ACCOUNT_TXN_PS3_LOGIN.Init(ACCOUNT_SERVICE_NAME, "PS3Login");
            ACCOUNT_TXN_PS3_ADD_ACCOUNT.Init(ACCOUNT_SERVICE_NAME, "PS3AddAccount");
            ACCOUNT_TXN_EXCEPTION.Init(ACCOUNT_SERVICE_NAME, "TransactionException");
            ACCOUNT_TXN_GET_CREDIT_CARD_TYPES.Init(ACCOUNT_SERVICE_NAME, "GetCreditCardTypes");
            ACCOUNT_TXN_UPDATE_CREDIT_CARD_INFO.Init(ACCOUNT_SERVICE_NAME, "UpdateCreditCardInfo");
            ACCOUNT_TXN_GET_CREDIT_CARD_INFO.Init(ACCOUNT_SERVICE_NAME, "GetCreditCardInfo");
            ACCOUNT_TXN_LOOKUP_USER_INFO.Init(ACCOUNT_SERVICE_NAME, "LookupUserInfo");
            ACCOUNT_TXN_SEARCH_OWNERS.Init(ACCOUNT_SERVICE_NAME, "SearchOwners");
            ACCOUNT_TXN_GET_TELEMETRY_TOKEN.Init(ACCOUNT_SERVICE_NAME, "GetTelemetryToken");
            mInitialized = true;
        }

    }

    // 0x83253FB0
    void InitTxn(Transaction *ft, const char *txnType)
    {
        ft->Clear();
        ft->SetKind('acct');
        ft->AddString("TXN", txnType);
    }

    // 0x83253E58
    virtual void Login(Transaction *ft, const char *name, const char *password, bool returnEncryptedInfo, const char *encryptedInfo)
    {
        InitTxn(ft, ACCOUNT_TXN_LOGIN.GetTransactionName());

        ft->AddBool("returnEncryptedInfo", returnEncryptedInfo);

        if (encryptedInfo != NULL && *encryptedInfo != '\0')
        {
            ft->AddString("encryptedInfo", encryptedInfo);
        }
        else
        {
            ft->AddString("name", name);
            ft->AddString("password", password);
        }

        ft->AddString("macAddr", GetServiceHubImpl()->GetMacAddr());
    }




    // 0x83254038
    virtual void AddAccount(Transaction *ft, const char *name, const char *password, const char *email, int dobDay, int dobMonth, int dobYear, const char *zipCode, const char *isoCountryCode, const char *parentalEmail, bool allowEAEmail, bool allowThirdPartyEmail)
    {
        InitTxn(ft, ACCOUNT_TXN_ADD_ACCOUNT.GetTransactionName());
        ft->AddString("name", name);
        ft->AddString("password", password);
        ft->AddString("email", email);
        ft->AddInt("DOBDay", dobDay);
        ft->AddInt("DOBMonth", dobMonth);
        ft->AddInt("DOBYear", dobYear);
        ft->AddString("zipCode", zipCode);
        ft->AddString("countryCode", isoCountryCode);
        if (parentalEmail != NULL && *parentalEmail != '\0')
            ft->AddString("parentalEmail", parentalEmail);

        ft->AddBool("eaMailFlag", allowEAEmail);
        ft->AddBool("thirdPartyMailFlag", allowThirdPartyEmail);
    }

    // 0x83254188
    virtual void AddSubAccount(Transaction *ft, const char *name)
    {
        InitTxn(ft, ACCOUNT_TXN_ADD_SUB_ACCOUNT.GetTransactionName());
        ft->AddString("name", name);
    }

    // 0x832541E0
    virtual void DisableSubAccount(Transaction *ft, const char *name)
    {
        InitTxn(ft, ACCOUNT_TXN_DISABLE_SUB_ACCOUNT.GetTransactionName());
        ft->AddString("name", name);
    }

    // 0x83254238
    virtual void SendAccountName(Transaction *ft, const char *email)
    {
        InitTxn(ft, ACCOUNT_TXN_SEND_ACCOUNT_NAME.GetTransactionName());
        ft->AddString("email", email);
    }

    // 0x83254290
    virtual void SendPassword(Transaction *ft, const char *name)
    {
        InitTxn(ft, ACCOUNT_TXN_SEND_PASSWORD.GetTransactionName());
        ft->AddString("name", name);
    }

    // 0x832542E8
    virtual void GetCountryList(Transaction *ft)
    {
        InitTxn(ft, ACCOUNT_TXN_GET_COUNTRY_LIST.GetTransactionName());
    }

    // 0x83254328
    virtual void GetTermsOfService(Transaction *ft, const char *countryCode)
    {
        InitTxn(ft, ACCOUNT_TXN_GET_TERMS_OF_SERVICE.GetTransactionName());
        if (countryCode != NULL)
        {
            ft->AddString("countryCode", countryCode);
        }
    }


    // 0x83254390
    virtual void SuggestScreenNames(Transaction *ft, const char *name, const char *keywords[], int numKeywords, int maxSuggestions)
    {
        InitTxn(ft, ACCOUNT_TXN_SUGGEST_SCREEN_NAMES.GetTransactionName());
        ft->AddString("name", name);
        ft->AddInt("maxSuggestions", maxSuggestions);
        for (int i = 0; i < numKeywords; ++i)
        {
            char param[32];
            sprintf(param, "keywords.%d", i);
            ft->AddString(param, keywords[i]);
        }
        ft->AddInt("keywords.[]", numKeywords);
    }


    // 0x832544A8
    virtual void SuggestSubScreenNames(Transaction *ft, const char *name, const char *keywords[], int numKeywords, int maxSuggestions)
    {
        InitTxn(ft, ACCOUNT_TXN_SUGGEST_SUB_SCREEN_NAMES.GetTransactionName());
        ft->AddString("name", name);
        ft->AddInt("maxSuggestions", maxSuggestions);
        for (int i = 0; i < numKeywords; ++i)
        {
            char param[32];
            sprintf(param, "keywords.%d", i);
            ft->AddString(param, keywords[i]);
        }
        ft->AddInt("keywords.[]", numKeywords);
    }


    // 0x832545C0
    virtual void RegisterGame(Transaction *ft, const char *code, const char *game, const char *platform, const char *name, const char *password, const char *encryptedInfo)
    {

        InitTxn(ft, ACCOUNT_TXN_REGISTER_GAME.GetTransactionName());
        ft->AddString("code", code);

        ft->AddString("game", game);

        ft->AddString("platform", platform);

        if (name != NULL && *name != '\0')
        {
            ft->AddString("name", name);
        }
        if (password != NULL && *password != '\0')
        {
            ft->AddString("password", password);
        }
        if (encryptedInfo != NULL && *encryptedInfo != '\0')
        {
            ft->AddString("encryptedInfo", encryptedInfo);
        }
    }


    // 0x832546E8
    virtual void UpdatePassword(Transaction *ft, const char *oldPassword, const char *newPassword, bool returnEncryptedInfo)
    {
        InitTxn(ft, ACCOUNT_TXN_UPDATE_PASSWORD.GetTransactionName());
        ft->AddString("password", oldPassword);
        ft->AddString("newPassword", newPassword);
        ft->AddBool("returnEncryptedInfo", returnEncryptedInfo);

    }


    // 0x83254770
    virtual void LoginSubAccount(Transaction *ft, const char *name)
    {
        InitTxn(ft, ACCOUNT_TXN_LOGIN_SUB_ACCOUNT.GetTransactionName());
        ft->AddString("name", name);
    }

    // 0x832547C8
    virtual void GetAccount(Transaction *ft)
    {
        InitTxn(ft, ACCOUNT_TXN_GET_ACCOUNT.GetTransactionName());
    }

    // 0x83254808
    virtual void GetSubAccounts(Transaction *ft)
    {
        InitTxn(ft, ACCOUNT_TXN_GET_SUB_ACCOUNTS.GetTransactionName());
    }



    // 0x83254848
    virtual void UpdateAccount(Transaction *ft, const char *email, const char *parentalEmail, const char *isoCountryCode, bool allowEAEmail, bool allowThirdPartyEmail)
    {
        InitTxn(ft, ACCOUNT_TXN_UPDATE_ACCOUNT.GetTransactionName());
        ft->AddString("email", email);
        ft->AddString("parentalEmail", parentalEmail);
        ft->AddString("countryCode", isoCountryCode);
        ft->AddBool("eaMailFlag", allowEAEmail);
        ft->AddBool("thirdPartyMailFlag", allowThirdPartyEmail);
    }

    // 0x83254900
    virtual void GameSpyPreAuth(Transaction *ft)
    {
        InitTxn(ft, ACCOUNT_TXN_GAMESPY_PREAUTH.GetTransactionName());
    }
    // 0x83254940
    virtual void XBL360Login(Transaction *ft, int userIndex)
    {
        InitTxn(ft, ACCOUNT_TXN_XBL360_LOGIN.GetTransactionName());

        XUID xuid;

        DWORD status = XUserGetXUID(userIndex, &xuid);

        if (status == ERROR_SUCCESS)
        {
            ft->AddInt64("xuid", xuid);
        }

        char username[32];
        status = XUserGetName(userIndex, username, sizeof(username));

        if (status == ERROR_SUCCESS)
        {
            ft->AddString("gamertag", username);
        }


        ft->AddString("macAddr", GetServiceHubImpl()->GetMacAddr());
    }

    // 0x83254AE0
    void AddExtra360Info(Transaction *ft, TransactionKind *txn, int userIndex, void *extraInfo)
    {

        GET_USER_INFO_RESPONSE *pResults = (GET_USER_INFO_RESPONSE *)extraInfo;

        if (pResults != NULL)
        {
            char buffer[256] = "";

            if (*txn == ACCOUNT_TXN_XBL360_ADD_ACCOUNT)
            {
                if (pResults->wszFirstName != NULL)
                {
                    WideCharToMultiByte(CP_UTF8, 0, pResults->wszFirstName, -1, buffer, sizeof(buffer), NULL, NULL);
                    ft->AddString("firstName", buffer);
                }

                if (pResults->wszLastName != NULL)
                {
                    WideCharToMultiByte(CP_UTF8, 0, pResults->wszLastName, -1, buffer, sizeof(buffer), NULL, NULL);
                    ft->AddString("lastName", buffer);
                }

                if (pResults->addressInfo.wszStreet1 != NULL)
                {
                    WideCharToMultiByte(CP_UTF8, 0, pResults->addressInfo.wszStreet1, -1, buffer, sizeof(buffer), NULL, NULL);
                    ft->AddString("street1", buffer);
                }

                if (pResults->addressInfo.wszStreet2 != NULL)
                {
                    WideCharToMultiByte(CP_UTF8, 0, pResults->addressInfo.wszStreet2, -1, buffer, sizeof(buffer), NULL, NULL);
                    ft->AddString("street2", buffer);
                }

                if (pResults->addressInfo.wszCity != NULL)
                {
                    WideCharToMultiByte(CP_UTF8, 0, pResults->addressInfo.wszCity, -1, buffer, sizeof(buffer), NULL, NULL);
                    ft->AddString("city", buffer);
                }

                if (pResults->addressInfo.wszState != NULL)
                {
                    WideCharToMultiByte(CP_UTF8, 0, pResults->addressInfo.wszState, -1, buffer, sizeof(buffer), NULL, NULL);
                    ft->AddString("state", buffer);
                }

                if (pResults->addressInfo.wszPostalCode != NULL)
                {
                    WideCharToMultiByte(CP_UTF8, 0, pResults->addressInfo.wszPostalCode, -1, buffer, sizeof(buffer), NULL, NULL);
                    ft->AddString("zipCode", buffer);
                }

                ft->AddInt("lang", pResults->wLanguageId);
            }


            if (pResults->wszEmail != NULL)
            {
                WideCharToMultiByte(CP_UTF8, 0, pResults->wszEmail, -1, buffer, sizeof(buffer), NULL, NULL);
                ft->AddString("email", buffer);
            }

            ft->AddInt("country", pResults->bCountryId);
            ft->AddInt("age", pResults->bAge);

            // an update keeps the account's gamertag
            if (!(*txn == ACCOUNT_TXN_XBL360_UPDATE_ACCOUNT))
            {
                char username[32];
                DWORD status = XUserGetName(userIndex, username, sizeof(username));

                if (status == ERROR_SUCCESS)
                {
                    ft->AddString("gamertag", username);
                }
            }

            XUID xuid;

            DWORD status = XUserGetXUID(userIndex, &xuid);

            if (status == ERROR_SUCCESS)
            {
                ft->AddInt64("xuid", xuid);
            }
        }



    }

    // 0x83254A48
    virtual void XBL360AddAccount(Transaction *ft, int userIndex, bool allowEAEmail, bool allowThirdPartyEmail, void *extraInfo)
    {
        InitTxn(ft, ACCOUNT_TXN_XBL360_ADD_ACCOUNT.GetTransactionName());
        ft->AddBool("eaMailFlag", allowEAEmail);
        ft->AddBool("thirdPartyMailFlag", allowThirdPartyEmail);


        AddExtra360Info(ft, &ACCOUNT_TXN_XBL360_ADD_ACCOUNT, userIndex, extraInfo);

    }
    // 0x83254F28
    virtual void XBL360UpdateAccount(Transaction *ft, int userIndex, void *extraInfo)
    {
        InitTxn(ft, ACCOUNT_TXN_XBL360_UPDATE_ACCOUNT.GetTransactionName());


        AddExtra360Info(ft, &ACCOUNT_TXN_XBL360_UPDATE_ACCOUNT, userIndex, extraInfo);
    }
    // 0x83254F90
    virtual void PS3Login(Transaction *ft, const unsigned char *ticket, int ticketLen, const char *macaddr)
    {
        InitTxn(ft, ACCOUNT_TXN_PS3_LOGIN.GetTransactionName());
        ft->AddBinary("ticket", ticket, ticketLen);
        ft->AddString("macAddr", macaddr);
    }

    // 0x83255008
    virtual void PS3AddAccount(Transaction *ft, const unsigned char *ticket, int ticketLen, bool allowEAEmail, bool allowThirdPartyEmail)
    {
        InitTxn(ft, ACCOUNT_TXN_PS3_ADD_ACCOUNT.GetTransactionName());
        ft->AddBinary("ticket", ticket, ticketLen);
        ft->AddBool("eaMailFlag", allowEAEmail);
        ft->AddBool("thirdPartyMailFlag", allowThirdPartyEmail);
    }
    // 0x83255098
    virtual void GetCreditCardTypes(Transaction *ft, const char *country)
    {
        InitTxn(ft, ACCOUNT_TXN_GET_CREDIT_CARD_TYPES.GetTransactionName());
        if (country != NULL)
            ft->AddString("country", country);
    }







    // 0x83255100
    virtual void UpdateCreditCardInfo(Transaction *ft, const char *firstName, const char *lastName, const char *address, const char *address2, const char *city, const char *stateProvince, const char *country, const char *postalCode, const char *phone, int ccType, const char *ccNumber, int expirationMonth, int expirationYear, int startMonth, int startYear, const char *issueNumber)
    {
        InitTxn(ft, ACCOUNT_TXN_UPDATE_CREDIT_CARD_INFO.GetTransactionName());
        ft->AddString("firstName", firstName);
        ft->AddString("lastName", lastName);
        ft->AddString("address", address);
        if (address2 != NULL)
            ft->AddString("address2", address2);
        ft->AddString("city", city);
        ft->AddString("stateProvince", stateProvince);
        ft->AddString("country", country);
        ft->AddString("postalCode", postalCode);
        ft->AddString("phoneNumber", phone);
        ft->AddInt("ccType", ccType);
        ft->AddString("ccNumber", ccNumber);
        ft->AddInt("expireMonth", expirationMonth);
        ft->AddInt("expireYear", expirationYear);
        ft->AddInt("startMonth", startMonth);
        ft->AddInt("startYear", startYear);
        ft->AddString("issueNumber", issueNumber);
    }
    // 0x832552A8
    virtual void GetCreditCardInfo(Transaction *ft)
    {
        InitTxn(ft, ACCOUNT_TXN_GET_CREDIT_CARD_INFO.GetTransactionName());
    }

    // 0x832552E8
    virtual void LookupUserInfo(Transaction *ft, const __int64 userIds[], unsigned int userIdCount, const char *userNames[], unsigned int userNameCount, const unsigned __int64 xuids[], unsigned int xuidCount)
    {
        InitTxn(ft, ACCOUNT_TXN_LOOKUP_USER_INFO.GetTransactionName());


        if (userIdCount > 0)
        {
            FESL_VERIFY(userNameCount == 0 && xuidCount == 0);
            if (userNameCount > 0 || xuidCount > 0)
            {
                ft->SetErrorCode(ERR_INVALID_PARAMS);
                return;
            }

            ft->AddInt("userInfo.[]", userIdCount);
            for (unsigned int counter = 0; counter < userIdCount; ++counter)
            {
                char label[256];
                sprintf(label, "userInfo.%i.userId", counter);
                ft->AddInt64(label, userIds[counter]);
            }
        }


        if (userNameCount > 0)
        {
            FESL_VERIFY(userIdCount == 0 && xuidCount == 0);
            if (userIdCount > 0 || xuidCount > 0)
            {
                ft->SetErrorCode(ERR_INVALID_PARAMS);
                return;
            }

            ft->AddInt("userInfo.[]", userNameCount);
            for (unsigned int counter = 0; counter < userNameCount; ++counter)
            {
                char label[256];
                sprintf(label, "userInfo.%i.userName", counter);
                ft->AddString(label, userNames[counter]);
            }
        }


        if (xuidCount > 0)
        {
            FESL_VERIFY(userNameCount == 0 && userIdCount == 0);
            if (userNameCount > 0 || userIdCount > 0)
            {
                ft->SetErrorCode(ERR_INVALID_PARAMS);
                return;
            }

            ft->AddInt("userInfo.[]", xuidCount);
            for (unsigned int counter = 0; counter < xuidCount; ++counter)
            {
                char label[256];
                sprintf(label, "userInfo.%i.xuid", counter);
                ft->AddInt64(label, xuids[counter]);
            }
        }
    }










    // 0x83255670
    virtual void SearchOwners(Transaction *ft, const char *namePrefix, int ownerType, bool getOwnerIds, int ownersPerChunk)
    {
        InitTxn(ft, ACCOUNT_TXN_SEARCH_OWNERS.GetTransactionName());
        ft->AddString("screenName", namePrefix);
        ft->AddInt("searchType", ownerType);
        ft->AddBool("retrieveUserIds", getOwnerIds);
        if (ownersPerChunk > 0)
        {
            ft->AddInt("chunkSize", ownersPerChunk);
        }



















    }





    // 0x83255720
    virtual void GetTelemetryToken(Transaction *ft)
    {

        InitTxn(ft, ACCOUNT_TXN_GET_TELEMETRY_TOKEN.GetTransactionName());
    }

    // 0x83255760
    virtual Transactor *GetTransactor()
    {
        return GetServiceHubImpl()->GetFeslConnTransactor();
    }

    // 0x832557D8
    virtual const TransactionKind *GetTransactionKind(const Transaction *ft)
    {
        char txnName[32];

        if (!ft->GetString("TXN", txnName, sizeof(txnName)))
        {
            return NULL;
        }
        for (const TransactionKind **ftkpp = gAccountServiceTxnKinds; *ftkpp != NULL; ++ftkpp)
        {
            const char *curName = (*ftkpp)->GetTransactionName();
            if (strcmp(curName, txnName) == 0)
            {
                return *ftkpp;
            }
        }
        return NULL;
    }
};

bool AccountServiceImpl::mInitialized;


/**
  \brief Creates the account service of a service hub.
  \param shi  The service hub.
  \return     The new service.
*/
// 0x832198E0
Service *CreateAccountService(ServiceHubImpl *shi)
{
    return static_cast<AccountService *>(new AccountServiceImpl(shi));
}

// 0x83219950
AccountService::~AccountService()
{
}

// 0x83219988
bool AccountGetCountryListResult::GetNextCountryListItem(AccountCountryListItem *li)
{
    bool exists = li->Init(mTransaction, mIndex);
    if (!exists)
        return false;

    ++mIndex;

    return true;
}
// 0x83219A08
AccountGetCountryListResult::AccountGetCountryListResult(Transaction *ft)
{
    mTransaction = ft;
    mCount = ft->GetInt("countryList.[]", 0);
    Reset();
}
// 0x83219A68
AccountSuggestScreenNamesResult::AccountSuggestScreenNamesResult(Transaction *ft)
{
    mTransaction = ft;
    mCount = ft->GetInt("names.[]", 0);
    Reset();
}

// 0x83219AC8
bool AccountSuggestScreenNamesResult::GetNextSuggestion(char *suggestion, unsigned int size)
{
    char name[64];

    sprintf(name, "names.%d", mIndex);
    bool exists = mTransaction->GetString(name, suggestion, size);
    if (!exists)
        return false;

    ++mIndex;

    return true;
}

// 0x83219B90
bool AccountValidationErrorResponse::GetNextFieldValidationError(char *errorStr, int &errorCode, unsigned int size)
{
    const int MAX_LOOKUP_NAME_LEN = 64;
    const int DEFAULT_VALUE = -1;


    char lookUpName[MAX_LOOKUP_NAME_LEN];

    sprintf(lookUpName, "errorContainer.%d.fieldName", mIndex);
    if (mTransaction->GetString(lookUpName, errorStr, size))
    {

        sprintf(lookUpName, "errorContainer.%d.fieldError", mIndex);
        errorCode = mTransaction->GetInt(lookUpName, DEFAULT_VALUE);

        ++mIndex;
        return true;
    }

    // The last error was read: start over the next time.

    mIndex = 0;
    return false;

}
// 0x83219CA8
AccountSuggestSubScreenNamesResult::AccountSuggestSubScreenNamesResult(Transaction *ft)
{
    mTransaction = ft;
    mCount = ft->GetInt("names.[]", 0);
    Reset();
}

// 0x83219D08
bool AccountSuggestSubScreenNamesResult::GetNextSuggestion(char *suggestion, unsigned int size)
{
    char name[64];

    sprintf(name, "names.%d", mIndex);
    bool exists = mTransaction->GetString(name, suggestion, size);
    if (!exists)
        return false;

    ++mIndex;

    return true;
}
// 0x83219DD0
AccountGetSubAccountsResult::AccountGetSubAccountsResult(Transaction *ft)
{
    mTransaction = ft;
    mCount = ft->GetInt("subAccounts.[]", 0);
    Reset();
}
// 0x83219E30
bool AccountGetSubAccountsResult::GetNextSubAccount(char *subAccount, unsigned int size)
{
    char name[64];

    sprintf(name, "subAccounts.%d", mIndex);
    bool exists = mTransaction->GetString(name, subAccount, size);
    if (!exists)
        return false;

    ++mIndex;

    return true;
}


// 0x83219EF8
bool AccountGetCreditCardTypesResult::GetNextCreditCardType(AccountCreditCardTypesItem *crdt)
{
    bool result = false;
    int val;
    char name[64];
    char ccName[128];

    crdt->Clear();

    sprintf(name, "creditCardTypes.%d.type", mIndex);
    if ((val = mTransaction->GetInt(name, -1)) > -1)
    {
        crdt->SetType(val);

        sprintf(name, "creditCardTypes.%d.name", mIndex);
        mTransaction->GetString(name, ccName, sizeof(ccName));
        crdt->SetName(ccName);
        ++mIndex;
        result = true;
    }
    return result;
}


// 0x8321A010
AccountEntitledGameFeaturesResult::AccountEntitledGameFeaturesResult(Transaction *ft)
{
    mTransaction = ft;
    Reset();
}


// 0x8321A058
void AccountEntitledGameFeaturesResult::Reset()
{
    mIndex = 0;
}

// 0x8321A088
bool AccountEntitledGameFeaturesResult::GetNextEntitledGameFeaturesItem(AccountEntitledGameFeature *aegf)
{
    bool result = false;
    char name[64];
    char gameFeatureId[64];
    char message[128];
    char entitlementExpirationDate[16];

    aegf->Clear();

    sprintf(name, "entitledGameFeatures.%d.gameFeatureId", mIndex);
    if (mTransaction->GetString(name, gameFeatureId, sizeof(gameFeatureId)))
    {
        aegf->SetGameFeatureId(gameFeatureId);

        sprintf(name, "entitledGameFeatures.%d.status", mIndex);

        switch (mTransaction->GetInt(name, 0))
        {
            case 0:
                aegf->SetStatus(AccountEntitledGameFeature::ENTITLMENT_ACTIVE);
                break;
            case 1:
                aegf->SetStatus(AccountEntitledGameFeature::ENTITLEMENT_SUSPENDED);
                break;
            default:
                aegf->SetStatus(AccountEntitledGameFeature::ENTITLEMENT_UNKNOWN);
                break;
        }

        sprintf(name, "entitledGameFeatures.%d.message", mIndex);
        mTransaction->GetString(name, message, sizeof(message));
        aegf->SetMessage(message);

        sprintf(name, "entitledGameFeatures.%d.entitlementExpirationDays", mIndex);
        aegf->SetEntitlementExpirationDays(mTransaction->GetInt(name, 0));

        sprintf(name, "entitledGameFeatures.%d.entitlementExpirationDate", mIndex);
        mTransaction->GetString(name, entitlementExpirationDate, sizeof(entitlementExpirationDate));
        aegf->SetEntitlementExpirationDate(entitlementExpirationDate);

        ++mIndex;
        result = true;
    }
    return result;
}

// 0x8321A290
void AccountEntitledGameFeature::SetGameFeatureId(const char *gameFeatureId)
{
    if (gameFeatureId != NULL)
        Utilities::StringCopy(mGameFeatureId, sizeof(mGameFeatureId), gameFeatureId);
}
// 0x8321A2D0
void AccountEntitledGameFeature::SetMessage(const char *message)
{
    if (message != NULL)
        Utilities::StringCopy(mMessage, sizeof(mMessage), message);
}
// 0x8321A318
void AccountEntitledGameFeature::SetEntitlementExpirationDate(const char *date)
{
    if (date != NULL)
        Utilities::StringCopy(mEntitlementExpirationDate, sizeof(mEntitlementExpirationDate), date);
}
// 0x8321A360
bool AccountCountryListItem::Init(const Transaction *ft, int index)
{
    char fname[64] = "";

    sprintf(fname, "countryList.%d.description", index);
    bool exists = ft->GetString(fname, mDescription, sizeof(mDescription));
    if (!exists)
        return false;

    sprintf(fname, "countryList.%d.ISOCode", index);
    ft->GetString(fname, mISOCode, sizeof(mISOCode));
    sprintf(fname, "countryList.%d.parentalControlAgeLimit", index);
    mParentalControlAgeLimit = ft->GetInt(fname, kDefaultParentalControlAgeLimit);
    sprintf(fname, "countryList.%d.registrationAgeLimit", index);
    mRegistrationAgeLimit = ft->GetInt(fname, kDefaultRegistrationAgeLimit);

    return true;
}

// 0x8321A4B8
AccountLookupUserInfo::AccountLookupUserInfo() : mUserId(0)
{
    mUserName[0] = '\0';
    mXUID = 0;
}


// 0x8321A508
AccountLookupUserInfoResult::AccountLookupUserInfoResult(Transaction *txn) : mUserInfoCount(0), mTransaction(txn)
{
    mUserInfoCount = mTransaction->GetInt("userInfo.[]", 0);
}

// 0x8321A570
bool AccountLookupUserInfoResult::GetUserInfoAtIndex(unsigned int index, AccountLookupUserInfo *result) const
{
    if (result != NULL && index < mUserInfoCount)
    {
        char label[64];
        sprintf(label, "userInfo.%i.userName", index);
        mTransaction->GetString(label, result->mUserName, sizeof(result->mUserName));

        sprintf(label, "userInfo.%i.userId", index);
        result->mUserId = mTransaction->GetInt64(label, 0);

        sprintf(label, "userInfo.%i.xuid", index);
        result->mXUID = mTransaction->GetInt64(label, 0);

        return true;
    }

    return false;
}
// 0x8321A690
AccountSearchOwnersResult::AccountSearchOwnersResult(Transaction *ft)
{
    mTransaction = ft;
    mMoreChunks = ft->GetBool("nextChunkFlag", false);
    mCount = ft->GetInt("users.[]", 0);
}
// 0x8321A708
bool AccountSearchOwnersResult::GetAtIndex(unsigned int index, char ownerName[], Owner *owner) const
{
    char attribName[64];
    sprintf(attribName, "users.%d.name", index);
    if (!mTransaction->GetString(attribName, ownerName, kOwnerNameSize))
    {
        ownerName[0] = '\0';
        return false;
    }

    if (owner != NULL)
    {
        sprintf(attribName, "users.%d.type", index);
        owner->SetType(mTransaction->GetInt(attribName, 0));

        sprintf(attribName, "users.%d.id", index);
        owner->SetId(mTransaction->GetInt64(attribName, 0));
    }

    return true;
}
// 0x8321A838
void AccountCreditCardTypesItem::SetName(char *name)
{
    strcpy(mName, name);
}
// 0x8321A870
unsigned int AccountUpdatePasswordResult::GetEncryptedLoginInfoSize()
{
    char EncryptedLoginInfoStr[1024];
    GetEncryptedLoginInfo(EncryptedLoginInfoStr, sizeof(EncryptedLoginInfoStr));
    return strlen(EncryptedLoginInfoStr);
}
// 0x8321A8E8
AccountGetTelemetryTokenResult::AccountGetTelemetryTokenResult(Transaction *ft)
{
    memset(mToken, 0, sizeof(mToken));
    ft->GetBase64Content("telemetryToken", mToken, sizeof(mToken));

    memset(mEnabledCountries, 0, sizeof(mEnabledCountries));
    ft->GetString("enabled", mEnabledCountries, sizeof(mEnabledCountries));

    memset(mDisabledCountries, 0, sizeof(mDisabledCountries));
    ft->GetString("disabled", mDisabledCountries, sizeof(mDisabledCountries));
}

// 0x8321A9A0
AccountGetCreditCardInfoResult::AccountGetCreditCardInfoResult(Transaction *ft)
{
    mTransaction = ft;

    mTransaction->GetString("firstName", mFirstName, sizeof(mFirstName));
    mTransaction->GetString("lastName", mLastName, sizeof(mLastName));
    mTransaction->GetString("address", mAddress, sizeof(mAddress));
    mTransaction->GetString("address2", mAddress2, sizeof(mAddress2));
    mTransaction->GetString("city", mCity, sizeof(mCity));
    mTransaction->GetString("stateProvince", mStateProvince, sizeof(mStateProvince));
    mTransaction->GetString("country", mCountry, sizeof(mCountry));
    mTransaction->GetString("postalCode", mPostalCode, sizeof(mPostalCode));
    mTransaction->GetString("phoneNumber", mPhone, sizeof(mPhone));
    mCCType = mTransaction->GetInt("ccType", 0);
    mTransaction->GetString("ccNumber", mCCNumber, sizeof(mCCNumber));
    mExpirationMonth = mTransaction->GetInt("expireMonth", 0);
    mExpirationYear = mTransaction->GetInt("expireYear", 0);
    mStartMonth = mTransaction->GetInt("startMonth", 0);
    mStartYear = mTransaction->GetInt("startYear", 0);
    mTransaction->GetString("issueNumber", mIssueNumber, sizeof(mIssueNumber));
}

} // namespace Fesl
