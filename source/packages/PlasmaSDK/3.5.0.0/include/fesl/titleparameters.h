// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Fesl::TitleParameters: the parameters a title sets up before it starts the Plasma SDK (title and server
/// info, framework options, manager parameters) and the registrar of the optional services and managers.

#ifndef FESL_TITLEPARAMETERS_H
#define FESL_TITLEPARAMETERS_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {

class InternetAddress;
class OfflineAwardIdTuple;

/// Achievement manager parameters: the offline award id tuples (award ids that can be granted offline).
class AchievementManagerParameters
{
public:
    virtual void SetOfflineAwardIdTuples(const OfflineAwardIdTuple *tuples, unsigned int tupleCount) = 0;

    virtual const OfflineAwardIdTuple *GetOfflineAwardIdTuples() const = 0;

    virtual unsigned int GetOfflineAwaredIdTupleCount() const = 0;

protected:
    // 0x83275048
    virtual ~AchievementManagerParameters()
    {
    }
};

/// Club manager parameters: the names of the club and club member attributes to fetch.
class ClubManagerParameters
{
public:
    virtual void SetClubAttributeNames(const char **attributeNames, unsigned int numNames) = 0;

    virtual unsigned int GetClubAttributeNameCount() const = 0;

    virtual const char *const *GetClubAttributeNames() const = 0;

    virtual void SetMemberAttributeNames(const char **attributeNames, unsigned int numNames) = 0;

    virtual unsigned int GetMemberAttributeNameCount() const = 0;

    virtual const char *const *GetMemberAttributeNames() const = 0;

protected:
    // 0x83275490
    virtual ~ClubManagerParameters()
    {
    }
};

/// Framework parameters: options (Options flags), network adapter, PS3 sysutil and NP lookup settings,
/// telemetry event count, packet fragmentation size, simultaneous transaction count and VoIP codec.
class FrameworkParameters
{
public:
    enum Options
    {
        OPTION_DEFAULT = 0,
        OPTION_DIRTYSOCK_NO_AUTO_INIT = 1,
        OPTION_DIRTYSOCK_NO_AUTO_IDLE = 2,
        OPTION_XB360_NETWORK_BYPASS_SECURITY = 4,
        OPTION_XB360_NETWORK_USE_SYSTEM_LINK = 8,
        OPTION_DIRTYSOCK_NO_CAPTURE_DEBUG_OUTPUT = 16,
    };

    enum VoipCodecType
    {
        VOIP_CODEC_DEFAULT = 0,
        VOIP_CODEC_PS3_CELP = 1,
    };

    virtual void SetOptions(int options) = 0;

    virtual int GetOptions() const = 0;

    virtual void SetNetworkAdapter(const InternetAddress *adapterAddress) = 0;

    virtual void SetPS3SysutilCallback(bool autoRegisterCB, int slot) = 0;

    virtual bool GetPS3SysutilCallbackAutoRegister() const = 0;

    virtual int GetPS3SysutilCallbackSlot() const = 0;

    virtual void SetPS3NpLookupParameters(unsigned int maxActiveLookups, int threadPrio) = 0;

    virtual unsigned int GetPS3NpLookupMaxActiveLookups() const = 0;

    virtual int GetPS3NpLookupThreadPriority() const = 0;

    virtual void SetMaxNumTelemetryEvents(unsigned int numEvents) = 0;

    virtual unsigned int GetMaxNumTelemetryEvents() const = 0;

    virtual void SetPacketFragmentationSize(unsigned int size) = 0;

    virtual unsigned int GetPacketFragmentationSize() const = 0;

    virtual void SetDefaultMaxSimultaneousTransactionCount(unsigned int count) = 0;

    virtual unsigned int GetDefaultMaxSimultaneousTransactionCount() const = 0;

    virtual void SetVoipCodec(FrameworkParameters::VoipCodecType type) = 0;

    virtual FrameworkParameters::VoipCodecType GetVoipCodec() const = 0;

protected:
    // 0x83274FA0
    virtual ~FrameworkParameters()
    {
    }
};

/// Game manager parameters: tunneling, packet delivery, timeouts, ports, player counts, the Xbox 360
/// dedicated server type, network queue lengths, attribute limits and the PS3 microphone settings.
class GameManagerParameters
{
public:
    enum Xb360DedicatedServerType
    {
        XB360_DEDICATED_SERVER_TYPE_NONE = 0,
        XB360_DEDICATED_SERVER_TYPE_UNSECURE = 1,
        XB360_DEDICATED_SERVER_TYPE_SG = 2,
        XB360_DEDICATED_SERVER_TYPE_XLSP = 3,
    };

