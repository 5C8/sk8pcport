// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::AttribSys: loads the attribute vaults, takes live edits from the attribute tools over
/// GameTalk and tells the registered listeners about changed collections.

#include "skater_attribsys.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "dirtynet.h"
#include "netconn.h"
#include "EASTL/algorithm.h"
#include "attribsys/runtime/attribloadandgo.h"
#include "attribsys/runtime/attriblivelink.h"
#include "fesl/threads.h"
#include "gametalk/gametalk.h"
#include "net/net.h"
#include "rw/core/stdc/string.h"
#include "scaffold/core/confman/consolevarman.h"
#include "scaffold/util/singletonholder.h"
#include "xcore/impl/fileloader.h"
#include "xcore/impl/xallocator.h"

#if defined(SK8_PC)
#include <stdlib.h>
#include "attribsys/runtime/common/attribprivate.h"

/**
  \brief PC debug aid (not in the binary): SK8_ATTRIB_DUMP=<file> writes every attribute of every
  loaded collection as the run-time lookups see it (class, collection and attribute keys, type,
  element count, the bytes of each element; strings for Text) after a vault initializes. Checked
  against the Xbox vault by port/converter/tests/vault_runtime_check.py.
*/
static void DumpAttributesForCheck(const char *vaultName)
{
    const char *path = getenv("SK8_ATTRIB_DUMP");
    if (path == NULL || *path == '\0')
        return;
    FILE *f = fopen(path, "a");
    if (f == NULL)
        return;
    fprintf(f, "VAULT %s\n", vaultName);
    Attrib::Database &db = Attrib::Database::Get();
    for (unsigned __int64 ck = db.GetFirstClass(); ck != 0; ck = db.GetNextClass(ck))
    {
        const Attrib::Class *cls = db.GetClass(ck);
        for (unsigned __int64 key = cls->GetFirstCollection(); key != 0; key = cls->GetNextCollection(key))
        {
            const Attrib::Collection *c = cls->GetCollection(key);
            bool inLayout = false;
            for (unsigned __int64 ak = c->FirstKey(inLayout); ak != 0; ak = c->NextKey(ak, inLayout))
            {
                const Attrib::Collection *container = NULL;
                Attrib::Node *node = c->GetNode(ak, container);
                if (node == NULL || container != c)
                {
                    fprintf(f, "A %016llX %016llX %016llX %c NOTFOUND\n", ck, key, ak, inLayout ? 'L' : 'T');
                    continue;
                }
                const Attrib::TypeDesc &td = node->GetTypeDesc();
                const unsigned int count = node->GetCount(c->GetLayout(), c);
                const unsigned int size = td.GetSize();
                fprintf(f, "A %016llX %016llX %016llX %c %s n=%u s=%u%s", ck, key, ak, inLayout ? 'L' : 'T', td.GetName(),
                        count, size, node->IsArray() ? " array" : "");
                for (unsigned int i = 0; i < count; ++i)
                {
                    const unsigned char *p = static_cast<const unsigned char *>(c->GetData(ak, i));
                    fputc(' ', f);
                    if (p == NULL)
                    {
                        fputs("NULL", f);
                        continue;
                    }
                    for (unsigned int b = 0; b < size; ++b)
                        fprintf(f, "%02X", p[b]);
                    if (strcmp(td.GetName(), "EA::Reflection::Text") == 0)
                    {
                        const char *s = *reinterpret_cast<const char *const *>(p);
                        fprintf(f, "\"%s\"", s != NULL ? s : "(null)");
                    }
                }
                fputc('\n', f);
            }
        }
    }
    fclose(f);
}
#endif

/// The port the attribute tools connect to.
enum { kGameTalkPort = 9877 };

/// Frames per step of the data age shown after the connection string (11400 frames: 190 seconds
/// at 60 Hz).
enum { kDataAgeFramesPerStep = 11400 };

/// Frames the "D" (new data) mark stays on screen.
enum { kNewDataTextFrames = 60 };

