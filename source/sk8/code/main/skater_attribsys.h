// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AttribSys: the game side of the attribute system (vault loading, live editing over GameTalk,
/// change notifications), its GameTalk protocol and allocators.

#ifndef MAIN_SKATER_ATTRIBSYS_H
#define MAIN_SKATER_ATTRIBSYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "xcore/containers/xvector.h"
#include "xcore/containers/xmultimap.h"
#include "netforwards.h"
#include "assman/assetloader.h"
#include "EASTL/map.h"
#include "xcore/containers/xcontainer_common.h"
#include "attribsys/runtime/attribloadandgo.h"
#include "attribsys/runtime/attribsys.h"
#include "gametalk/dirtysock/gametalkprotocol.h"
#include "interfaces/inotifiable.h"
#include "util/debugstringref.h"

namespace EA {
namespace GameTalk {

class GameTalkMessage;

} // namespace GameTalk
} // namespace EA

namespace Sk8 {

/// The game's attribute system: loads the vaults, takes live edits from the tools over GameTalk and
/// tells the registered IAttributeChangedNotifiable objects when collections change.
class AttribSys
{
public:
    /// The change listeners: per collection class key, and those told about every change.
    class Monitor
    {
        typedef xcore::xmultimap<unsigned __int64,IAttributeChangedNotifiable *,5,0,eastl::less<unsigned __int64> > AttribKeyMappedtoNotifiable_t;
        typedef eastl::pair<eastl::rbtree_iterator<eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *>,eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *> *,eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *> &>,eastl::rbtree_iterator<eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *>,eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *> *,eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *> &> > AttribKeyMappedtoNotifiableSearchReturnType;
        typedef xcore::xvector<IAttributeChangedNotifiable *,5,0> AttribNotifiable_t;
    public:
        /// Function object that tells one listener of a key/listener pair about a change.
        struct Notifier
        {
            void operator()(eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *> notify_key_pair);
        };

    private:
        xcore::xmultimap<unsigned __int64,IAttributeChangedNotifiable *,5,0,eastl::less<unsigned __int64> > mKeyToNofiableMap;
        xcore::xvector<IAttributeChangedNotifiable *,5,0> mNotifiableCollection;

    public:
        void AddNotification(IAttributeChangedNotifiable *notify);

        void RemoveNotification(IAttributeChangedNotifiable *notify);

        void AddKeyNotification(unsigned __int64 key, IAttributeChangedNotifiable *notify);

        void RemoveKeyNotification(unsigned __int64 key, IAttributeChangedNotifiable *notify);

        void NotifyAll(const Attrib::Collection *c, unsigned __int64 key);
    };

private:
    AttribSys::Monitor mMonitor;
    bool mRefreshToolSide;

    void PurgeAttributeSystemVaults();

public:
    // 0x82C0A898
    AttribSys() : mRefreshToolSide(false) {}

    ~AttribSys();

    void InitAttributeSystemSupport();

    void RequestAttributeSystemChanges();

    // 0x82962F40
    void AddKeyNotification(unsigned __int64 key, IAttributeChangedNotifiable *notify) { mMonitor.AddKeyNotification(key, notify); }
    // 0x82962F48
    void RemoveKeyNotification(unsigned __int64 key, IAttributeChangedNotifiable *notify) { mMonitor.RemoveKeyNotification(key, notify); }

    // 0x82C118A8
    void AddNotification(IAttributeChangedNotifiable *notify) { mMonitor.AddNotification(notify); }
    // 0x82C12C00
    void RemoveNotification(IAttributeChangedNotifiable *notify) { mMonitor.RemoveNotification(notify); }

    // 0x82C02CE0
    void NotifyAll(const Attrib::Collection *c, unsigned __int64 key) { mMonitor.NotifyAll(c, key); }
    // 0x82BE9360
    void RefreshToolSide() { mRefreshToolSide = true; }

    Attrib::Vault *LoadAttributeSystemVault(const char *filename);

    void Update();
};

namespace Internal {

/// The attribute system's garbage collector (releases nothing).
struct GarbageCollector : public Attrib::IGarbageCollector
{
    virtual void ReleaseData(unsigned char kind, unsigned __int64 id, void *data, unsigned int bytes);

    virtual ~GarbageCollector();
};

} // namespace Internal

/// The GameTalk protocol the attribute tools connect to for live editing.
class Sk8GameTalkProtocol : public EA::GameTalk::GameTalkProtocol, public IAttributeChangedNotifiable
{
public:
    /// Whether new data came in (shown as on-screen text).
    enum eGTP_DataStatus
    {
        kGTP_DataStatus_Nothing = 0,
        kGTP_DataStatus_New_Data = 1,
        kGTP_DataStatus_No_New_Data = 2,
    };

private:
    DebugStringRef mConnectionString;
    Sk8GameTalkProtocol::eGTP_DataStatus mNewDataStatus;
    int mNewDataTextTimer;
    int mDataAgeFrames;
    unsigned int mPort;

public:
    Sk8GameTalkProtocol(const unsigned int Port);

    Sk8GameTalkProtocol(const char *, const unsigned int);

    virtual ~Sk8GameTalkProtocol();

    virtual void OnAttributeChangedNotify(unsigned __int64);

    void Update();

private:
    void CreateConnectionString(const unsigned int Port);
};

void *UserAttribAlloc(unsigned int size, const char *debug_name);

void UserAttribFree(void *ptr, unsigned int size, const char *debug_name);

void *UserGameTalkAlloc(unsigned int size, const char *debug_name);

void UserGameTalkFree(void *ptr);

namespace Internal {

void DecodeAttribSysMessage(EA::GameTalk::GameTalkMessage *msg, const char *channel);

void Sk8GameTalkHandler(EA::GameTalk::GameTalkMessage *message);

} // namespace Internal
} // namespace Sk8

#endif // MAIN_SKATER_ATTRIBSYS_H
