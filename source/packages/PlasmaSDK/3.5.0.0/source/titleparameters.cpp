// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl title parameters (TitleParametersImpl and its parts) and the service and manager registration handlers.

#include "fesl/accountservice.h"
#include "fesl/blobservice.h"
#include "fesl/chunkservice.h"
#include "fesl/debug.h"
#include "fesl/extensiblemessageservice.h"
#include "fesl/feedbackservice.h"
#include "fesl/findplayerservice.h"
#include "fesl/gamesummaryservice.h"
#include "fesl/httpfileservice.h"
#include "fesl/presenceservice.h"
#include "fesl/internal/servicehubimpl.h"
#include "fesl/internal/titleparametersimpl.h"
#include "fesl/achievementmanager/achievementmanager.h"
#include "fesl/associationmanager/associationmanager.h"
#include "fesl/communicator/plasmausermanager.h"
#include "fesl/internal/achievementservice.h"
#include "fesl/internal/associationservice.h"
#include "fesl/internal/connectservice.h"
Fesl::TitleParameters *Fesl::TitleParameters::GetPC(const char *sku, const char *clientVersion, const char *clientString, int feslPort, ServerInfo::FeslEnvironment env)  // 0x8323FC40
{
    if (TitleParametersImpl::Instance() == NULL)
        TitleParametersImpl::CreateInstance();

    TitleParametersImpl *impl = TitleParametersImpl::Instance();
    impl->Init(sku, clientVersion, clientString, feslPort, env);
    return impl;
}

// The title parameters of an Xbox 360 title (made on first use).
// 0x8323FCC0
Fesl::TitleParameters *Fesl::TitleParameters::GetXb360(const char *sku, const char *clientVersion, unsigned int xb360TitleId, const char *clientString, int feslPort, ServerInfo::FeslEnvironment env)
{
    if (TitleParametersImpl::Instance() == NULL)
        TitleParametersImpl::CreateInstance();

    TitleParametersImpl *impl = TitleParametersImpl::Instance();
    impl->Init(sku, clientVersion, clientString, feslPort, env);
    impl->GetTitleInfo()->SetXb360TitleId(xb360TitleId);
    return impl;
}

// The title parameters of a PS3 title (made on first use).
// 0x8323FD80
Fesl::TitleParameters *Fesl::TitleParameters::GetPS3(const char *sku, const char *clientVersion, const char *ps3TitleId, const char *ps3CommunicationId, const char *ps3SPID, const char *clientString, int feslPort, ServerInfo::FeslEnvironment env)
{
    if (TitleParametersImpl::Instance() == NULL)
        TitleParametersImpl::CreateInstance();

    TitleParametersImpl *impl = TitleParametersImpl::Instance();
    impl->Init(sku, clientVersion, clientString, feslPort, env);
    TitleInfo *titleInfo = impl->GetTitleInfo();
    titleInfo->SetPS3TitleId(ps3TitleId);
    titleInfo->SetPS3CommunicationId(ps3CommunicationId);
    titleInfo->SetPS3SPID(ps3SPID);
    return impl;
}