/// The GameTalk protocol the tools talk to (NULL when the network is not up).
static Sk8::Sk8GameTalkProtocol *gProtocol;

/// The key and content of the message asking the tools for the current attribute changes.
static const char *MessageKey = "gamerequestupdate";

namespace Sk8 {

/**
  \brief Allocates attribute system memory (the AttribSys allocation hook).
  \param size        Bytes to allocate.
  \param debug_name  Name of the allocation.
  \return            The block.
*/
// 0x82BF8A18
void *UserAttribAlloc(unsigned int size, const char *debug_name)
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    return xallocator.GetCoreAllocator(kMemCategory_Attrib).Alloc(size, debug_name, EA::Allocator::MEM_PERM);
}

/**
  \brief Frees memory allocated with UserAttribAlloc (the AttribSys free hook).
  \param ptr         The block.
  \param size        Its size.
  \param debug_name  Name of the allocation (unused).
*/
// 0x82BF8AB0
void UserAttribFree(void *ptr, unsigned int size, const char *debug_name)
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xallocator.GetCoreAllocator(kMemCategory_Attrib).Free(ptr, size);
}

/**
  \brief Allocates GameTalk memory (the GameTalk allocation hook).
  \param size        Bytes to allocate.
  \param debug_name  Name of the allocation.
  \return            The block.
*/
// 0x82BF8B40
void *UserGameTalkAlloc(unsigned int size, const char *debug_name)
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    return xallocator.GetCoreAllocator(kMemCategory_GameTalk).Alloc(size, debug_name, EA::Allocator::MEM_PERM);
}

/**
  \brief Frees memory allocated with UserGameTalkAlloc (the GameTalk free hook).
  \param ptr  The block.
*/
// 0x82BF8BD8
void UserGameTalkFree(void *ptr)
{
    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xallocator.GetCoreAllocator(kMemCategory_GameTalk).Free(ptr, 0);
}

/**
  \brief Opens the protocol on a port and registers it for attribute change notifications.
  \param Port  The port the tools connect to.
*/
// 0x82C12A90
Sk8GameTalkProtocol::Sk8GameTalkProtocol(const unsigned int Port)
    : EA::GameTalk::GameTalkProtocol(Port),
      mConnectionString(NULL),
      mNewDataStatus(kGTP_DataStatus_Nothing),
      mNewDataTextTimer(0),
      mDataAgeFrames(0),
      mPort(Port)
{
    SingletonHolder<AttribSys,DynamicMemorySingletonTypeTraits<AttribSys> >::Get().AddNotification(this);
}

/**
  \brief Unregisters the protocol from the attribute change notifications.
*/
// 0x82C12C48
Sk8GameTalkProtocol::~Sk8GameTalkProtocol()
{
    SingletonHolder<AttribSys,DynamicMemorySingletonTypeTraits<AttribSys> >::Get().RemoveNotification(this);
}

/**
  \brief An attribute changed: shows the new data mark on the next Update.
  \param key  The changed attribute's key (unused).
*/
// 0x82C12BD8
void Sk8GameTalkProtocol::OnAttributeChangedNotify(unsigned __int64 key)
{
    mNewDataStatus = kGTP_DataStatus_New_Data;
}

/**
  \brief Per-frame update of the on-screen connection line: creates it when missing, shows "D" for
         a while after new data came in, then the age of the last data in steps of
         kDataAgeFramesPerStep frames ("0" to "5", then "6+").
*/
// 0x82BF36A8
void Sk8GameTalkProtocol::Update()
{
    if (!mConnectionString.Enabled())
        CreateConnectionString(mPort);

    switch (mNewDataStatus)
    {
        case kGTP_DataStatus_New_Data:
            mNewDataStatus = kGTP_DataStatus_No_New_Data;
            mConnectionString.SetValue("D");
            mDataAgeFrames = 0;
            mNewDataTextTimer = kNewDataTextFrames;
            break;

        case kGTP_DataStatus_No_New_Data:
            if (--mNewDataTextTimer <= 0)
            {
                mNewDataStatus = kGTP_DataStatus_Nothing;
                mConnectionString.SetValue("");
            }
            break;

        default:
            break;
    }

    {
        static const char *numbers[] = { "0", "1", "2", "3", "4", "5", "6+" };

        int ageStep = mDataAgeFrames / kDataAgeFramesPerStep;
        if (ageStep < 0)
            ageStep = 0;
        else if (ageStep >= 7)
            ageStep = 6;

        mConnectionString.SetValue(numbers[ageStep]);
        ++mDataAgeFrames;
    }
}

