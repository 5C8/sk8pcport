// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Config: the online settings, read from data\net/settings.xml and from the config file
/// on the web server, and the web server host names mapped to their Xbox Live services.
/// (The functions that print or assert sit on their original lines, so __LINE__ matches the binary.)

#include "netconfig.h"

#include "dirtynet.h"
#include "net.h"
#include "NetUtil.h"
#include "fesl/httpfileservice.h"
#include "fesl/transaction.h"
#include "fesl/transactor.h"
#include "rw/core/xml/parser.h"
#include "xcore/impl/fileloader.h"

#include <xonline.h>
#include <xtl.h>

namespace Sk8 {
namespace Net {

enum
{
    kServiceIdAlpha = 0x45410002,   // Xbox Live title service of the alpha web server
    kServiceIdBeta = 0x45410004,    // Xbox Live title service of the beta web server
    kWebServerPort = 86,            // port of a mapped web server
    kRemoteConfigSize = 0x1000,     // buffer for the remote config file
    kRemoteConfigTimeout = 10000    // milliseconds
};

/// The name of each config tag in the XML files.
static const TagInfo kTags[Tag_Count] =
{
    { "serverEnv", Tag_ServerEnv },
    { "PoolPlayerTimeout", Tag_PoolTimeout },
    { "Threshold_Time_1", Tag_Threshold_1 },
    { "Threshold_Min_Player_1", Tag_MinPlayer_1 },
    { "Threshold_Time_2", Tag_Threshold_2 },
    { "Threshold_Min_Player_2", Tag_MinPlayer_2 },
    { "MaxGames_SkateTV", Tag_MaxGames_SkateTV },
    { "VideoSlots", Tag_VideoSlots },
    { "ScreenSlots", Tag_ScreenSlots },
    { "ReplaySlot", Tag_ReplaySlots },
    { "Content_rating_age", Tag_ContentRatingAge }
};

const char *kRemoteConfigFile = "http://downloads.skate.online.ea.com/Config/xbl2/Config.xml";

/**
  \brief Converts the text of a config value.
  \param value   The value's text.
  \param result  Receives the value.
*/
template <typename T>
void ConvertValue(const char *value, T &result);

/**
  \brief Finds the tag of an XML element name.
  \param name     The element name (not NUL-terminated).
  \param nameLen  The length of the name.
  \return         The tag, or Tag_Invalid for an unknown name.
*/
// 0x82CC7A58
ConfigTag FindTag(const char *name, unsigned int nameLen)





{
    for (int tagIndex = 0; tagIndex < Tag_Count; ++tagIndex)
    {
        if (rw::core::stdc::StringnNoCaseCompare(kTags[tagIndex].name, name, nameLen) == 0)
            return kTags[tagIndex].tag;
    }

    return Tag_Invalid;
}

// ConvertValue specializations: integers through ConvertAToI; a server environment by its name
// ("stest", "scert", "alpha", "beta"; anything else is production).

// 0x82CC7AE0
template <> void ConvertValue<int>(const char *value, int &result)

{
    result = rw::core::stdc::ConvertAToI(value);
}

// 0x82CC7B20
template <> void ConvertValue<unsigned int>(const char *value, unsigned int &result)
{
    result = rw::core::stdc::ConvertAToI(value);
}

// 0x82CC7B60
template <> void ConvertValue<Fesl::ServerInfo::FeslEnvironment>(const char *value, Fesl::ServerInfo::FeslEnvironment &result)
{
    result = Fesl::ServerInfo::FESL_ENVIRONMENT_PROD;

    if (rw::core::stdc::StringNoCaseCompare(value, "stest") == 0)
        result = Fesl::ServerInfo::FESL_ENVIRONMENT_STEST;
    else if (rw::core::stdc::StringNoCaseCompare(value, "scert") == 0)
        result = Fesl::ServerInfo::FESL_ENVIRONMENT_INTERNAL_SCERT;
    else if (rw::core::stdc::StringNoCaseCompare(value, "alpha") == 0)
        result = Fesl::ServerInfo::FESL_ENVIRONMENT_INTERNAL_ALPHA;
    else if (rw::core::stdc::StringNoCaseCompare(value, "beta") == 0)
        result = Fesl::ServerInfo::FESL_ENVIRONMENT_INTERNAL_BETA;
}

/**
  \brief Constructs the config with the default settings (the settings structs' constructors)
         and no server mappings.
*/
// 0x82CFA3E8
Config::Config()
: mCurrentTag(-1),
  mBuffer(NULL)
{
}

/**
  \brief Maps the web server host names to the addresses of their Xbox Live title services.
*/
// 0x82CFE380
void Config::Init()






{
    mServerMappings.clear();

    ServerMapping mapping;
    bool mappedProduction = false;
    XONLINE_SERVICE_INFO serviceInfo;

    // The web servers are reached through Xbox Live title services: each host name the game
    // downloads from is mapped to the address Xbox Live gives for its service, and RemapServer
    // redirects the HTTP requests by these mappings.
    //
    // Alpha service: the alpha host name and the production host name both go to the alpha
    // server.






    if (XOnlineGetServiceInfo(kServiceIdAlpha, &serviceInfo) == ERROR_SUCCESS)
    {
        mapping.mHostName = "downloads.skate.alpha.online.ea.com";
        mapping.mDestName = SocketInAddrGetText(serviceInfo.serviceIP.s_addr);
        mapping.mPort = kWebServerPort;
        mapping.mServiceId = serviceInfo.dwServiceID;
        mServerMappings.push_back(mapping);
        XCORE_SPAM("Net: Mapping %s 0x%08x to %s\n", mapping.mHostName.c_str(), mapping.mServiceId, mapping.mDestName.c_str());
        mappedProduction = true;

        // The production host name, to the same service.
        mapping.mHostName = "downloads.skate.online.ea.com";
        mServerMappings.push_back(mapping);
        XCORE_SPAM("Net: Mapping %s 0x%08x to %s\n", mapping.mHostName.c_str(), mapping.mServiceId, mapping.mDestName.c_str());
    }

    // Beta service: the beta host name.

    if (XOnlineGetServiceInfo(kServiceIdBeta, &serviceInfo) == ERROR_SUCCESS)
    {
        mapping.mHostName = "downloads.skate.beta.online.ea.com";
        mapping.mDestName = SocketInAddrGetText(serviceInfo.serviceIP.s_addr);
        mapping.mPort = kWebServerPort;
        mapping.mServiceId = serviceInfo.dwServiceID;
        mServerMappings.push_back(mapping);
        XCORE_SPAM("Net: Mapping %s 0x%08x to %s\n", mapping.mHostName.c_str(), mapping.mServiceId, mapping.mDestName.c_str());
    }

    // Production host name, unless the alpha service has it already. The shipped code asks for
    // the beta service here too (kServiceIdBeta, not a production id).
    if (XOnlineGetServiceInfo(kServiceIdBeta, &serviceInfo) == ERROR_SUCCESS && !mappedProduction)
    {
        mapping.mHostName = "downloads.skate.online.ea.com";
        mapping.mDestName = SocketInAddrGetText(serviceInfo.serviceIP.s_addr);
        mapping.mPort = kWebServerPort;
        mapping.mServiceId = serviceInfo.dwServiceID;
        mServerMappings.push_back(mapping);
        XCORE_SPAM("Net: Mapping %s 0x%08x to %s\n", mapping.mHostName.c_str(), mapping.mServiceId, mapping.mDestName.c_str());
    }
    else
    {
        XCORE_SPAM("Net: NOT Mapping Production Web Server!\n");
    }
}

/**
  \brief Called when the remote config file has downloaded: parses it (unless the download
         failed) and frees the buffer.
  \param ftIn    The HTTP file transaction.
  \param formal  Unused user data.
*/
// 0x82CD1B58
void Config::TransactionCallback(Fesl::Transaction *ftIn, void *formal)








{
    XCORE_PRINT("Plasma", "INFO: Config::TransactionCallback %d!\n", ftIn->GetErrorCode());

    if (!ftIn->IsInError() && mBuffer != NULL)
    {
        rw::core::xml::Parser parser(this);
        parser.Parse((const char *)mBuffer);
    }

    Reset();
}

/** \brief Ends a parse: no current tag, and the file buffer is freed. */
// 0x82CC7C48
void Config::Reset()
{
    mCurrentTag = -1;
    if (mBuffer != NULL)
    {
        XCORE_PRINT("Plasma", "INFO: Config::FreeBuffer!\n");
        OnlineFree(mBuffer);
        mBuffer = NULL;
    }
}

/** \brief Starts downloading the remote config file (kRemoteConfigFile); TransactionCallback parses it. */
// 0x82CE2EE8
void Config::LoadRemoteSettings()
{
    XCORE_PRINT("Plasma", "INFO: Config::DownloadConfig \n");
    Fesl::Transaction transaction(0);
    mBuffer = OnlineAlloc(kRemoteConfigSize, "DownLoadConfigHeader");

    char url[256];
    FixupUrl(kRemoteConfigFile, url, sizeof(url));

    GetHTTPFileService()->GetFile(&transaction, url, Fesl::HTTP_FILE_BODY, mBuffer, kRemoteConfigSize);
    GetHTTPFileService()->GetTransactor()->Nonblock(&transaction, this, &Config::TransactionCallback, NULL, kRemoteConfigTimeout);
}

/** \brief Loads and parses the local settings file (data\net/settings.xml). */
// 0x82CDC7E0
void Config::LoadLocalSettings()

{

    XCORE_ASSERT(mBuffer == NULL);
    XCORE_PRINT("Plasma", "INFO: Config: LoadConnectSettings\n");

    unsigned int size = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get().SyncSize("data\\net/settings.xml");
    if (size != 0 && size != (unsigned int)-1)
    {
        xcore::FileLoader &loader = SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();

        mBuffer = loader.SyncLoadAt("data\\net/settings.xml", OnlineAlloc(size, "ConnectionSettings"), &size);
        XCORE_ASSERT(mBuffer != NULL);
    }
    Parse();
}

/** \brief Looks up the web server host name srcHost (see Init): when it is mapped, copies the
    address it maps to into destHost (at most destHostSize chars) and sets destPort.
    \return Whether srcHost is mapped. */
// 0x82CDC980
bool Config::RemapServer(const char *srcHost, char *destHost, unsigned int destHostSize, int &destPort) const
{
    for (const ServerMapping *mapping = mServerMappings.begin(); mapping != mServerMappings.end(); ++mapping)
    {
        if (mapping->mHostName == srcHost)
        {
            rw::core::stdc::StringnCopy(destHost, mapping->mDestName.c_str(), destHostSize);
            destPort = mapping->mPort;




            XCORE_SPAM("Net: ServerMapping %s to %s:0x%08x:%d\n", srcHost, destHost, mapping->mServiceId, mapping->mPort);
            return true;
        }
    }

    return false;
}

/**
  \brief XML callback: an element starts; its name selects the tag the following characters set.
  \param name            The element name (not NUL-terminated).
  \param namelen         The length of the name.
  \param attributes      The element's attributes (unused).
  \param attributeCount  The number of attributes.
*/
// 0x82CC7CE0
void Config::StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount)
{
    mCurrentTag = FindTag(name, namelen);
}

/**
  \brief XML callback: the text of an element; sets the setting of the current tag.
  \param characters  The text (not NUL-terminated).
  \param charLen     The length of the text.
*/
// 0x82CF19E0
void Config::Characters(const char *characters, unsigned int charLen)
{
    eastl::fixed_string<char, 256, true, eastl::allocator> value(characters, characters + charLen);

    switch (mCurrentTag)
    {
        case Tag_ServerEnv:
            ConvertValue(value.c_str(), mConnectionSettings.mServerEnvironment);
            break;
        case Tag_PoolTimeout:
            ConvertValue(value.c_str(), mPlayNowSettings.mPlayNowPoolTimeOut);
            break;
        case Tag_Threshold_1:
            ConvertValue(value.c_str(), mPlayNowSettings.mPlayNowThreshold_1);
            break;
        case Tag_MinPlayer_1:
            ConvertValue(value.c_str(), mPlayNowSettings.mPlayNowMinPlayer_1);
            break;
        case Tag_Threshold_2:
            ConvertValue(value.c_str(), mPlayNowSettings.mPlayNowThreshold_2);
            break;
        case Tag_MinPlayer_2:
            ConvertValue(value.c_str(), mPlayNowSettings.mPlayNowMinPlayer_2);
            break;
        case Tag_MaxGames_SkateTV:
            ConvertValue(value.c_str(), mPlayNowSettings.mMaxGamesSkateTV);
            break;
        case Tag_VideoSlots:
            ConvertValue(value.c_str(), mContentSettings.mVideoSlots);
            break;
        case Tag_ScreenSlots:
            ConvertValue(value.c_str(), mContentSettings.mScreenSlots);
            break;
        case Tag_ReplaySlots:
            ConvertValue(value.c_str(), mContentSettings.mReplaySlots);
            break;
        case Tag_ContentRatingAge:
            ConvertValue(value.c_str(), mParentalControllSettings.mContentRatingAge);
            break;
        default:
            break;
    }
}

/**
  \brief Parses the loaded file buffer (if any), then frees it.
*/
// 0x82CC7D28
void Config::Parse()
{
    if (mBuffer != NULL)
    {
        rw::core::xml::Parser parser(this);
        parser.Parse((const char *)mBuffer);
    }

    Reset();
}

/**
  \brief Prints the settings on the Plasma channel.
*/
// 0x82CC7D98
void Config::Print()










{
    XCORE_PRINT("Plasma", "INFO: Config: PlayNowTimeout=%d\n", mPlayNowSettings.mPlayNowPoolTimeOut);
    XCORE_PRINT("Plasma", "INFO: Config: PlayNowThreshold-1=%d\n", mPlayNowSettings.mPlayNowThreshold_1);
    XCORE_PRINT("Plasma", "INFO: Config: PlayNowThreshold-2=%d\n", mPlayNowSettings.mPlayNowThreshold_2);
    XCORE_PRINT("Plasma", "INFO: Config: PlayNowMinPlayer-1=%d\n", mPlayNowSettings.mPlayNowMinPlayer_1);
    XCORE_PRINT("Plasma", "INFO: Config: PlayNowMinPlayer-2=%d\n", mPlayNowSettings.mPlayNowMinPlayer_2);
    XCORE_PRINT("Plasma", "INFO: Config: MaxPlayerSkateTV=%d\n", mPlayNowSettings.mMaxGamesSkateTV);
    XCORE_PRINT("Plasma", "INFO: Config: ContentAge=%d\n", mParentalControllSettings.mContentRatingAge);

    XCORE_PRINT("Plasma", "INFO: Config: ConnectSettings ServerEnv=%d\n", mConnectionSettings.mServerEnvironment);
}

/**
  \brief The config of the network layer.
  \return  The config of gNetworkImpl.
*/
// 0x82CC7F70
const Config &GetInternalConfig()
{
    return gNetworkImpl->GetConfig();
}

} // namespace Net
} // namespace Sk8