#include "fesl/rankingservice.h"
#include "fesl/recordservice.h"
#include "fesl/internal/util.h"
#include <string.h>
namespace Fesl {
TitleParametersImpl *TitleParametersImpl::gInstance;
void TitleParametersImpl::CreateInstance()  // 0x8323FE80
{
    AllocNamePusher tempMemPusher("TitleParametersImpl::CreateInstance");
    FESL_ASSERT(gInstance == NULL);
    if (gInstance == NULL)
        gInstance = new TitleParametersImpl();
}
// 0x8323FF98
void TitleParametersImpl::DestroyInstance()
{
    delete gInstance;
    gInstance = NULL;
}
/// Sets every part to its defaults for the given title and server.
// 0x83240028
void TitleParametersImpl::Init(const char *sku, const char *clientVersion, const char *clientString, int feslPort, ServerInfo::FeslEnvironment env)
{
    mTitleInfo.Init(clientVersion, sku);
    mServerInfo.Init(clientString, feslPort, env);
    mFrameworkParameters.Init();
    mServiceRegistrar.Init();
    mAchievementParams.Init();
    mClubParams.Init();
    mGameManagerParams.Init();
}

/// Writes every setting to the debug log under msg.
// 0x832400C8
void TitleParametersImpl::WriteToLog(const char *msg)
{
    Debug *dbg = Debug::Instance();
    dbg->Logf(0, "\n%s\n", msg);
    dbg->Log("---------------------------------------\n");
    mServerInfo.WriteToLog();
    dbg->Log("\n");
    mTitleInfo.WriteToLog();
    dbg->Log("\n");
    mFrameworkParameters.WriteToLog();

    dbg->Log("\n");
    mServiceRegistrar.WriteToLog();

    dbg->Log("\n");
    mAchievementParams.WriteToLog();

    dbg->Log("\n");
    mClubParams.WriteToLog();

    dbg->Log("\n");
    mGameManagerParams.WriteToLog();

    dbg->Log("---------------------------------------\n");
}
} // namespace Fesl
#include "fesl/telemetrymanager.h"
#include "fesl/communicator/communicator.h"
#include "fesl/clubmanager/clubmanager.h"
#include "fesl/internal/clubservice.h"
namespace Fesl {
void TitleInfoImpl::Init(const char *clientVersion, const char *sku)  // 0x83240280
{
    SetClientVersion(clientVersion);
    SetSKU(sku);

    // Console ids: none until set.
    mXb360TitleId = 0;
    mPS3TitleId[0] = '\0';
    mPS3SPID[0] = '\0';
    mPS3CommunicationId[0] = '\0';


    mPlatformOverride = GetDefaultPlatformOverride();
}
/// The platform this build runs on.
// 0x83240320
TitleInfo::FeslPlatformOverride TitleInfoImpl::GetDefaultPlatformOverride() const
{
    // (Other platforms' code.)


    return FESL_PLATFORM_XB360;






}
// 0x83240350
const char *TitleInfoImpl::GetPlatformOverrideString(const TitleInfo::FeslPlatformOverride override)
{
    switch (override)
    {
        case FESL_PLATFORM_PC:
            return "PC";
        case FESL_PLATFORM_PS3:
            return "PS3";
        case FESL_PLATFORM_XB360:
            return "XBOX360";
        default:
            FESL_ASSERT(false && "Warning: Unknown Platform: defaulting to PC");
            return "PC";
    }
}
// 0x83240440
void TitleInfoImpl::WriteToLog()
{
    Debug *dbg = Debug::Instance();
    dbg->Log("  TitleInfo:\n");
    dbg->Logf(0, "\tclientVersion: \"%s\"\n", mClientVersion);
    dbg->Logf(0, "\tSKU: \"%s\"\n", mSKU);

    const char *currentOverride = GetPlatformOverrideString();
    const char *actualPlatform = GetPlatformOverrideString(GetDefaultPlatformOverride());
    dbg->Logf(0, "\tplatformOverride: \"%s\"  (Actual Platform: \"%s\")\n", currentOverride, actualPlatform);

    dbg->Logf(0, "\t360TitleId: %d (0x%x)\n", mXb360TitleId, mXb360TitleId);
    dbg->Logf(0, "\tPS3TitleId: \"%s\"\n", mPS3TitleId);
    dbg->Logf(0, "\tPS3CommunicationId: \"%s\"\n", mPS3CommunicationId);

    dbg->Logf(0, "\tPS3SPID: \"%s\"\n", mPS3SPID);
}

// Xbox LIVE service ids of the FESL secure gateways (production, fesl-alpha, fesl-dev).
enum { kXb360FeslServiceIdProd = 0x45410004, kXb360FeslServiceIdFeslAlpha = 0x45410002, kXb360FeslServiceIdFeslDev = 0x45410001 };



void ServerInfoImpl::Init(const char *clientString, int feslPort, ServerInfo::FeslEnvironment environment)  // 0x832405F8
{
    mFeslPort = feslPort;

    // SSL is off on this platform (SetSSLDisabledOverride is ignored).
    mDisableSSL = true;




    SetClientString(clientString);
    mClientType[0] = '\0';
    SetFeslEnvironmentOverride(environment);

    // No overrides.
    mFeslHostOverride[0] = '\0';
    mMessengerHostOverride[0] = '\0';
    mTheaterHostOverride[0] = '\0';

    mMessengerPortOverride = 0;
    mTheaterPortOverride = 0;
}

// 0x832406C0
void ServerInfoImpl::SetFeslConnectionOverride(const char *host, int port)
{
    mFeslPort = port;
    Utilities::StringCopy(mFeslHostOverride, sizeof(mFeslHostOverride), host);
}
// 0x83240708
void ServerInfoImpl::SetMessengerConnectionOverride(const char *host, int port)
{
    mMessengerPortOverride = port;
    Utilities::StringCopy(mMessengerHostOverride, sizeof(mMessengerHostOverride), host);
}
// 0x83240750
void ServerInfoImpl::SetTheaterConnectionOverride(const char *host, int port)
{
    mTheaterPortOverride = port;
    Utilities::StringCopy(mTheaterHostOverride, sizeof(mTheaterHostOverride), host);
}
/// Sets the environment and the Xbox 360 service id of its FESL secure gateway.
// 0x83240798
void ServerInfoImpl::SetFeslEnvironmentOverride(ServerInfo::FeslEnvironment environment)
{
    mFeslEnvironment = environment;

    switch (mFeslEnvironment)
    {
        case FESL_ENVIRONMENT_STEST:
        case FESL_ENVIRONMENT_PROD:
        case FESL_ENVIRONMENT_INTERNAL_SCERT:
            mXb360FeslServiceId = kXb360FeslServiceIdProd;
            break;

        case FESL_ENVIRONMENT_INTERNAL_FESL_ALPHA:
            mXb360FeslServiceId = kXb360FeslServiceIdFeslAlpha;
            break;

        case FESL_ENVIRONMENT_INTERNAL_FESL_DEV:
            mXb360FeslServiceId = kXb360FeslServiceIdFeslDev;
            break;

        case FESL_ENVIRONMENT_INTERNAL_ALPHA:
        case FESL_ENVIRONMENT_INTERNAL_BETA:
            FESL_VERIFY(false && "Warning: Neither Alpha or Beta have had their SGs setup yet.  Xb360FeslServiceId set to zero.");
            mXb360FeslServiceId = 0;
            break;

        default:
            FESL_ASSERT(false && "Error: Unknown Fesl Environment Enumeration -- Setting Xb360FeslServiceId to zero!");
            mXb360FeslServiceId = 0;
    }
}

/// The environment's host name part ("" for production).
// 0x83240920
const char *ServerInfoImpl::GetFeslEnvironmentString() const
{
    switch (mFeslEnvironment)
    {
        case FESL_ENVIRONMENT_PROD:
            return "";
        case FESL_ENVIRONMENT_STEST:
            return "stest";
        case FESL_ENVIRONMENT_INTERNAL_FESL_ALPHA:
            return "fesl-alpha";
        case FESL_ENVIRONMENT_INTERNAL_FESL_DEV:
            return "fesl-dev";
        case FESL_ENVIRONMENT_INTERNAL_ALPHA:
            return "alpha";
        case FESL_ENVIRONMENT_INTERNAL_BETA:
            return "beta";
        case FESL_ENVIRONMENT_INTERNAL_SCERT:
            return "scert";
        default:

            FESL_ASSERT(false && "Error: Unknown Fesl Environment Enumeration, defaulting to prod!");
            return "";
    }
}
// 0x83240A50
void ServerInfoImpl::SetSSLDisabledOverride(bool disabled)
{

    FESL_ASSERT(false && "Warning: SetSSLDisabledOverride is ignored on Xenon.  You probably want OPTION_XB360_NETWORK_BYPASS_SECURITY.");



}
// 0x83240AD0
bool ServerInfoImpl::GetSSLDisabledOverride() const
{
    return mDisableSSL;
}

// 0x83240B00
void ServerInfoImpl::WriteToLog()
{
    Debug *dbg = Debug::Instance();
    dbg->Log("  ServerInfo:\n");
    dbg->Logf(0, "\tclientString: \"%s\"\n", mClientString);
    dbg->Logf(0, "\tfeslPort: %d\n", mFeslPort);
    dbg->Logf(0, "\tenvironment: \"%s\"\n", GetFeslEnvironmentString());
    dbg->Logf(0, "\t360FeslServiceId: %d (0x%x)\n", mXb360FeslServiceId, mXb360FeslServiceId);

    dbg->Logf(0, "\tFeslHostOverride: \"%s\"\n", mFeslHostOverride);

    dbg->Logf(0, "\tMessengerHostOverride: \"%s\"\n", mMessengerHostOverride);
    if (mMessengerPortOverride != 0)
        dbg->Logf(0, "\tMessengerPortOverride: %d\n", mMessengerPortOverride);
    else
        dbg->Log("\tMessengerPortOverride: NONE\n");

    dbg->Logf(0, "\tTheaterHostOverride: \"%s\"\n", mTheaterHostOverride);
    if (mTheaterPortOverride != 0)
        dbg->Logf(0, "\tTheaterPortOverride: %d\n", mTheaterPortOverride);
    else
        dbg->Log("\tTheaterPortOverride: NONE\n");

    const char *sslString = mDisableSSL ? "Disabled" : "Enabled";
    dbg->Logf(0, "\tSSL: %s\n", sslString);
}

// FrameworkParametersImpl



// 0x83240DB8
void FrameworkParametersImpl::Init()
{
    mOptions = OPTION_DEFAULT;
    SetPS3SysutilCallback(true, 3);

    mPacketFragmentationSize = 8096;
    mDefaultMaxSimultaneousTxnCount = 32;
    mMaxNumTelemetryEvents = 1024;

    mVoipCodec = VOIP_CODEC_DEFAULT;

    mMaxActiveNpIdLookups = 4;
    mNpIdLookupThreadPrio = 0;
}
// 0x83240E50
void FrameworkParametersImpl::SetPS3SysutilCallback(bool autoRegisterCB, int slot)
{
    mPS3AutoRegisterSysutilCB = autoRegisterCB;
    mPS3SysutilCallbackSlot = slot;
}
// 0x83240E90
void FrameworkParametersImpl::SetNetworkAdapter(const InternetAddress *adapterAddress)
{
    mInternetAddress = *adapterAddress;
}
// 0x83240EC8
void FrameworkParametersImpl::WriteToLog()
{
    Debug *dbg = Debug::Instance();
    dbg->Log("  FrameworkParameters:\n");

    dbg->Logf(0, "\tOptions: %d  (0x%x):\n", mOptions, mOptions);
    dbg->Logf(0, "\t\tOPTION_DIRTYSOCK_NO_AUTO_INIT: %s\n", (mOptions & OPTION_DIRTYSOCK_NO_AUTO_INIT) ? "YES" : "NO");
    dbg->Logf(0, "\t\tOPTION_DIRTYSOCK_NO_AUTO_IDLE: %s\n", (mOptions & OPTION_DIRTYSOCK_NO_AUTO_IDLE) ? "YES" : "NO");
    dbg->Logf(0, "\t\tOPTION_XB360_NETWORK_BYPASS_SECURITY: %s\n", (mOptions & OPTION_XB360_NETWORK_BYPASS_SECURITY) ? "YES" : "NO");
    dbg->Logf(0, "\t\tOPTION_XB360_NETWORK_USE_SYSTEM_LINK: %s\n", (mOptions & OPTION_XB360_NETWORK_USE_SYSTEM_LINK) ? "YES" : "NO");
    dbg->Logf(0, "\t\tOPTION_DIRTYSOCK_NO_CAPTURE_DEBUG_OUTPUT: %s\n", (mOptions & OPTION_DIRTYSOCK_NO_CAPTURE_DEBUG_OUTPUT) ? "YES" : "NO");

    dbg->Logf(0, "\t PS3AutoRegisterSystuilCB: %s\n", mPS3AutoRegisterSysutilCB ? "YES" : "NO");
    if (mPS3AutoRegisterSysutilCB)
        dbg->Logf(0, "\t   PS3SysutilCallbackSlot: %d\n", mPS3SysutilCallbackSlot);
    else
        dbg->Logf(0, "\t   PS3SysutilCallbackSlot: %d (IGNORED)\n", mPS3SysutilCallbackSlot);

    dbg->Logf(0, "\tPacketFragmentationSize: %d bytes\n", mPacketFragmentationSize);
    dbg->Logf(0, "\tMaxTelemetryEvents: %d events\n", mMaxNumTelemetryEvents);
    dbg->Logf(0, "\tMaxDefaultSimultaneousTxnCount: %d\n", mDefaultMaxSimultaneousTxnCount);
    // Binary bug, kept: the next two formats have no %d, so the values are not shown.
    dbg->Logf(0, "\tMaxActiveNpIdLookups: ", mMaxActiveNpIdLookups);
    dbg->Logf(0, "\tNpIdLookupThreadPrio: ", mNpIdLookupThreadPrio);
}
} // namespace Fesl
#include "fesl/gamebrowser/gamebrowser.h"
#include "fesl/gamemanager/gamemanager.h"
#include "fesl/internal/playnowservice.h"
#include "fesl/playgroupmanager/playgroupmanager.h"
namespace Fesl {
void AchievementManagerParametersImpl::Init()  // 0x832412C0
{
    mOfflineAwardIdTuples = NULL;
    mOfflineAwardIdTuplesCount = 0;
}

// 0x832412F8
void AchievementManagerParametersImpl::SetOfflineAwardIdTuples(const OfflineAwardIdTuple *const tuples, unsigned int tupleCount)
{
    mOfflineAwardIdTuples = tuples;
    mOfflineAwardIdTuplesCount = tupleCount;
}
// 0x83241338
void AchievementManagerParametersImpl::WriteToLog() const
{
    Debug *dbg = Debug::Instance();
    dbg->Log("  AchievementManagerParameters:\n");

    dbg->Logf(0, "\tOfflineAwardIds: (%d total)\n", mOfflineAwardIdTuplesCount);

    for (unsigned int i = 0; i < mOfflineAwardIdTuplesCount; i++)
        dbg->Logf(0, "\t  Achievement #%d  - (Group: %s)(Id: %s)(Xbox360Id: %i [0x%x])\n",
            i,
            mOfflineAwardIdTuples[i].GetGroupId(), mOfflineAwardIdTuples[i].GetAchievementId(),
            mOfflineAwardIdTuples[i].GetXbox360Id(), mOfflineAwardIdTuples[i].GetXbox360Id());

}

/// Size of each club or member attribute name ClubManagerParametersImpl keeps.
enum { kClubAttributeNameSize = 64 };

// 0x83241488
void ClubManagerParametersImpl::Init()
{
    mClubAttributeNameCount = 0;
    mClubAttributeNames = NULL;
    mMemberAttributeNameCount = 0;
    mMemberAttributeNames = NULL;
    mMaxMyClubCount = 1;
}
// 0x832414E8
void ClubManagerParametersImpl::SetClubAttributeNames(const char **const attributeNames, unsigned int numNames)
{
    if ((mClubAttributeNames != NULL) && (numNames != mClubAttributeNameCount))
    {
        AllocatorImpl::InternalInstance()->Free(mClubAttributeNames, ALLOCATION_TYPE_DEFAULT);
        mClubAttributeNames = NULL;
    }

    if ((attributeNames != NULL) && (numNames > 0))
    {
        mClubAttributeNames = (char **)AllocatorImpl::InternalInstance()->Alloc(numNames * sizeof(char *) + numNames * kClubAttributeNameSize, ALLOCATION_TYPE_DEFAULT);
        for (unsigned int i = 0; i < numNames; i++)
        {
            mClubAttributeNames[i] = (char *)(mClubAttributeNames + numNames) + i * kClubAttributeNameSize;
            Utilities::StringCopy(mClubAttributeNames[i], kClubAttributeNameSize, attributeNames[i]);
        }
    }
    else
        mClubAttributeNames = NULL;

    mClubAttributeNameCount = numNames;
}
// 0x83241688
void ClubManagerParametersImpl::SetMemberAttributeNames(const char **const attributeNames, unsigned int numNames)
{
    if ((mMemberAttributeNames != NULL) && (numNames != mMemberAttributeNameCount))
    {
        AllocatorImpl::InternalInstance()->Free(mMemberAttributeNames, ALLOCATION_TYPE_DEFAULT);
        mMemberAttributeNames = NULL;
    }

    if ((attributeNames != NULL) && (numNames > 0))
    {
        mMemberAttributeNames = (char **)AllocatorImpl::InternalInstance()->Alloc(numNames * sizeof(char *) + numNames * kClubAttributeNameSize, ALLOCATION_TYPE_DEFAULT);
        for (unsigned int i = 0; i < numNames; i++)
        {
            mMemberAttributeNames[i] = (char *)(mMemberAttributeNames + numNames) + i * kClubAttributeNameSize;
            Utilities::StringCopy(mMemberAttributeNames[i], kClubAttributeNameSize, attributeNames[i]);
        }
    }
    else
        mMemberAttributeNames = NULL;

    mMemberAttributeNameCount = numNames;
}
// 0x83241828
void ClubManagerParametersImpl::WriteToLog() const
{
    Debug *dbg = Debug::Instance();
    dbg->Log("  ClubManagerParameters:\n");
    unsigned int i;
    dbg->Logf(0, "\tmaxMyClubCount %d\n", mMaxMyClubCount);

    dbg->Logf(0, "\tclubAttributeCount: %d\n", mClubAttributeNameCount);

    for (i = 0; i < mClubAttributeNameCount; i++)
    {
        dbg->Logf(0, "\t\t%d) clubAttribute Name: \"%s\"\n", i, mClubAttributeNames[i]);
    }

    dbg->Logf(0, "\tclubMemberAttributeCount: %d\n", mMemberAttributeNameCount);
    for (i = 0; i < mMemberAttributeNameCount; i++)
        dbg->Logf(0, "\t\t%d) clubMemberAttribute Name: \"%s\"\n",
            i, mMemberAttributeNames[i]);

}
// 0x832419E0
ClubManagerParametersImpl::~ClubManagerParametersImpl()
{
    if (mClubAttributeNames != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mClubAttributeNames, ALLOCATION_TYPE_DEFAULT);
        mClubAttributeNames = NULL;
    }
    if (mMemberAttributeNames != NULL)
    {
        AllocatorImpl::InternalInstance()->Free(mMemberAttributeNames, ALLOCATION_TYPE_DEFAULT);
        mMemberAttributeNames = NULL;
    }
}

} // namespace Fesl

