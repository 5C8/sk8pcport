// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionStates: the parameter blocks a state of the connection state machine is entered with
/// (ConnStateParameters, one block type per ConnStateParameterId).

#ifndef FESL_INTERNAL_CONNECTION_CONNECTIONSTATETYPES_H
#define FESL_INTERNAL_CONNECTION_CONNECTIONSTATETYPES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/connection.h"
#include "fesl/debug.h"
#include "fesl/internal/fsm.h"
#include "fesl/internal/theaterservice.h"
#include "fesl/internal/util.h"

#include <stddef.h>

namespace Fesl {
namespace ConnectionStates {

/// Ids of the parameter blocks (ConnStateParameters) that are passed to a state when it is entered; each block
/// type below derives from ConnStateParameters<itself, its id>.
enum ConnStateParameterId
{
    CONNPARAM_DisconnectFromFesl = 0,
    CONNPARAM_NonAuthIdle = 1,
    CONNPARAM_PromptLogin = 2,
    CONNPARAM_PromptXb360Login = 3,
    CONNPARAM_PromptCreateUser = 4,
    CONNPARAM_PromptSuggestedAccountNames = 5,
    CONNPARAM_PromptLoginSubAccount = 6,
    CONNPARAM_PromptSuggestedSubAccountNames = 7,
    CONNPARAM_DirtyConnect = 8,
    CONNPARAM_PS3NetConfig = 9,
};

/// Base of the parameter blocks: FSM::StateParameters with the id STATE_ID (a ConnStateParameterId) of the block
/// type T. A state's OnEntry gets its parameters through Cast, which returns them as a T, or NULL when there are
/// none or they are another block.
// Instantiations in the binary (constructor, Cast):
// 0x832AA3D8, 0x832AA410: <DisconnectFromFeslParams,0>
// 0x832AA260, 0x832AA2D8: <NonAuthIdleParams,1>
// 0x832AA4E0, 0x832AA518: <PromptLoginParams,2>
// 0x832AA5E8, 0x832AA620: <PromptCreateAccountParams,4>
// 0x832AA6F0, 0x832AA728: <PromptSuggestedAccountNamesParams,5>
// 0x832AA7F8, 0x832AA830: <PromptLoginSubAccountParams,6>
// 0x832AA900, 0x832AA938: <PromptSuggestedSubAccountNamesParams,7>
// 0x832AAA08, 0x832AAA40: <DirtyConnectParams,8>
// The code below sits on the lines it has in the original file: the verify in Cast passes __LINE__ (94).
#line 85
template <typename T, int STATE_ID>
class ConnStateParameters : public FSM::StateParameters
{
public:
    ConnStateParameters() : FSM::StateParameters(STATE_ID) {}

    static const T *Cast(const FSM::StateParameters *params) {
        if (params != NULL)
        {
            FESL_VERIFY(params->GetID() == STATE_ID);
            return (params->GetID() == STATE_ID) ? static_cast<const T *>(params) : NULL;
        }
        else
            return NULL;
    }
};

/// Parameters of the NonAuthIdle state (connected to FESL but not logged in): the error code of the failed
/// login, or 0.
struct NonAuthIdleParams : public ConnStateParameters<NonAuthIdleParams, CONNPARAM_NonAuthIdle>
{
    // 0x832A77A0
    NonAuthIdleParams(int errCode) : mErrCode(errCode) {}

    int mErrCode;
};

/// Parameters of the DisconnectFromFesl state: why the connection ended (error type and code) and whether to
/// connect again afterwards, and how.
struct DisconnectFromFeslParams : public ConnStateParameters<DisconnectFromFeslParams, CONNPARAM_DisconnectFromFesl>
{
    /// What to do once disconnected: stay offline, or reconnect over the internet or the LAN.
    enum ReconnectType
    {
        ReconnectNone = 0,
        ReconnectInternet = 1,
        ReconnectLAN = 2,
    };

    // 0x832A7860
    DisconnectFromFeslParams(ConnErrorType errType, int errCode, ReconnectType type, bool forceSignIn)
        : mErrType(errType), mErrCode(errCode), mReconnectType(type), mForceSignIn(forceSignIn) {}