    virtual void SetDisableTunnelingOverride(bool disabled) = 0;

    virtual bool GetDisableTunnelingOverride() const = 0;

    virtual void SetEnableUnsafeGamePacketDelivery(bool enabled) = 0;

    virtual bool GetEnableUnsafeGamePacketDelivery() const = 0;

    virtual void SetGameNetworkTimeoutMS(unsigned long millis) = 0;

    virtual unsigned long GetGameNetworkTimeoutMS() const = 0;

    virtual void SetUnsecureChannelEnabled(bool enabled) = 0;

    virtual bool GetUnsecureChannelEnabled() const = 0;

    virtual void SetGameListenPort(unsigned short port) = 0;

    virtual unsigned short GetGameListenPort() const = 0;

    virtual void SetLANBroadcastPort(unsigned short port) = 0;

    virtual unsigned short GetLANBroadcastPort() const = 0;

    virtual void SetGameReservationTimeoutSecs(int seconds) = 0;

    virtual int GetGameReservationTimeoutSecs() const = 0;

    virtual void SetMaxPossibleGamePlayerCount(int maxPlayers) = 0;

    virtual int GetMaxPossibleGamePlayerCount() const = 0;

    virtual void SetXb360DedicatedServerType(GameManagerParameters::Xb360DedicatedServerType dedicatedServerType) = 0;

    virtual GameManagerParameters::Xb360DedicatedServerType GetXb360DedicatedServerType() const = 0;

    virtual void SetGameNetworkQueueLength(int numIncomingPackets, int numOutgoingPackets) = 0;

    virtual void GetGameNetworkQueueLength(int &numIncomingPackets, int &numOutgoingPackets) const = 0;

    virtual void SetGameBaseAttributeLimits(int attribCount, int attribMaxKeyLength, int attribMaxValueLength) = 0;

    virtual void GetGameBaseAttributeLimits(int &attribCount, int &attribMaxKeyLength, int &attribMaxValueLength) const = 0;

    virtual void SetGameDetailedAttributeLimits(int attribCount, int attribMaxKeyLength, int attribMaxValueLength) = 0;

    virtual void GetGameDetailedAttributeLimits(int &attribCount, int &attribMaxKeyLength, int &attribMaxValueLength) const = 0;

    virtual void SetPlayerAttributeLimits(int attribCount, int attribMaxKeyLength, int attribMaxValueLength) = 0;

    virtual void GetPlayerAttributeLimits(int &attribCount, int &attribMaxKeyLength, int &attribMaxValueLength) const = 0;

    virtual void SetPS3MicrophoneAGCLevel(int agcLevel) = 0;

    virtual int GetPS3MicrophoneAGCLevel() const = 0;

    virtual void SetPS3MicrophoneBackgroundNoiseLevel(float noiseLevel) = 0;

    virtual float GetPS3MicrophoneBackgroundNoiseLevel() const = 0;

    virtual void SetPS3MicrophoneReverbMS(int ms) = 0;

    virtual int GetPS3MicrophoneReverbMS() const = 0;

protected:
    // 0x832750F0
    virtual ~GameManagerParameters()
    {
    }
};

/// Server parameters: client string and type, FESL port and environment, and the overrides of the FESL,
/// Messenger and Theater hosts and ports and of SSL.
class ServerInfo
{
public:
    enum FeslEnvironment
    {
        FESL_ENVIRONMENT_STEST = 0,
        FESL_ENVIRONMENT_PROD = 1,
        FESL_ENVIRONMENT_INTERNAL_FESL_ALPHA = 2,
        FESL_ENVIRONMENT_INTERNAL_FESL_DEV = 3,
        FESL_ENVIRONMENT_INTERNAL_ALPHA = 4,
        FESL_ENVIRONMENT_INTERNAL_BETA = 5,
        FESL_ENVIRONMENT_INTERNAL_SCERT = 6,
    };

    virtual void SetClientString(const char *clientString) = 0;

    virtual const char *GetClientString() const = 0;

    virtual void SetFeslPort(int port) = 0;

    virtual int GetFeslPort() const = 0;

    virtual void SetFeslEnvironmentOverride(ServerInfo::FeslEnvironment environment) = 0;

    virtual ServerInfo::FeslEnvironment GetFeslEnvironmentOverride() const = 0;

    virtual void SetClientType(const char *clientType) = 0;

    virtual const char *GetClientType() const = 0;

    virtual void SetFeslConnectionOverride(const char *host, int port) = 0;

    virtual const char *GetFeslHostOverride() const = 0;

    virtual int GetFeslPortOverride() const = 0;

    virtual void SetMessengerConnectionOverride(const char *host, int port) = 0;