// The game browser's LAN broadcast port (GameManagerParametersImpl::Init).
static unsigned short GAMEBROWSER_DEFAULT_LAN_BROADCAST_PORT = 9999;

namespace Fesl {
// 0x83241AB8
void GameManagerParametersImpl::Init()
{
    mOptions = 0;
    mDemanglerType = GAMEMANAGER_DEMANGLER_TYPE_SIMPLE;


    mLanBroadcastPort = GAMEBROWSER_DEFAULT_LAN_BROADCAST_PORT;
    mXb360DedicatedServerType = XB360_DEDICATED_SERVER_TYPE_NONE;

    mGameNetworkTimeoutMS = 10000;

    mMaxPossibleGamePlayers = 32;
    mGameReservationTimeoutSecs = 60;

    // Attribute limits: count, key length, value length.

    SetGameBaseAttributeLimits(16, 32, 128);
    SetGameDetailedAttributeLimits(8, 32, 128);
    SetPlayerAttributeLimits(8, 32, 128);

    SetGameNetworkQueueLength(32, 32);



    mGameListenPort = 1000;

    // (Other platforms' code.)








}

// 0x83241BD0
void GameManagerParametersImpl::SetDisableTunnelingOverride(bool disabled)
{
    if (disabled)
        mOptions |= OPTION_DISABLE_TUNNELING;
    else
        mOptions &= ~OPTION_DISABLE_TUNNELING;
}

// 0x83241C30
void GameManagerParametersImpl::SetEnableUnsafeGamePacketDelivery(bool enabled)
{
    if (enabled)
        mOptions |= OPTION_ALLOW_UNSAFE_GAME_PACKET_DELIVERY;
    else
        mOptions &= ~OPTION_ALLOW_UNSAFE_GAME_PACKET_DELIVERY;
}

// 0x83241C90
void GameManagerParametersImpl::SetUnsecureChannelEnabled(bool enabled)
{
    if (enabled)
        mOptions |= OPTION_ENABLE_UNSECURE_CHANNEL;
    else
        mOptions &= ~OPTION_ENABLE_UNSECURE_CHANNEL;
}

void GameManagerParametersImpl::SetGameNetworkQueueLength(int numIncomingPackets, int numOutgoingPackets)  // 0x83241CF0
{
    mNetworkQueueIncomingLength = numIncomingPackets;
    mNetworkQueueOutgoingLength = numOutgoingPackets;
}

void GameManagerParametersImpl::GetGameNetworkQueueLength(int &numIncomingPackets, int &numOutgoingPackets) const  // 0x83241D30
{
    numIncomingPackets = mNetworkQueueIncomingLength;
    numOutgoingPackets = mNetworkQueueOutgoingLength;
}

void GameManagerParametersImpl::SetGameBaseAttributeLimits(int attribCount, int attribMaxKeyLength, int attribMaxValueLength)  // 0x83241D78
{
    mGameBaseAttribMaxKeyLength = attribMaxKeyLength;
    mGameBaseAttribMaxValueLength = attribMaxValueLength;
    mGameBaseAttribCount = attribCount;
}

void GameManagerParametersImpl::GetGameBaseAttributeLimits(int &attribCount, int &attribMaxKeyLength, int &attribMaxValueLength) const  // 0x83241DC8
{
    attribCount = mGameBaseAttribCount;
    attribMaxKeyLength = mGameBaseAttribMaxKeyLength;
    attribMaxValueLength = mGameBaseAttribMaxValueLength;
}

void GameManagerParametersImpl::SetGameDetailedAttributeLimits(int attribCount, int attribMaxKeyLength, int attribMaxValueLength)  // 0x83241E28
{
    mGameDetailedAttribMaxKeyLength = attribMaxKeyLength;
    mGameDetailedAttribMaxValueLength = attribMaxValueLength;
    mGameDetailedAttribCount = attribCount;
}

void GameManagerParametersImpl::GetGameDetailedAttributeLimits(int &attribCount, int &attribMaxKeyLength, int &attribMaxValueLength) const  // 0x83241E78
{
    attribCount = mGameDetailedAttribCount;
    attribMaxKeyLength = mGameDetailedAttribMaxKeyLength;
    attribMaxValueLength = mGameDetailedAttribMaxValueLength;
}

void GameManagerParametersImpl::SetPlayerAttributeLimits(int attribCount, int attribMaxKeyLength, int attribMaxValueLength)  // 0x83241ED8
{
    mPlayerAttribMaxKeyLength = attribMaxKeyLength;
    mPlayerAttribMaxValueLength = attribMaxValueLength;
    mPlayerAttribCount = attribCount;
}

void GameManagerParametersImpl::GetPlayerAttributeLimits(int &attribCount, int &attribMaxKeyLength, int &attribMaxValueLength) const  // 0x83241F28
{
    attribCount = mPlayerAttribCount;
    attribMaxKeyLength = mPlayerAttribMaxKeyLength;
    attribMaxValueLength = mPlayerAttribMaxValueLength;
}
// 0x83241F88
void GameManagerParametersImpl::SetMaxPossibleGamePlayerCount(int maxPlayers)
{

    FESL_ASSERT(maxPlayers <= 256 && "Error: Cannot create Xenon Games with > 256 players!");

    mMaxPossibleGamePlayers = maxPlayers;
}

// 0x83242028
void GameManagerParametersImpl::WriteToLog()
{
    Debug *dbg = Debug::Instance();
    dbg->Log("  GameManagerParameters:\n");

    dbg->Logf(0, "\tgameListenPort %d\n", mGameListenPort);
    dbg->Logf(0, "\tLanBroadcastPort %d\n", mLanBroadcastPort);
    dbg->Logf(0, "\tGameNetworkTimeoutMS %d\n", mGameNetworkTimeoutMS);
    dbg->Logf(0, "\tGameReservationTimeoutSecs %d\n", mGameReservationTimeoutSecs);
    dbg->Logf(0, "\tMaxGamePlayers %d\n", mMaxPossibleGamePlayers);

    dbg->Logf(0, "\tTunneling Disabled: %s\n", GetDisableTunnelingOverride() ? "YES" : "NO");
    dbg->Logf(0, "\tUnsafe GamePacket Delivery Enabled: %s\n", GetEnableUnsafeGamePacketDelivery() ? "YES" : "NO");
    dbg->Logf(0, "\tUnsecure Channel Enabled: %s\n", GetUnsecureChannelEnabled() ? "YES" : "NO");

    const char *demanglerString;

    switch (mDemanglerType)
    {
        case GAMEMANAGER_DEMANGLER_TYPE_NONE:
            demanglerString = "GAMEMANAGER_DEMANGLER_TYPE_NONE";
            break;
        case GAMEMANAGER_DEMANGLER_TYPE_SIMPLE:
            demanglerString = "GAMEMANAGER_DEMANGLER_TYPE_SIMPLE";
            break;
        default:
            FESL_ASSERT(false && "Unknown demangler type.");
            demanglerString = "SDK ERROR: unknown type";
            break;
    }
    dbg->Logf(0, "\tDemanglerType: %s\n", demanglerString);

    const char *dedicatedServerString;

    switch (mXb360DedicatedServerType)
    {
        case XB360_DEDICATED_SERVER_TYPE_NONE:
            dedicatedServerString = "XBOX_360_DEDICATED_SERVER_TYPE_NONE";
            break;
        case XB360_DEDICATED_SERVER_TYPE_UNSECURE:
            dedicatedServerString = "XBOX_360_DEDICATED_SERVER_TYPE_UNSECURE";
            break;
        case XB360_DEDICATED_SERVER_TYPE_SG:
            dedicatedServerString = "XBOX_360_DEDICATED_SERVER_TYPE_SG";
            break;
        case XB360_DEDICATED_SERVER_TYPE_XLSP:
            dedicatedServerString = "XBOX_360_DEDICATED_SERVER_TYPE_XLSP";
            break;
        default:
            FESL_ASSERT(false && "Unknown 360 dedicated server type.");
            dedicatedServerString = "SDK ERROR: unknown type";
            break;
    }
    dbg->Logf(0, "\t360DedicatedServerType: %s\n", dedicatedServerString);

    dbg->Logf(0, "\tNetworkQueueIncomingLength %d\n", mNetworkQueueIncomingLength);
    dbg->Logf(0, "\tNetworkQueueOutgoingLength %d\n", mNetworkQueueOutgoingLength);

    dbg->Logf(0, "\tGameBaseAttribs: maxAttribCount: %d,  maxKeyLen: %d,  maxValueLen: %d\n",
        mGameBaseAttribCount, mGameBaseAttribMaxKeyLength,
        mGameBaseAttribMaxValueLength);
    dbg->Logf(0, "\tGameDetailedAttribs: maxAttribCount: %d,  maxKeyLen: %d,  maxValueLen: %d\n",
        mGameDetailedAttribCount, mGameDetailedAttribMaxKeyLength,
        mGameDetailedAttribMaxValueLength);
    dbg->Logf(0, "\tPlayerAttribs: maxAttribCount: %d,  maxKeyLen: %d,  maxValueLen: %d\n",
        mPlayerAttribCount, mPlayerAttribMaxKeyLength,
        mPlayerAttribMaxValueLength);

    // (Other platforms' code.)




}

// ServiceRegistrarImpl



// 0x83242580
ServiceRegistrarImpl::ServiceRegistrarImpl() : ServiceRegistrar()
{
    mInitHead = NULL;
    mInitTail = NULL;
    mConnectHead = NULL;
    mConnectTail = NULL;
}
// 0x832425F8
ServiceRegistrarImpl::~ServiceRegistrarImpl()
{
    ClearLists();
}
// 0x83242638
void ServiceRegistrarImpl::ClearLists()
{
    ServiceRegistrationHandler *itrNext, *itr = mInitHead;
    while (itr != NULL)
    {
        itrNext = itr->GetNext();
        delete itr;
        itr = itrNext;
    }

    itr = mConnectHead;
    while (itr != NULL)
    {
        itrNext = itr->GetNext();
        delete itr;
        itr = itrNext;
    }

    mInitHead = NULL;
    mInitTail = NULL;
    mConnectHead = NULL;
    mConnectTail = NULL;
}
/// Starts over with only the required services registered.
// 0x83242798
void ServiceRegistrarImpl::Init()
{
    ClearLists();
    RegisterRequiredServices();
}
/// Appends a handler to the init-time list; a handler whose service is registered already is deleted.
// 0x832427C8
void ServiceRegistrarImpl::AddInitRegistrationHandler(ServiceRegistrationHandler *handler)
{
    if (mInitHead == NULL)
    {
        mInitHead = mInitTail = handler;
    }
    else
    {

        ServiceRegistrationHandler *itr = mInitHead;
        while (itr != NULL)
        {
            if (strcmp(itr->GetServiceName(), handler->GetServiceName()) == 0)
            {
                // Registered already.
                delete handler;
                return;
            }
            itr = itr->GetNext();
        }

        mInitTail->SetNext(handler);
        handler->SetPrevious(mInitTail);
        mInitTail = handler;
    }
}
// 0x83242920
void ServiceRegistrarImpl::AddConnectRegistrationHandler(ServiceRegistrationHandler *handler)
{
    if (mConnectHead == NULL)
    {
        mConnectHead = mConnectTail = handler;
    }
    else
    {
        ServiceRegistrationHandler *itr = mConnectHead;
        while (itr != NULL)
        {
            if (strcmp(itr->GetServiceName(), handler->GetServiceName()) == 0)
            {
                // Registered already.
                delete handler;
                return;
            }
            itr = itr->GetNext();
        }

        mConnectTail->SetNext(handler);
        handler->SetPrevious(mConnectTail);
        mConnectTail = handler;
    }
}

void ServiceRegistrarImpl::ExecuteInitAllocations()  // 0x83242A78
{
    ServiceRegistrationHandler *itr = mInitHead;
    while (itr != NULL)
    {
        itr->AllocateServices();
        itr = itr->GetNext();
    }
}
// 0x83242AE8
void ServiceRegistrarImpl::ExecuteInitDeallocations()
{

    ServiceRegistrationHandler *itr = mInitTail;
    while (itr != NULL)
    {
        itr->DeallocateServices();
        itr = itr->GetPrevious();
    }
}
// 0x83242B58
void ServiceRegistrarImpl::ExecuteConnectAllocations()
{
    ServiceRegistrationHandler *itr = mConnectHead;
    while (itr != NULL)
    {
        itr->AllocateServices();
        itr = itr->GetNext();
    }
}
// 0x83242BC8
void ServiceRegistrarImpl::ExecuteConnectDeallocations()
{
    ServiceRegistrationHandler *itr = mConnectTail;
    while (itr != NULL)
    {
        itr->DeallocateServices();
        itr = itr->GetPrevious();
    }
}
// 0x83242C38
void ServiceRegistrarImpl::WriteToLog()
{

    Debug *dbg = Debug::Instance();
    dbg->Log("  ServiceRegistrar's Registered Services/Managers:\n");

    ServiceRegistrationHandler *itr;

    dbg->Log("\tServices Registered for Init-time:\n");
    if (mInitHead == NULL)
        dbg->Log("\t\tNONE\n");
    else
    {
        for (itr = mInitHead; itr != NULL; itr = itr->GetNext())
            dbg->Logf(0, "\t\t%s\n", itr->GetServiceName());
    }

    // The connect-time list.
    dbg->Log("\tServices Registered for Connect-time:\n");
    if (mConnectHead == NULL)
        dbg->Log("\t\tNONE\n");
    else
    {
        for (itr = mConnectHead; itr != NULL; itr = itr->GetNext())
            dbg->Logf(0, "\t\t%s\n", itr->GetServiceName());
    }
}

// The registration handlers (12 bytes each): AllocateServices makes the service or manager through the ServiceHubImpl
// (and any connection it needs), DeallocateServices destroys it and GetServiceName gives the name its registration is
// known by. The ServiceRegistrar::Register* calls add one to the registrar's init-time or connect-time list.

// The services every title needs: connect, chunk, account and the Plasma user manager, with the FESL connection.
class RequiredServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:
    static void *operator new(unsigned int, void *);
    static void *operator new[](unsigned int);