/**
  \brief Creates the on-screen connection line: "IP: " and the console's address ("0.0.0.0"
         while no network cable is plugged in).
  \param Port  The protocol's port (unused).
*/
// 0x82BEAF28
void Sk8GameTalkProtocol::CreateConnectionString(const unsigned int Port)
{
    const char *address = "0.0.0.0";
    if (NetConnStatus('plug', 0, NULL, 0) > 0)
        address = SocketInAddrGetText(NetConnStatus('addr', 0, NULL, 0));

    mConnectionString.Reset("IP: ");
    mConnectionString.SetValue(address);
}

namespace Internal {

// Debug_AttribSys_LiveLink console variable: assert when a live link edit fails.
// The original file had it on line 212 and DecodeAttribSysMessage after it (its prints pass
// __LINE__ 230 to 270, its assert 276).
#line 212
static cVarBoolRef kAssertOnLiveLinkError("Debug_AttribSys_LiveLink", "kAssertOnLiveLinkError", "Assert On LiveLink Error", true, NULL);

/**
  \brief Applies a live link edit from the tools when the message is on the given channel, and
         reports (and with kAssertOnLiveLinkError asserts on) a failed edit.
  \param msg      The received message (its "Update" content is the edit).
  \param channel  The channel the edit must come from.
*/
#line 213
// 0x82BEAFF0
void DecodeAttribSysMessage(EA::GameTalk::GameTalkMessage *msg, const char *channel)
{
    if (strcmp(msg->GetChannelId(), channel) != 0)
        return;

    const char *message = static_cast<const char *>(msg->GetContent("Update"));
    if (message == NULL)
        return;

    Attrib::EDecodeResult result = Attrib::DecodeLiveLinkMessage(message);

    // Report the failure; kDecodeObjectAlreadyExists is not reported, but asserts like the
    // others.
    switch (result)
    {
        case Attrib::kDecodeMalformedObjectName:
            XCORE_PRINT("LiveLink", "LiveLink Error! message did not begin with understandable object identifier");
            break;

        case Attrib::kDecodeMalformedFixupList:
            XCORE_PRINT("LiveLink", "LiveLink Error! message did not contain an understandable point fixup list");
            break;

        case Attrib::kDecodeUnableToAllocateEditRecord:
            XCORE_PRINT("LiveLink", "LiveLink Error! failed to find or insert new edit record for message");
            break;

        case Attrib::kDecodeCannotFindObject:
            XCORE_PRINT("LiveLink", "LiveLink Error! object identifier could not be resolved to object (does not exist or not yet loaded)");
            break;

        case Attrib::kDecodeFailedOnInternalInconsistency:
            XCORE_PRINT("LiveLink", "LiveLink Error! live link's internal data structure appears to have become inconsistent with database");
            break;

        case Attrib::kDecodeInvalidOperation:
            XCORE_PRINT("LiveLink", "LiveLink Error! message specified an unrecognized operation");
            break;

        case Attrib::kDecodeFailedToRemoveCollection:
            XCORE_PRINT("LiveLink", "LiveLink Error! message specified collection that could not be removed");
            break;

        case Attrib::kDecodeFailedToRemoveAttribute:
            XCORE_PRINT("LiveLink", "LiveLink Error! message specified attribute that could not be removed");
            break;

        case Attrib::kDecodeFailedToAddCollection:
            XCORE_PRINT("LiveLink", "LiveLink Error! message specified collection that could not be added");
            break;

        case Attrib::kDecodeFailedToAddAttribute:
            XCORE_PRINT("LiveLink", "LiveLink Error! message specified attribute that could not be added");
            break;

        case Attrib::kDecodeFailedToSetAttributeLength:
            XCORE_PRINT("LiveLink", "LiveLink Error! Failed to set attribute length");
            break;
        default:
            break;
    }
    if (kAssertOnLiveLinkError && result != Attrib::kDecodeSuccessful)
        XCORE_ASSERT(0);
}

/**
  \brief The GameTalk message handler: decodes live link edits of the attribute and Neutrino
         tools.
  \param message  The received message.
*/
// 0x82BEB330
void Sk8GameTalkHandler(EA::GameTalk::GameTalkMessage *message)
{
    DecodeAttribSysMessage(message, "AttribSys.xenon");
    DecodeAttribSysMessage(message, "Neutrino.xenon");
}

/**
  \brief Frees the data of a released vault.
  \param kind   What the data is (unused).
  \param id     Its ID (unused).
  \param data   The data.
  \param bytes  Its size (unused).
*/
// 0x82BF62C8
void GarbageCollector::ReleaseData(unsigned char kind, unsigned __int64 id, void *data, unsigned int bytes)
{
    ::operator delete(data);
}

// 0x82BF62D8
GarbageCollector::~GarbageCollector()
{
}

} // namespace Internal

