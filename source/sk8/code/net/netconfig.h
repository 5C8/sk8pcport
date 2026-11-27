// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Net::Config: the online settings (play-now thresholds, server environment, upload slots,
/// content rating age, server remapping) read from the local and the remote XML config file.

#ifndef NET_NETCONFIG_H
#define NET_NETCONFIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "netmessages.h"
#include "fesl/titleparameters.h"
#include "rw/core/xml/xml.h"
#include "EASTL/fixed_vector.h"
// ServerMapping (no header in the PDB; its members are all compiler-generated)
#include "EASTL/fixed_string.h"

namespace Sk8 {
namespace Net {

/// A host name mapped to an Xbox Live service (Config::mServerMappings, at most 4): the host name
/// (downloads.skate.online.ea.com and its alpha/beta variants), the name it maps to, the service
/// id and the port.
struct ServerMapping
{
    eastl::fixed_string<char,128,1,eastl::allocator> mHostName;
    eastl::fixed_string<char,128,1,eastl::allocator> mDestName;
    unsigned int mServiceId;
    int mPort;
};

} // namespace Net
} // namespace Sk8

namespace Fesl {

class Transaction;

} // namespace Fesl

namespace rw {
namespace core {
namespace xml {

struct Attribute;

} // namespace xml
} // namespace core
} // namespace rw

namespace Sk8 {
namespace Net {

/// Which FESL server environment to connect to, and whether over SSL.
struct ConnectionSettings
{
    Fesl::ServerInfo::FeslEnvironment mServerEnvironment;
    bool mSecure;

    ConnectionSettings()
    : mServerEnvironment(Fesl::ServerInfo::FESL_ENVIRONMENT_PROD),
          mSecure(true)
    {
    }
};

/// How many videos, screenshots and replays a player may upload.
struct ContentSettings
{
    unsigned int mVideoSlots;
    unsigned int mScreenSlots;
    unsigned int mReplaySlots;

    ContentSettings()
    : mVideoSlots(2),
          mScreenSlots(6),
          mReplaySlots(3)
    {
    }
};

/// The age rating of user content (parental controls).
struct ParentalControllSettings
{
    unsigned int mContentRatingAge;

    ParentalControllSettings()
    : mContentRatingAge(12)
    {
    }
};

/// Play-now matchmaking: pool timeout, player thresholds and minimum player counts, and the
/// number of games Skate.TV lists.
struct PlayNowSettings
{
    int mPlayNowPoolTimeOut;
    int mPlayNowThreshold_1;
    int mPlayNowThreshold_2;
    int mPlayNowMinPlayer_1;
    int mPlayNowMinPlayer_2;
    int mMaxGamesSkateTV;

    PlayNowSettings()
    : mPlayNowPoolTimeOut(12),
          mPlayNowThreshold_1(3),
          mPlayNowThreshold_2(6),
          mPlayNowMinPlayer_1(4),
          mPlayNowMinPlayer_2(2),
          mMaxGamesSkateTV(20)
    {
    }
};

/// The online settings: an XML callback that parses the config file (one tag per value, see
/// ConfigTag) into the settings structs and the server mappings.
class Config : public rw::core::xml::ICallback
{
    int mCurrentTag;
    void *mBuffer;
    PlayNowSettings mPlayNowSettings;
    ConnectionSettings mConnectionSettings;
    ContentSettings mContentSettings;
    ParentalControllSettings mParentalControllSettings;
    eastl::fixed_vector<ServerMapping,4,1,eastl::allocator> mServerMappings;

public:
    Config();

    void Init();

    void LoadRemoteSettings();

    void LoadLocalSettings();

    const PlayNowSettings &GetPlayNowSettings() const
    {
        return mPlayNowSettings;
    }

    const ConnectionSettings &GetConnectionSettings() const
    {
        return mConnectionSettings;
    }

    const ContentSettings &GetContentSettings() const
    {
        return mContentSettings;
    }

    const ParentalControllSettings &GetParentalControllSettings() const;

    bool RemapServer(const char *srcHost, char *destHost, unsigned int destHostSize, int &destPort) const;

private:
    virtual void StartDocument()
    {
    }

    virtual void EndDocument()
    {
    }

    virtual void StartElement(const char *name, unsigned int namelen, const rw::core::xml::Attribute *attributes, unsigned int attributeCount);

    virtual void EndElement(const char *name, unsigned int namelen)
    {
    }

    virtual void Cdata(const char *data, unsigned int datalen)
    {
    }

    virtual unsigned int GetErrorCount() const
    {
        return 0;
    }

    virtual void Characters(const char *characters, unsigned int charLen);

    void Parse();

    void Print();

    void Reset();

    void TransactionCallback(Fesl::Transaction *ftIn, void *formal);
};

ConfigTag FindTag(const char *name, unsigned int nameLen);

const Config &GetInternalConfig();

extern const char *kRemoteConfigFile;

} // namespace Net
} // namespace Sk8

#endif // NET_NETCONFIG_H