    static void *operator new(unsigned int size) { return HeapStore::newObject(size, "RequiredServiceRegistrationHandler"); }  // 0x832757B0

    virtual void AllocateServices()  // 0x83275910
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_CONNECT, CreateConnectService(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_CHUNK, CreateChunkService(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_ACCOUNT, CreateAccountService(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_PLASMA_USER_MANAGER, CreatePlasmaUserManager(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetUpFeslConn();
    }

    virtual void DeallocateServices()  // 0x832759B0
    {
        ServiceHubImpl::Instance()->TearDownFeslConn();
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_PLASMA_USER_MANAGER);
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_ACCOUNT);
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_CHUNK);
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_CONNECT);
    }

    virtual const char *GetServiceName() const { return "Core Services (Chunk, Account, PlasmaUserManager)"; }  // 0x83275A08
};
void ServiceRegistrarImpl::RegisterRequiredServices()  // 0x83242E10
{
    AddConnectRegistrationHandler(new RequiredServiceRegistrationHandler());
}
// Registers the blob service.
class BlobServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:





    virtual void AllocateServices()  // 0x83275B38
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_BLOB, CreateBlobService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83275B80
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_BLOB);
    }


    virtual const char *GetServiceName() const { return "BlobService"; }  // 0x83275BB0
};
void ServiceRegistrar::RegisterBlobService()  // 0x83242E80
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new BlobServiceRegistrationHandler());
}
// Registers the content service.
class ContentServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83275CA8
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_CONTENT, CreateContentService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83275CF0
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_CONTENT);
    }


    virtual const char *GetServiceName() const { return "ContentService"; }  // 0x83275D20
};
void ServiceRegistrar::RegisterContentService()  // 0x83242EF0
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new ContentServiceRegistrationHandler());
}
// Registers the extensible message service.
class ExtensibleMessageServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83275E18
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_EXTENSIBLE_MESSAGE, CreateExtensibleMessageService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83275E60
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_EXTENSIBLE_MESSAGE);
    }


    virtual const char *GetServiceName() const { return "ExtensibleMessageService"; }  // 0x83275E90
};
void ServiceRegistrar::RegisterExtensibleMessageService()  // 0x83242F60
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new ExtensibleMessageServiceRegistrationHandler());
}
// Registers the feedback service.
class FeedbackServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83275F88
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_FEEDBACK, CreateFeedbackService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83275FD0
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_FEEDBACK);
    }


    virtual const char *GetServiceName() const { return "FeedbackService"; }  // 0x83276000
};
void ServiceRegistrar::RegisterFeedbackService()  // 0x83242FD0
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new FeedbackServiceRegistrationHandler());
}
// Registers the find-player service.
class FindPlayerServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x832760F8
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_FIND_PLAYER, CreateFindPlayerService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276140
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_FIND_PLAYER);
    }


    virtual const char *GetServiceName() const { return "FindPlayerService"; }  // 0x83276170
};
void ServiceRegistrar::RegisterFindPlayerService()  // 0x83243040
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new FindPlayerServiceRegistrationHandler());
}
// Registers the game summary service.
class GameSummaryServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83276268
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_GAMESUMMARY, CreateGameSummaryService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x832762B0
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_GAMESUMMARY);
    }


    virtual const char *GetServiceName() const { return "GameSummaryService"; }  // 0x832762E0
};
void ServiceRegistrar::RegisterGameSummaryService()  // 0x832430B0
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new GameSummaryServiceRegistrationHandler());
}
// Registers the HTTP file service.
class HttpFileServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x832763D8
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_HTTPFILE, CreateHTTPFileService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276420
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_HTTPFILE);
    }


    virtual const char *GetServiceName() const { return "HttpFileService"; }  // 0x83276450
};
void ServiceRegistrar::RegisterHttpFileService()  // 0x83243120
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new HttpFileServiceRegistrationHandler());
}
// Registers the presence service.
class PresenceServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83276548
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_PRESENCE, CreatePresenceService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276590
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_PRESENCE);
    }


    virtual const char *GetServiceName() const { return "PresenceService"; }  // 0x832765C0
};
void ServiceRegistrar::RegisterPresenceService()  // 0x83243190
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new PresenceServiceRegistrationHandler());
}
// Registers the profanity filter service (with its Xbox 360 interceptor).
class ProfanityFilterServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:
    virtual void AllocateServices()  // 0x832766B8
    {
        ServiceHubImpl::Instance()->AllocateProfanityFilterService();
    }

    virtual void DeallocateServices()  // 0x832766E0
    {
        ServiceHubImpl::Instance()->DeallocateProfanityFilterService();
    }


    virtual const char *GetServiceName() const { return "ProfanityFilterService"; }  // 0x83276708
};
void ServiceRegistrar::RegisterProfanityFilterService()  // 0x83243200
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new ProfanityFilterServiceRegistrationHandler());
}
// Registers the ranking service.
class RankingServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83276800
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_RANKING, CreateRankingService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276848
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_RANKING);
    }


    virtual const char *GetServiceName() const { return "RankingService"; }  // 0x83276878
};
void ServiceRegistrar::RegisterRankingService()  // 0x83243270
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new RankingServiceRegistrationHandler());
}
// Registers the record service.
class RecordServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83276970
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_RECORD, CreateRecordService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x832769B8
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_RECORD);
    }

    virtual const char *GetServiceName() const { return "RecordService"; }  // 0x832769E8
};
void ServiceRegistrar::RegisterRecordService()  // 0x832432E0
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new RecordServiceRegistrationHandler());
}
// Registers the subscription service.
class SubscriptionServiceRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x83276AE0
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_SUBSCRIPTION, CreateSubscriptionService(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276B28
    {
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_SUBSCRIPTION);
    }


    virtual const char *GetServiceName() const { return "SubscriptionService"; }  // 0x83276B58
};
void ServiceRegistrar::RegisterSubscriptionService()  // 0x83243350
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new SubscriptionServiceRegistrationHandler());
}
// Registers the achievement manager and its service (made at init time).
class AchievementManagerRegistrationHandler : public ServiceRegistrationHandler
{
public:


    virtual void AllocateServices()  // 0x83276C50
    {

        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_ACHIEVEMENT, CreateAchievementService(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_ACHIEVEMENT_MANAGER, CreateAchievementManager(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276CB0
    {

        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_ACHIEVEMENT_MANAGER);
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_ACHIEVEMENT);
    }

    virtual const char *GetServiceName() const { return "AchievementManager"; }  // 0x83276CE8
};
void ServiceRegistrar::RegisterAchievementManager()  // 0x832433C0
{
    static_cast<ServiceRegistrarImpl *>(this)->AddInitRegistrationHandler(new AchievementManagerRegistrationHandler());
}
// Registers the association manager and its service.
class AssociationManagerRegistrationHandler : public ServiceRegistrationHandler
{
public:



    virtual void AllocateServices()  // 0x83276DE0
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_ASSOCIATION, CreateAssociationService(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_ASSOCIATION_MANAGER, CreateAssociationManager(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276E40
    {
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_ASSOCIATION_MANAGER);
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_ASSOCIATION);
    }

    virtual const char *GetServiceName() const { return "AssociationManager"; }  // 0x83276E78
};
void ServiceRegistrar::RegisterAssociationManager()  // 0x83243430
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new AssociationManagerRegistrationHandler());
}
// Registers the telemetry manager (made at init time).
class TelemetryManagerRegistrationHandler : public ServiceRegistrationHandler
{
public:


