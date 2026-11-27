// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::ConnectionImpl, the platform-independent part of the Plasma connection, and
/// ConnSubSystemListener, the interface of the subsystems it drives.

#ifndef FESL_INTERNAL_CONNECTION_CONNECTIONIMPL_H
#define FESL_INTERNAL_CONNECTION_CONNECTIONIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "fesl/connection.h"
#include "fesl/internal/dispatcher.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/theaterservice.h"

namespace Fesl {

class ConnectionFSM;
class ServiceHubImpl;

/// A subsystem of the connection (the achievement, club, communicator, game browser... managers):
/// told about init, active user switches, Xbox 360 sign-in changes, (LAN) connects and disconnects,
/// destruction and idle time, and asked for its (LAN) state and error.
class ConnSubSystemListener
{
public:
    // 0x83270558
    virtual ~ConnSubSystemListener()
    {
    }

    virtual void OnSubSystemInit() = 0;

    virtual void OnSubSystemSwitchActiveUserIndex(int index) = 0;

    virtual void OnSubSystemXb360SigninChanged() = 0;

    virtual void OnSubSystemConnect() = 0;

    virtual void OnSubSystemLANConnect() = 0;

    virtual void OnSubSystemDisconnect() = 0;

    virtual void OnSubSystemDestroy() = 0;

    virtual void OnSubSystemConnIdle(unsigned long curMillis) = 0;

    virtual ConnSubSystemState GetSubSystemState() = 0;

    virtual ConnSubSystemState GetLANSubSystemState() = 0;

    virtual int GetSubSystemError() = 0;

    virtual int GetLANSubSystemError() = 0;
};

/// The connection singleton (msInstance, 168 bytes): runs the connection state machine (mFSM), dispatches
/// to the connection listeners and the subsystems (up to 8 each) and keeps the server time and its
/// difference to local time; the platform part (SetupStates, NetStartup, NetShutdown) is
/// Xb360ConnectionImpl.
class ConnectionImpl : public Connection, public HeapStore
{
    ConnectionFSM *mFSM;
    Dispatcher<ConnectionListener,8> mDispatcher;
    Dispatcher<ConnSubSystemListener,8> mSubSystemDispatcher;
    FeslDateTime mTimeServer;
    FeslDateTime mTimeLocal;
    __int64 mTimeDifference;
    static ConnectionImpl *msInstance;

public:
    static int Create(ServiceHubImpl *hubImpl, unsigned int initFlags);

    static void Destroy();

    // 0x8325E7D8
    static ConnectionImpl *Instance()
    {
        return ConnectionImpl::msInstance;
    }

    // 0x832E4E90
    static void SetInstance(ConnectionImpl *instance)
    {
        ConnectionImpl::msInstance = instance;
    }

    virtual void AddListener(ConnectionListener *listener);

    virtual void RemoveListener(ConnectionListener *listener);

    virtual void SwitchActiveUserIndex(int index);

    virtual ConnectionStatus GetStatus() const;

    virtual LANConnectionStatus GetLANStatus() const;

    virtual void Connect(const ConnectionParameters *params);

    virtual void ConnectLAN(const char *name);

    virtual void Authenticate();

    virtual void Disconnect(GoodbyeReason reason, const char *message);

    void Disconnect(int err, ConnErrorType errType, GoodbyeReason reason, const char *message);

    virtual void ProfileSelectedHandlingFinished();

    virtual void LoginAccount(const char *name, const char *password, bool returnEncryptedInfo);

    virtual void LoginAccount(const char *encryptedLoginInfo);

    virtual void PrepareForCreateAccount();

    virtual void CreateAccount(const CreateAccountParameters *params);

    virtual void LoginSubAccount(const char *name);

    virtual void CreateSubAccount(const CreateSubAccountParameters *params);

    virtual void DisableSubAccount(const char *name);

    virtual void RepromptDisplay();

    virtual void BackDisplay();

    virtual void CancelLoginToEA();

    // 0x832A6A08
    virtual void PS3SysutilEvent(unsigned __int64 status, unsigned __int64 param)
    {
    }

    virtual int GetActiveUserIndex() const;

    virtual const char *GetLkey() const;

    virtual const char *GetMasterAccountLkey() const;

    virtual const FeslDateTime *GetServerTimeUTC();

    virtual const FeslDateTime *GetServerTimeLocalTZ();

    // 0x832A6A30
    virtual __int64 GetTimeDifference() const
    {
        return mTimeDifference;
    }

    virtual const char *GetLocale() const;

    void Idle();

    virtual void SetupStates() = 0;

    virtual void CalculateTimeDifference(const FeslDateTime *time);

    virtual void CalculateTimeDifference(const FeslDateMonth month, const char day, const short year, const char hour, const char min, const char sec);

    virtual int NetStartup() = 0;

    virtual void NetShutdown() = 0;

    virtual void PostConnect();

    virtual void PreDisconnect();

    const ConnectionParameters *GetConnectionParameters() const;

    const char *GetLANName() const;

    bool IsSilentLoginMode() const;

    void AddSubSystemListener(ConnSubSystemListener *listener);

    void RemoveSubSystemListener(ConnSubSystemListener *listener);

    // 0x832A7710
    Dispatcher<ConnSubSystemListener,8> *GetSubSystemDispatcher()
    {
        return &mSubSystemDispatcher;
    }

protected:
    ConnectionImpl(ConnectionFSM *fsm);

    virtual ~ConnectionImpl();

    int NetStartupCommon(const char *options);

    void NetShutdownCommon(int options);

    virtual void InternalIdle();

    // 0x832A69D8
    ConnectionFSM *GetFSM()
    {
        return mFSM;
    }

    // 0x832AA028
    Dispatcher<ConnectionListener,8> *GetDispatcher()
    {
        return &mDispatcher;
    }
};

} // namespace Fesl

#endif // FESL_INTERNAL_CONNECTION_CONNECTIONIMPL_H