/**
  \brief Tells one listener of the key map about a change.
  \param notify_key_pair  The key and its listener.
*/
// 0x82BEB390
void AttribSys::Monitor::Notifier::operator()(eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *> notify_key_pair)
{
    notify_key_pair.second->OnAttributeChangedNotify(notify_key_pair.first);
}

/**
  \brief Adds a listener told about every change.
  \param notify  The listener.
*/
// 0x82C0DB90
void AttribSys::Monitor::AddNotification(IAttributeChangedNotifiable *notify)
{
    mNotifiableCollection.push_back(notify);
}

/**
  \brief Removes a listener added with AddNotification.
  \param notify  The listener.
*/
// 0x82C07BD8
void AttribSys::Monitor::RemoveNotification(IAttributeChangedNotifiable *notify)
{
    mNotifiableCollection.erase(eastl::find(mNotifiableCollection.begin(), mNotifiableCollection.end(), notify));
}

/**
  \brief Adds a listener told about changes of one key (an attribute, collection or class key).
  \param key     The key.
  \param notify  The listener.
*/
// 0x82C0DC10
void AttribSys::Monitor::AddKeyNotification(unsigned __int64 key, IAttributeChangedNotifiable *notify)
{
    mKeyToNofiableMap.insert(eastl::pair<unsigned __int64 const ,IAttributeChangedNotifiable *>(key, notify));
}

/**
  \brief Removes the listeners of a key.
  \param key     The key.
  \param notify  The listener (unused: every listener of the key is removed).
*/
// 0x82C02F68
void AttribSys::Monitor::RemoveKeyNotification(unsigned __int64 key, IAttributeChangedNotifiable *notify)
{
    AttribKeyMappedtoNotifiableSearchReturnType range = mKeyToNofiableMap.equal_range(key);
    mKeyToNofiableMap.erase(range.first, range.second);
}

/**
  \brief Tells the listeners about a change: those of every change, then those of the key, of the
         collection's key and of its class's key.
  \param c    The changed collection.
  \param key  The changed attribute's key.
*/
// 0x82BFDE48
void AttribSys::Monitor::NotifyAll(const Attrib::Collection *c, unsigned __int64 key)
{
    for (AttribNotifiable_t::iterator it = mNotifiableCollection.begin(); it != mNotifiableCollection.end(); ++it)
        (*it)->OnAttributeChangedNotify(key);

    AttribKeyMappedtoNotifiableSearchReturnType range = mKeyToNofiableMap.equal_range(key);
    eastl::for_each(range.first, range.second, Notifier());

    range = mKeyToNofiableMap.equal_range(Attrib::GetCollectionKey(c));
    eastl::for_each(range.first, range.second, Notifier());

    range = mKeyToNofiableMap.equal_range(Attrib::GetCollectionClassKey(c));
    eastl::for_each(range.first, range.second, Notifier());
}