    virtual void AllocateServices()  // 0x83276F70
    {
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_TELEMETRY_MANAGER, CreateTelemetryManager(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83276FB8
    {
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_TELEMETRY_MANAGER);
    }

    virtual const char *GetServiceName() const { return "TelemetryManager"; }  // 0x83276FE8
};
void ServiceRegistrar::RegisterTelemetryManager()  // 0x832434A0
{
    static_cast<ServiceRegistrarImpl *>(this)->AddInitRegistrationHandler(new TelemetryManagerRegistrationHandler());
}
// Registers the communicator (with the messenger connection).
class CommunicatorRegistrationHandler : public ServiceRegistrationHandler
{
public:


    virtual void AllocateServices()  // 0x832770E0
    {
        ServiceHubImpl::Instance()->SetUpMessenger();
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_COMMUNICATOR, CreateCommunicator(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83277130
    {
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_COMMUNICATOR);
        ServiceHubImpl::Instance()->TearDownMessenger();
    }

    virtual const char *GetServiceName() const { return "Communicator"; }  // 0x83277168
};
void ServiceRegistrar::RegisterCommunicator()  // 0x83243510
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new CommunicatorRegistrationHandler());
}
// Registers the club manager and its service; clubs need the communicator, which is registered too.
class ClubManagerRegistrationHandler : public ServiceRegistrationHandler
{
public:



    virtual void AllocateServices()  // 0x83277260
    {
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_CLUB, CreateClubService(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_CLUB_MANAGER, CreateClubManager(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x832772C0
    {
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_CLUB_MANAGER);
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_CLUB);
    }

    virtual const char *GetServiceName() const { return "ClubManager"; }  // 0x832772F8
};
void ServiceRegistrar::RegisterClubManager()  // 0x83243580
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new CommunicatorRegistrationHandler());
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new ClubManagerRegistrationHandler());
}
// Registers the game manager, game browser and Play Now service (with the theater connection).
class GameManagerRegistrationHandler : public ServiceRegistrationHandler
{
public:



    virtual void AllocateServices()  // 0x832773F0
    {
        ServiceHubImpl::Instance()->SetUpTheater();
        ServiceHubImpl::Instance()->SetService(ServiceHubImpl::SERVICE_TYPE_PLAYNOW, CreatePlayNowService(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_GAMEBROWSER, CreateGameBrowser(ServiceHubImpl::Instance()));
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_GAME_MANAGER, CreateGameManager(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83277478
    {
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_GAME_MANAGER);
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_GAMEBROWSER);
        ServiceHubImpl::Instance()->DeallocateService(ServiceHubImpl::SERVICE_TYPE_PLAYNOW);
        ServiceHubImpl::Instance()->TearDownTheater();
    }

    virtual const char *GetServiceName() const { return "GameManager"; }  // 0x832774C8
};
void ServiceRegistrar::RegisterGameManager()  // 0x83243630
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new GameManagerRegistrationHandler());
}
// Registers the play group manager; play groups need the game manager, which is registered too.
class PlayGroupManagerRegistrationHandler : public ServiceRegistrationHandler
{
public:

    virtual void AllocateServices()  // 0x832775C0
    {
        ServiceHubImpl::Instance()->SetManager(ServiceHubImpl::MANAGER_TYPE_PLAYGROUP_MANAGER, CreatePlayGroupManager(ServiceHubImpl::Instance()));
    }

    virtual void DeallocateServices()  // 0x83277608
    {
        ServiceHubImpl::Instance()->DeallocateManager(ServiceHubImpl::MANAGER_TYPE_PLAYGROUP_MANAGER);
    }

    virtual const char *GetServiceName() const { return "PlayGroupManager"; }  // 0x83277638
};
void ServiceRegistrar::RegisterPlayGroupManager()  // 0x832436A0
{
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new GameManagerRegistrationHandler());
    static_cast<ServiceRegistrarImpl *>(this)->AddConnectRegistrationHandler(new PlayGroupManagerRegistrationHandler());
}

} // namespace Fesl
