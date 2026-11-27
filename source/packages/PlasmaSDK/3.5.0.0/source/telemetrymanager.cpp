// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TelemetryManagerImpl: the telemetry manager (TelemetryApi over the FESL connection: authenticates with the
/// account service's telemetry token, then logs events and the console's hardware and network settings).

#include "telemetryapi.h"
#include "fesl/accountservice.h"
#include "fesl/error.h"
#include "fesl/hubsingle.h"
#include "fesl/transactor.h"
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/internal/heapstore.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/telemetrymanagerimpl.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/internal/transactorimpl.h"

#include <stdio.h>
#include <string.h>
#include <winsockx.h>
#include <xauddefs.h>
#include <xbox.h>
#include <xtl.h>

namespace Fesl {

enum
{
    kTelemetryErrorAuthentConnect = 99,  // mSubSystemError when TelemetryApiAuthent or TelemetryApiConnect fails
    kHardDriveDeviceId = 1               // XCONTENTDEVICEID of the hard drive (no XDK name)
};








/// Makes the TelemetryApi module (sized by the framework parameters) and registers as idler and connection subsystem.
// 0x8323A2F0
TelemetryManagerImpl::TelemetryManagerImpl(ServiceHubImpl *serviceHub) : mSubSystemState(SUBSYSTEM_STATE_PREINIT), mSubSystemError(0), mPermissionType(TELEMETRY_PERMISSION_NEVER)
{
    unsigned int maxTelemetryEvents = ServiceHubImpl::Instance()->GetTitleParameters()->GetFrameworkParameters()->GetMaxNumTelemetryEvents();
    mTelemetryRef = TelemetryApiCreate(maxTelemetryEvents, TELEMETRY_BUFFERTYPE_CIRCULAROVERWRITE);

    serviceHub->AddIdler(this);

    ConnectionImpl::Instance()->AddSubSystemListener(this);
}
// 0x8323A478
TelemetryManagerImpl::~TelemetryManagerImpl()
{

    ServiceHubImpl::Instance()->RemoveIdler(this);


    ConnectionImpl::Instance()->RemoveSubSystemListener(this);


    TelemetryApiDestroy(mTelemetryRef);
}

// 0x8323A5C0
void TelemetryManagerImpl::Idle(unsigned long curMill)
{
    TelemetryApiUpdate(mTelemetryRef);
}
/// Users may turn telemetry on and off only where it is opt-out.
// 0x8323A5F0
void TelemetryManagerImpl::Enable(bool enable)
{

    if (mPermissionType == TELEMETRY_PERMISSION_OPT_OUT)
    {
        int send = !enable;
        TelemetryApiControl(mTelemetryRef, 'halt', send, NULL);
    }

}

// 0x8323A660
TelemetryPermissionType TelemetryManagerImpl::GetPermissionType() const
{
    return mPermissionType;
}
// 0x8323A690
int TelemetryManagerImpl::LogEvent(unsigned int module, unsigned int group, const char *telemetryEvent)
{
    // Nothing is logged while telemetry is halted.
    if (TelemetryApiStatus(mTelemetryRef, 'halt', NULL, 0) == 0)
    {
        TelemetryApiEvent(mTelemetryRef, module, group, telemetryEvent);
        return 0;
    }
    else
    {
        return TELEMETRY_MGR_ERR_TELEMETRY_DISABLED;
    }

}
// 0x8323A710
int TelemetryManagerImpl::LogIntEvent(unsigned int module, unsigned int group, int telemetryEvent)
{
    char str[16] = "";
    sprintf(str, "%d", telemetryEvent);

    return LogEvent(module, group, str);
}
// 0x8323A7E0
int TelemetryManagerImpl::LogFloatEvent(unsigned int module, unsigned int group, float telemetryEvent)
{
    char str[16] = "";
    sprintf(str, "%f", telemetryEvent);

    return LogEvent(module, group, str);
}
/// The connection starts: telemetry stays halted until the server says where it is allowed.
// 0x8323A8B8
void TelemetryManagerImpl::OnSubSystemInit()
{

    TelemetryApiControl(mTelemetryRef, 'halt', 0, NULL);
    mSubSystemState = SUBSYSTEM_STATE_INIT;
}


/// The FESL connection is up: asks the account service for the telemetry token (OnGetTelemetryToken connects).
// 0x8323A900
void TelemetryManagerImpl::OnSubSystemConnect()
{
    char buffer[256];

    Transaction ftIn(buffer, sizeof(buffer));
    HubSingle::Instance()->GetAccountService()->GetTelemetryToken(&ftIn);
    HubSingle::Instance()->GetAccountService()->GetTransactor()->Nonblock(&ftIn, this, &TelemetryManagerImpl::OnGetTelemetryToken, NULL, 10000);


}
/// server's country lists (disabled: never, enabled: always, else opt-out) and logs the first events.
// 0x8323AA28
void TelemetryManagerImpl::OnGetTelemetryToken(Transaction *fn, void *)
{
    if (fn->IsInError())
    {
        mSubSystemError = fn->GetErrorCode();
        mSubSystemState = SUBSYSTEM_STATE_ERROR_CONTINUE;
    }
    else
    {
        AccountGetTelemetryTokenResult result(fn);

        // No telemetry from the countries the server disables.
        TelemetryApiControl(mTelemetryRef, 'cdbl', 0, (void *)result.GetDisabledCountries());

        int error = TelemetryApiAuthent(mTelemetryRef, result.GetTelemetryToken());
        if (error != 0)
        {
            // Telemetry is optional: the connection goes on.
            mSubSystemError = kTelemetryErrorAuthentConnect;
            mSubSystemState = SUBSYSTEM_STATE_ERROR_CONTINUE;
        }
        else
        {

            error = TelemetryApiConnect(mTelemetryRef);
            if (error > 0)
            {
                mSubSystemState = SUBSYSTEM_STATE_CONNECTED;

                // The console's country decides the permission.
                char country[4];
                TelemetryApiStatus(mTelemetryRef, 'locl', country, sizeof(country));

                if (strstr(result.GetDisabledCountries(), country) != NULL)
                {
                    mPermissionType = TELEMETRY_PERMISSION_NEVER;
                    TelemetryApiControl(mTelemetryRef, 'halt', 1, NULL);
                }
                else if (strstr(result.GetEnabledCountries(), country) != NULL)
                {
                    mPermissionType = TELEMETRY_PERMISSION_ALWAYS;
                    TelemetryApiControl(mTelemetryRef, 'halt', 0, NULL);
                }
                else
                {
                    mPermissionType = TELEMETRY_PERMISSION_OPT_OUT;
                    TelemetryApiControl(mTelemetryRef, 'halt', 0, NULL);
                }

                // The first events: the country and the hardware hooks.


                LogEvent('HDWR', 'CNTR', country);

                LogConnectedHardwareHooks();





            } else
            {
                mSubSystemError = kTelemetryErrorAuthentConnect;
                mSubSystemState = SUBSYSTEM_STATE_ERROR_CONTINUE;
            }
        }
    }
}

/// The connection is going down: disconnects TelemetryApi and cancels the token request.
// 0x8323AC78
void TelemetryManagerImpl::OnSubSystemDisconnect()
{

    TelemetryApiDisconnect(mTelemetryRef);


    if ((ServiceHubImpl::Instance()->GetAccountService() != NULL) && (ServiceHubImpl::Instance()->GetAccountService()->GetTransactor() != NULL))
    {
        static_cast<TransactorImpl *>(ServiceHubImpl::Instance()->GetAccountService()->GetTransactor())->CancelByTransactorObject(this);
    }


    mSubSystemState = SUBSYSTEM_STATE_INIT;
}



// 0x8323AD90
ConnSubSystemState TelemetryManagerImpl::GetSubSystemState()
{
    return mSubSystemState;
}

// 0x8323ADC0
ConnSubSystemState TelemetryManagerImpl::GetLANSubSystemState()
{
    return SUBSYSTEM_STATE_NULL;
}


// 0x8323ADF0
int TelemetryManagerImpl::GetSubSystemError()
{
    return mSubSystemError;
}

// 0x8323AE20
int TelemetryManagerImpl::GetLANSubSystemError()
{
    return 0;
}
// 0x8323AE50
void TelemetryManagerImpl::LogConnectedHardwareHooks()
{

    if (static_cast<ConnectionImpl *>(HubSingle::ConnInstance())->GetConnectionParameters()->IsSilentLoginMode())
    {
        // A silent login: no events are sent to the user.


        LogEvent('CONN', 'EVNS', NULL);
    }

    // (The lines of the original that follow hold other platforms' code.)



    LogEvent('HDWR', 'LOCL', static_cast<ConnectionImpl *>(HubSingle::ConnInstance())->GetConnectionParameters()->GetLocale());


    if (HubSingle::Instance()->GetGameBrowser() != NULL)
    {
        // The NAT type the game browser found.


        LogEvent('HDWR', 'NNAT', GetNATString(HubSingle::Instance()->GetGameBrowser()->GetFirewallType()));
    }

    // (Other platforms' code.)














    Log360FamilySettings();

    // (Other platforms' code.)






















    LogEvent('HDWR', 'WIRE', UsingWireless() ? "yes" : "no");





    LogEvent('HDWR', 'STIP', IsStaticIP() ? "yes" : "no");





    LogEvent('HDWR', 'PPOE', IsPPPoE() ? "yes" : "no");


}
// 0x8323B0C8
void TelemetryManagerImpl::LogInitialHardwareHooks()
{
    // (Other platforms' code.)

























    LogFloatEvent('HDWR', 'HDSP', GetFreeHardDriveSpace());

    // (Other platforms' code.)








    LogEvent('HDWR', 'SPED', GetEthernetSpeedString());





    LogEvent('HDWR', 'DUPE', IsFullDuplex() ? "full" : "half");





    LogEvent('HDWR', 'SCRN', IsWideScreen() ? "yes" : "no");





    LogEvent('HDWR', 'HDTV', GetConsoleResolution());





    LogEvent('HDWR', 'AUDI', GetConsoleAudioSetting());





    LogEvent('HDWR', 'LANG', GetConsoleLanguage());




}
// 0x8323B2A0
Manager *CreateTelemetryManager(ServiceHubImpl *serviceHubImpl)
{
    Manager *manager = new TelemetryManagerImpl(serviceHubImpl);

    return manager;
}
/// The NAT type's name ("unknown" for FIREWALL_TYPE_UNKNOWN and any other value).
// 0x8323B320
const char *TelemetryManagerImpl::GetNATString(GameBrowserFirewallType type)
{
    const char *result = "unknown";

    switch (type)
    {
        case FIREWALL_TYPE_OPEN:
        {
            result = "open";
            break;
        }
        case FIREWALL_TYPE_SIMPLE:
        {
            result = "simple";
            break;
        }
        case FIREWALL_TYPE_STRICT:
        {
            result = "strict";
            break;
        }
        default:
        {
            break;
        }
    }

    return result;
}

// 0x8323B3C8
const char *TelemetryManagerImpl::GetOSVersion()
{
    const char *result = "unknown";

    // (Other platforms' code.)


































    return result;
}
// 0x8323B410
float TelemetryManagerImpl::GetFreeHardDriveSpace()
{
    float size = 0.0f;
    const float numBytesInGB = 1073741824.0f;

#if defined(EA_PLATFORM_XENON)
    XDEVICE_DATA data;


    if (XContentGetDeviceData(kHardDriveDeviceId, &data) == ERROR_SUCCESS)
    {

        __int64 bytes = data.ulDeviceFreeBytes;
        size = (float)bytes / numBytesInGB;
    }
#elif defined(EA_PLATFORM_WINDOWS)
    // PC: free space of the drive the game runs from.
    ULARGE_INTEGER freeBytes;
    if (GetDiskFreeSpaceExA(NULL, &freeBytes, NULL, NULL))
    {
        __int64 bytes = (__int64)freeBytes.QuadPart;
        size = (float)bytes / numBytesInGB;
    }
#endif

    // (Other platforms' code.)











    return size;
}
// 0x8323B4D0
bool TelemetryManagerImpl::UsingWireless()
{
    bool result = false;



    unsigned long res = XNetGetEthernetLinkStatus();

    result = ((res & XNET_ETHERNET_LINK_WIRELESS) == XNET_ETHERNET_LINK_WIRELESS);

    // (Other platforms' code.)








    return result;
}
// 0x8323B538
bool TelemetryManagerImpl::IsStaticIP()
{
    bool result = false;


    XNADDR xna;

    unsigned long status = XNetGetTitleXnAddr(&xna);
    result = ((status & XNET_GET_XNADDR_STATIC) == XNET_GET_XNADDR_STATIC);

    // (Other platforms' code.)







    return result;
}
// 0x8323B5C8
const char *TelemetryManagerImpl::GetEthernetSpeedString()
{
    const char *result = NULL;



    unsigned long res = XNetGetEthernetLinkStatus();

    if (res & XNET_ETHERNET_LINK_10MBPS)
    {
        result = "10BaseT";
    }
    else if (res & XNET_ETHERNET_LINK_10MBPS)  // binary bug, kept: 10 Mbps tested again (100MBPS meant), never true
    {
        result = "100BaseTX";
    }

    // (Other platforms' code.)























    return result;
}

// 0x8323B650
bool TelemetryManagerImpl::IsFullDuplex()
{
    bool result = false;



    unsigned long res = XNetGetEthernetLinkStatus();

    if (res & XNET_ETHERNET_LINK_FULL_DUPLEX)
    {
        result = true;
    }
    else if (res & XNET_ETHERNET_LINK_HALF_DUPLEX)
    {
        result = false;
    }

    // (Other platforms' code.)





















    return result;
}

// 0x8323B6D0
bool TelemetryManagerImpl::IsPPPoE()
{
    bool result = false;


    XNADDR xna;

    unsigned long status = XNetGetTitleXnAddr(&xna);
    result = ((status & XNET_GET_XNADDR_PPPOE) == XNET_GET_XNADDR_PPPOE);

    // (Other platforms' code.)









    return result;
}
int TelemetryManagerImpl::GetMTU()  // 0x8323B760
{
    int mtu = 1500;

    // (Other platforms' code.)










    return mtu;
}
// 0x8323B7A0
bool TelemetryManagerImpl::UsingProxyServer()
{
    bool result = false;

    // (Other platforms' code.)







    return result;

}
// 0x8323B7E0
bool TelemetryManagerImpl::IsWideScreen()
{
    bool result = false;


    XVIDEO_MODE videoMode;
    XGetVideoMode(&videoMode);

    result = (videoMode.fIsWideScreen != FALSE);

    // (Other platforms' code.)










    return result;
}
// 0x8323B868
const char *TelemetryManagerImpl::GetConsoleResolution()
{
    static char res[16];
    bool interlaced = true;
    int resolutionHeight = 480;



    XVIDEO_MODE videoMode;
    XGetVideoMode(&videoMode);

    resolutionHeight = videoMode.dwDisplayHeight;
    interlaced = (videoMode.fIsInterlaced != FALSE);

    // (Other platforms' code.)































    sprintf(res, "%d%c", resolutionHeight, interlaced ? 'i' : 'p');

    return res;
}
// 0x8323B938
const char *TelemetryManagerImpl::GetConsoleAudioSetting()
{
    const char *result = "Ana.Enabled";



#if defined(EA_PLATFORM_XENON)
    unsigned long audioConfig;
    if (XAudioGetSpeakerConfig(&audioConfig) == S_OK)
    {
        // Dolby Digital output, else analog.
        result = (audioConfig == XAUDIOSPEAKERCONFIG_DIGITAL_DOLBYDIGITAL) ? "Dig.Enabled" : "Ana.Enabled";
    }
#endif  // PC: reported as analog

    // (Other platforms' code.)















    return result;
}
// 0x8323B9E8
const char *TelemetryManagerImpl::GetConsoleLanguage()
{
    const char *result = "English";


    unsigned int language = XGetLanguage();

    switch (language)
    {
        case XC_LANGUAGE_ENGLISH:
        {
            result = "English";
            break;
        }
        case XC_LANGUAGE_JAPANESE:
        {
            result = "Japanese";
            break;
        }
        case XC_LANGUAGE_GERMAN:
        {
            result = "German";
            break;
        }
        case XC_LANGUAGE_FRENCH:
        {
            result = "French";
            break;
        }
        case XC_LANGUAGE_SPANISH:
        {
            result = "Spanish";
            break;
        }
        case XC_LANGUAGE_ITALIAN:
        {
            result = "Italian";
            break;
        }
        case XC_LANGUAGE_KOREAN:
        {
            result = "Korean";
            break;
        }
        case XC_LANGUAGE_TCHINESE:
        {
            result = "T.Chinese";
            break;
        }
        case XC_LANGUAGE_SCHINESE:
        {
            result = "S.Chinese";
            break;
        }
        case XC_LANGUAGE_PORTUGUESE:
        {
            result = "Portuguese";
            break;
        }
        case XC_LANGUAGE_POLISH:
        {
            result = "Polish";
            break;
        }
        case XC_LANGUAGE_RUSSIAN:
        {
            result = "Russian";
            break;
        }
        default:
        {
            result = "English";
            break;
        }
    }

    // (Other platforms' code.)































































































    return result;
}
// 0x8323BB78
void TelemetryManagerImpl::Log360FamilySettings()
{

    int localUserIndex = HubSingle::ConnInstance()->GetActiveUserIndex();

    char str[16] = "";

    BOOL result;

    if (XUserCheckPrivilege(localUserIndex, XPRIVILEGE_COMMUNICATIONS_FRIENDS_ONLY, &result) == ERROR_SUCCESS)
    {
        // (A string built in str was logged here once.)


        LogEvent('HDWR', 'SETT', result ? "Friends.yes" : "Friends.no");
    }

    if (XUserCheckPrivilege(localUserIndex, XPRIVILEGE_COMMUNICATIONS, &result) == ERROR_SUCCESS)
    {



        LogEvent('HDWR', 'SETT', result ? "Comm.everyone" : "Comm.blocked");
    }

    if (XUserCheckPrivilege(localUserIndex, XPRIVILEGE_PROFILE_VIEWING_FRIENDS_ONLY, &result) == ERROR_SUCCESS)
    {



        LogEvent('HDWR', 'SETT', result ? "Prof.friends" : "Prof.everyone");
    }

    if (XUserCheckPrivilege(localUserIndex, XPRIVILEGE_PRESENCE, &result) == ERROR_SUCCESS)
    {



        LogEvent('HDWR', 'SETT', result ? "Stat.everyone" : "Stat.blocked");
    }

    if (XUserCheckPrivilege(localUserIndex, XPRIVILEGE_MULTIPLAYER_SESSIONS, &result) == ERROR_SUCCESS)
    {



        LogEvent('HDWR', 'SETT', result ? "onl.games.yes" : "onl.games.no");
    }

    if (XUserCheckPrivilege(localUserIndex, XPRIVILEGE_USER_CREATED_CONTENT, &result) == ERROR_SUCCESS)
    {



        LogEvent('HDWR', 'SETT', result ? "usr.cnt.yes" : "usr.cnt.no");
    }

    if (XUserCheckPrivilege(localUserIndex, XPRIVILEGE_PURCHASE_CONTENT, &result) == ERROR_SUCCESS)
    {



        LogEvent('HDWR', 'SETT', result ? "purch.yes" : "purch.no");
    }

    // (Other platforms' code.)




}
// 0x8323BF08
int TelemetryHelperLogEvent(unsigned int module, unsigned int group, const char *telemetryEvent)
{
    ServiceHubImpl *sh = ServiceHubImpl::Instance();
    TelemetryManagerImpl *telemetryMgr = static_cast<TelemetryManagerImpl *>(sh->GetTelemetryManagerBase());
    if (telemetryMgr != NULL)
    {
        // (Other platforms' code.)


        return telemetryMgr->LogEvent(module, group, telemetryEvent);
    }

    return -1;
}
// 0x8323BF98
int TelemetryHelperLogIntEvent(unsigned int module, unsigned int group, int telemetryEvent)
{
    ServiceHubImpl *sh = ServiceHubImpl::Instance();
    TelemetryManagerImpl *telemetryMgr = static_cast<TelemetryManagerImpl *>(sh->GetTelemetryManagerBase());
    if (telemetryMgr != NULL)
    {
        // (Other platforms' code.)


        return telemetryMgr->LogIntEvent(module, group, telemetryEvent);
    }

    return -1;
}
// 0x8323C018
int TelemetryHelperLogFloatEvent(unsigned int module, unsigned int group, float telemetryEvent)
{
    ServiceHubImpl *sh = ServiceHubImpl::Instance();
    TelemetryManagerImpl *telemetryMgr = static_cast<TelemetryManagerImpl *>(sh->GetTelemetryManagerBase());
    if (telemetryMgr != NULL)
    {
        // (Other platforms' code.)


        return telemetryMgr->LogFloatEvent(module, group, telemetryEvent);
    }

    return -1;
}

} // namespace Fesl