/// The key of the message telling the tools to refresh (its content is the key too).
static const char *RefreshMessageKey = "refresh";

/// The key of the tweak messages AttribSys sends to the tools.
static const char *UpdateMessageKey = "update";

/**
  \brief The AttribSys edit notifier: tells the listeners about an applied edit.
  \param c    The edited collection.
  \param key  The edited attribute's key.
*/
// 0x82C03008
static void AttribSystemEditNotifier(const Attrib::Collection *c, unsigned __int64 key)
{
    SingletonHolder<AttribSys,DynamicMemorySingletonTypeTraits<AttribSys> >::Get().NotifyAll(c, key);
}

/**
  \brief The AttribSys message sender: sends a tweak message to the tools and has the tool side
         refreshed on the next Update.
  \param message  The message text.
*/
// 0x82BF8C80
static void AttribSystemMessageSender(const char *message)
{
    EA::GameTalk::GameTalkMessage SendUpdateMessage("AttribSys");
    SendUpdateMessage.AddKeyContent(UpdateMessageKey, EA::GameTalk::StringFormat, message, rw::core::stdc::StringLength(message));
    EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.AttribSys", &SendUpdateMessage);
    SingletonHolder<AttribSys,DynamicMemorySingletonTypeTraits<AttribSys> >::Get().RefreshToolSide();
}

/**
  \brief Asks the tools for the attribute changes made so far.
*/
// 0x82BEB3D8
void AttribSys::RequestAttributeSystemChanges()
{
    EA::GameTalk::GameTalkMessage GetLatestMsg("AttribSys");
    GetLatestMsg.AddKeyContent(MessageKey, EA::GameTalk::StringFormat, MessageKey, rw::core::stdc::StringLength(MessageKey));
    EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.AttribSys", &GetLatestMsg);
}

/**
  \brief Starts live editing: when the network is up, opens the GameTalk protocol and registers the
         message handler; sets the AttribSys edit notifier and message sender.
*/
// 0x82C12D98
void AttribSys::InitAttributeSystemSupport()
{
    if (SingletonHolder<Net::Network,DynamicMemorySingletonTypeTraits<Net::Network> >::Instance().IsInited())
    {
        gProtocol = new (kMemCategory_Attrib, "Sk8GameTalkProtocol", EA::Allocator::MEM_PERM) Sk8GameTalkProtocol(kGameTalkPort);
        EA::GameTalk::GameTalkManager::CreateInstance(gProtocol);
        EA::GameTalk::GameTalkManager::GetInstance()->RegisterMessageHandler(Internal::Sk8GameTalkHandler, "");
    }

    Attrib::SetEditNotifier(AttribSystemEditNotifier);
    Attrib::SetMessageSender(AttribSystemMessageSender);
}

/**
  \brief Per-frame update (when the Plasma lock is free): polls GameTalk, updates the protocol's
         on-screen line and sends the pending refresh request to the tools.
*/
// 0x82BF3820
void AttribSys::Update()
{
    if (Fesl::Threads::Instance()->TryEnter())
    {
        if (gProtocol != NULL)
        {
            EA::GameTalk::GameTalkManager::GetInstance()->Poll();
            gProtocol->Update();
        }

        if (mRefreshToolSide)
        {
            EA::GameTalk::GameTalkMessage RefreshMessage("AttribSys");
            RefreshMessage.AddKeyContent(RefreshMessageKey, EA::GameTalk::StringFormat, RefreshMessageKey, rw::core::stdc::StringLength(RefreshMessageKey));
            EA::GameTalk::GameTalkManager::GetInstance()->SendMessage("Tool.AttribSys", &RefreshMessage);
            mRefreshToolSide = false;
        }

        Fesl::Threads::Instance()->Leave();
    }
}