    virtual const char *GetMessengerHostOverride() const = 0;

    virtual int GetMessengerPortOverride() const = 0;

    virtual void SetTheaterConnectionOverride(const char *host, int port) = 0;

    virtual const char *GetTheaterHostOverride() const = 0;

    virtual int GetTheaterPortOverride() const = 0;

    virtual void SetSSLDisabledOverride(bool disabled) = 0;

    virtual bool GetSSLDisabledOverride() const = 0;

protected:
    // 0x83274EE8
    virtual ~ServerInfo()
    {
    }
};

/// Registers the optional services and managers that a title uses (each Register call links one in).
class ServiceRegistrar
{
public:
    void RegisterBlobService();

    void RegisterContentService();

    void RegisterExtensibleMessageService();

    void RegisterFeedbackService();

    void RegisterFindPlayerService();

    void RegisterGameSummaryService();

    void RegisterHttpFileService();

    void RegisterPresenceService();

    void RegisterProfanityFilterService();

    void RegisterRankingService();

    void RegisterRecordService();

    void RegisterSubscriptionService();

    void RegisterAchievementManager();

    void RegisterTelemetryManager();

    void RegisterAssociationManager();

    void RegisterClubManager();

    void RegisterCommunicator();

    void RegisterGameManager();

    void RegisterPlayGroupManager();

protected:
    // 0x832756C0
    virtual ~ServiceRegistrar()
    {
    }
};

/// Title parameters: client version, SKU, platform override, Xbox 360 title id and the PS3 ids.
class TitleInfo
{
public:
    enum FeslPlatformOverride
    {
        FESL_PLATFORM_PC = 0,
        FESL_PLATFORM_XB360 = 1,
        FESL_PLATFORM_PS3 = 2,
    };

    virtual void SetClientVersion(const char *version) = 0;

    virtual const char *GetClientVersion() const = 0;

    virtual void SetSKU(const char *sku) = 0;

    virtual const char *GetSKU() const = 0;

    virtual void SetPlatformOverride(TitleInfo::FeslPlatformOverride platformOverride) = 0;

    virtual TitleInfo::FeslPlatformOverride GetPlatformOverride() const = 0;

    virtual void SetXb360TitleId(unsigned int titleId) = 0;

    virtual unsigned int GetXb360TitleId() const = 0;

    virtual void SetPS3SPID(const char *spid) = 0;

    virtual const char *GetPS3SPID() const = 0;

    virtual void SetPS3TitleId(const char *titleId) = 0;

    virtual const char *GetPS3TitleId() const = 0;

    virtual void SetPS3CommunicationId(const char *commId) = 0;

    virtual const char *GetPS3CommunicationId() const = 0;

protected:
    // 0x83274E40
    virtual ~TitleInfo()
    {
    }
};

/// All parameters of a title: built by GetPC, GetXb360 or GetPS3, then adjusted through the parameter
/// objects it returns.
class TitleParameters
{
public:
    static TitleParameters *GetPC(const char *sku, const char *clientVersion, const char *clientString, int feslPort, ServerInfo::FeslEnvironment env);

    static TitleParameters *GetXb360(const char *sku, const char *clientVersion, unsigned int xb360TitleId, const char *clientString, int feslPort, ServerInfo::FeslEnvironment env);

    static TitleParameters *GetPS3(const char *sku, const char *clientVersion, const char *ps3TitleId, const char *ps3CommunicationId, const char *ps3SPID, const char *clientString, int feslPort, ServerInfo::FeslEnvironment env);

    virtual TitleInfo *GetTitleInfo() = 0;

    virtual const TitleInfo *GetTitleInfo() const = 0;

    virtual ServerInfo *GetServerInfo() = 0;

    virtual const ServerInfo *GetServerInfo() const = 0;

    virtual FrameworkParameters *GetFrameworkParameters() = 0;

    virtual const FrameworkParameters *GetFrameworkParameters() const = 0;

    virtual AchievementManagerParameters *GetAchievementManagerParams() = 0;

    virtual const AchievementManagerParameters *GetAchievementManagerParams() const = 0;

    virtual ClubManagerParameters *GetClubManagerParams() = 0;

    virtual const ClubManagerParameters *GetClubManagerParams() const = 0;

    virtual GameManagerParameters *GetGameManagerParams() = 0;

    virtual const GameManagerParameters *GetGameManagerParams() const = 0;

    virtual ServiceRegistrar *GetServiceRegistrar() = 0;

protected:
    // 0x83273DA0
    virtual ~TitleParameters()
    {
    }
};

} // namespace Fesl

#endif // FESL_TITLEPARAMETERS_H