    ConnErrorType mErrType;
    int mErrCode;
    ReconnectType mReconnectType;
    bool mForceSignIn;
};

/// Parameters of the PromptLogin state: the account name and password to log in with, or the encrypted login
/// info of an earlier login, and whether the login should return new encrypted info.
struct PromptLoginParams : public ConnStateParameters<PromptLoginParams, CONNPARAM_PromptLogin>
{
    // 0x832A8A78
    PromptLoginParams(const char *name, const char *password, const char *encryptedInfo, bool returnEncryptedInfo) {
        Utilities::StringCopy(mName, sizeof(mName), name);
        Utilities::StringCopy(mPassword, sizeof(mPassword), password);
        Utilities::StringCopy(mEncryptedInfo, sizeof(mEncryptedInfo), encryptedInfo);
        mReturnEncryptedInfo = returnEncryptedInfo;
    }

    char mName[32];
    char mPassword[32];
    char mEncryptedInfo[1024];
    bool mReturnEncryptedInfo;
};

/// Parameters of the Xbox 360 login prompt: whether the account is updated. No state of this build is entered
/// with them (the constructor is not in the binary).
struct PromptXb360LoginParams : public ConnStateParameters<PromptXb360LoginParams, CONNPARAM_PromptXb360Login>
{
    PromptXb360LoginParams(bool updateAccount);

    bool mUpdateAccount;
};

/// Parameters of the PromptCreateUser state: a copy of the account to create.
struct PromptCreateAccountParams : public ConnStateParameters<PromptCreateAccountParams, CONNPARAM_PromptCreateUser>
{
    // 0x832A8CB8
    PromptCreateAccountParams(const CreateAccountParameters *params) : mParams(*params) {}

    CreateAccountParameters mParams;
};

/// Parameters of the PromptSuggestedAccountNames state: a copy of the account whose name was taken.
struct PromptSuggestedAccountNamesParams : public ConnStateParameters<PromptSuggestedAccountNamesParams, CONNPARAM_PromptSuggestedAccountNames>
{
    // 0x832A8B08
    PromptSuggestedAccountNamesParams(const CreateAccountParameters *params) : mParams(*params) {}

    CreateAccountParameters mParams;
};

/// Parameters of the PromptLoginSubAccount state: what to do with the sub accounts (list, create, log in to or
/// disable one); the sub account to create or the name of the one to log in to or disable are filled in later.
struct PromptLoginSubAccountParams : public ConnStateParameters<PromptLoginSubAccountParams, CONNPARAM_PromptLoginSubAccount>
{
    /// The sub account operation the state runs.
    enum Task
    {
        DISPLAY_SUBACCOUNTS = 0,
        CREATE_SUBACCOUNT = 1,
        LOGIN_SUBACCOUNT = 2,
        DISABLE_SUBACCOUNT = 3,
    };

    // 0x832A84F8
    PromptLoginSubAccountParams(Task task) : mTask(task) {}

    Task mTask;
    CreateSubAccountParameters mCreateParams;
    char mName[32];
};

/// Parameters of the PromptSuggestedSubAccountNames state: a copy of the sub account whose name was taken.
struct PromptSuggestedSubAccountNamesParams : public ConnStateParameters<PromptSuggestedSubAccountNamesParams, CONNPARAM_PromptSuggestedSubAccountNames>
{
    // 0x832A8F80
    PromptSuggestedSubAccountNamesParams(const CreateSubAccountParameters *params) : mParams(*params) {}

    CreateSubAccountParameters mParams;
};

/// Parameters of the Xbox 360 DirtySock connect state: whether the player is made to sign in again.
struct DirtyConnectParams : public ConnStateParameters<DirtyConnectParams, CONNPARAM_DirtyConnect>
{
    // 0x832A94B0
    DirtyConnectParams(bool forceSignIn) : mForceSignIn(forceSignIn) {}

    bool mForceSignIn;
};

/// Parameters of the PS3 network configuration prompt: how the network is started. PS3 only (the constructor is
/// not in the binary).
struct PS3NetConfigUIParams : public ConnStateParameters<PS3NetConfigUIParams, CONNPARAM_PS3NetConfig>
{
    PS3NetConfigUIParams(int netStartType);

    int mNetStartType;
};

} // namespace ConnectionStates
} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_CONNECTIONSTATETYPES_H