/**
  \brief Loads a vault and the asset dependencies it names (files next to it), then initializes it.
  \param filename  The vault file.
  \return          The vault, or NULL when the file did not load.
*/
// The asserts below pass __LINE__ 507 and 527, as in the binary.
#line 480
// 0x82C07C20
Attrib::Vault *AttribSys::LoadAttributeSystemVault(const char *filename)
{
    unsigned __int64 assetId = Attrib::StringToAssetID(filename);

    // The vault's directory: the file name up to its last '/' or '\'.
    char directory[256];
    rw::core::stdc::StringCopy(directory, filename);
    char *lastSlash = rw::core::stdc::FindLastCharInString(directory, '/');
    if (lastSlash == NULL)
        lastSlash = directory;
    char *lastBackslash = rw::core::stdc::FindLastCharInString(directory, '\\');
    if (lastBackslash == NULL)
        lastBackslash = directory;
    int directoryLength = lastBackslash - directory;
    if (lastSlash - directory > directoryLength)
        directoryLength = lastSlash - directory;
    directory[directoryLength] = '\0';

    xcore::XAllocator &xallocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
    xcore::FileLoader &fileLoader = SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
    unsigned int bytes;
    void *data = fileLoader.SyncLoad(filename, &bytes, 0, 16, &xallocator.GetCoreAllocator(kMemCategory_Attrib));
    if (data == NULL)
        return NULL;

    // The vault takes the loaded data (transient, freed through the garbage collector).
    XCORE_ASSERT(bytes < UINT_MAX);
    Attrib::Vault *vault = new Attrib::Vault(Attrib::Database::GetExportPolicies(), assetId, data, bytes, 1, &SingletonHolder<Internal::GarbageCollector,DynamicMemorySingletonTypeTraits<Internal::GarbageCollector> >::Instance());

    // Load each asset dependency from the vault's directory and hand it to the vault (the vault
    // names its other dependencies itself).
    unsigned int dependencyCount;
    vault->GetDependencyList(dependencyCount);
    for (unsigned int i = 0; i < dependencyCount; ++i)
    {
        const char *dependencyName = vault->GetDependencyName(i);
        if (vault->IsAssetDependency(i) && dependencyName != NULL)
        {
            // <directory>\<dependency name>
            char path[256];
            sprintf(path, "%s\\%s", directory, dependencyName);

            xcore::XAllocator &dependencyXAllocator = SingletonHolder<xcore::XAllocator,StaticMemorySingletonTypeTraits<xcore::XAllocator> >::Get();
            xcore::FileLoader &dependencyFileLoader = SingletonHolder<xcore::FileLoader,DynamicMemorySingletonTypeTraits<xcore::FileLoader> >::Get();
            unsigned int binbytes;
            void *bindata = dependencyFileLoader.SyncLoad(path, &binbytes, 1, 16, &dependencyXAllocator.GetCoreAllocator(kMemCategory_Attrib));
            XCORE_ASSERT(binbytes < UINT_MAX);
            vault->ResolveDependency(i, bindata, binbytes, 1);
        }
    }

    vault->Initialize();
#if defined(SK8_PC)
    DumpAttributesForCheck(filename);
#endif
    return vault;
}

/**
  \brief Not supported: asserts.
*/
#line 536
// 0x82BEB478
void AttribSys::PurgeAttributeSystemVaults()
{
    XCORE_ASSERT(0);
}

} // namespace Sk8

/// The garbage collector singleton's debug name (its allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84461D08
template <>
const char *SingletonHolder<Sk8::Internal::GarbageCollector, DynamicMemorySingletonTypeTraits<Sk8::Internal::GarbageCollector> >::sName = "Sk8::Internal::TheAttributeGarbageCollector";
