// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Hermes: the registry of message handlers (System, and a PortMessage per port and message kind)
/// and message delivery (Message::Send, Message::Enqueue and the EPostman event that posts a
/// queued message).
///
/// Asserts report __LINE__: the #line directives in front of them give them the line numbers of
/// the shipped file.
///
/// EPostman::Print, System's operator new and delete, System::Get, System::~System and
/// TablePolicy::GrowRequest are inline: the binary has them as inline (COMDAT) functions, whose
/// string literals the compiler pools with those of other inline code (one "Hermes::System" and
/// one __FILE__ copy for all of them), unlike the literals of this file's other functions.

#include "eventsys/runtime/hermes.h"
#include "eventsysinternal.h"
#include "EASTL/map.h"
#include "EASTL/vector.h"

namespace Hermes {

/**
  \brief The event that posts a queued message (Message::Enqueue).

  Create builds it in the event queue of the given priority with a copy of the message embedded
  right behind it; when the queue runs the event (destroys it), the destructor sends the copy to
  the port it was queued for. Events live in their queue's buffer, so deleting one frees nothing.
*/
class EPostman : public EventSys::Event
{
    Message *mMessage;      ///< The copy of the message, in the event queue behind this event.

public:
    /// Constructs in place (in the event queue's buffer).
    static void *operator new(unsigned int size, void *ptr);

    /// Does nothing: the event queue owns the memory.
    static void operator delete(void *ptr);

    static void operator delete(void *mem, void *ptr);

    /// Queues a copy of \a message on event queue \a queue_index (one queue per priority).
    static void Create(Message *message, int queue_index);

private:
    EPostman(Message *message, int queue_index);

    /// Sends the message copy to its port (the queue runs an event by destroying it).
    virtual ~EPostman();

    /// Prints "Hemes::EPostman::<message class name>" (sic) and returns the end of the event.
    virtual const void *Print() const;

    /// \return  The message's class name, or "Hemes::EPostman" when the kind is not registered.
    virtual const char *GetEventName() const;
};

/**
  \brief The handlers registered on one port for one message kind, called in registration
  order for every message of that kind sent to the port.
*/
class PortMessage
{
public:
    /**
      \brief The handler list: registrations by value, room for 8 reserved up front, doubled
      when full.
    */
    class Handlers : public eastl::vector<Handler, EventSys::Internal::eastl_alloc>
    {
        typedef eastl::vector<Handler, EventSys::Internal::eastl_alloc> base;

    public:
        Handlers();

        // The destructor is the implicit one (compiler-generated in the binary: 0x83728368).
    };

private:
    PortMessage::Handlers mHandlers;

public:
    static void *operator new(unsigned int size, void *ptr);

    /// Allocates from the EventSys allocator, named "Hermes::PortMessage".
    static void *operator new(unsigned int size);

    static void operator delete(void *mem, void *ptr);

    static void operator delete(void *mem, unsigned int size);

    PortMessage();

    ~PortMessage();

    /// Prints the kind and key of every handler.
    void Print();

    /// Appends a copy of \a handler.
    void RegisterHandler(Handler &handler);

    /// Removes the handler registered under \a key (asserts that there is one).
    void UnregisterHandler(_h_HHANDLER__ *key);

    /// Makes the handler registered under \a key take only its own message ID (\a enabled) or any.
    void SetIDFilter(_h_HHANDLER__ *key, bool enabled);

    /// Calls every handler that takes \a msg.
    void HandleMessage(Message *msg);

    /// \return  Whether no handler is registered.
    bool IsEmpty();
};

/**
  \brief The registry of Hermes handlers (one instance, made by Init and reached through Get).

  mPortMessageMap finds the PortMessage of a (port, message kind) pair from the pair's 64-bit
  key (CreateKey); mPortKeyMap finds where a handler is registered from its key, so that
  Handler::Destroy and Handler::SetIDFilter can reach it. Handler and Message use the private
  members.
*/
class System
{
    friend class Handler;
    friend class Message;

public:
    enum
    {
        kPrimeSize_PortMessageMap = 499,    ///< Fixed size of mPortMessageMap (a prime).
    };

    /// How mPortMessageMap allocates, sizes and indexes its table (the table never grows).
    class TablePolicy
    {
    public:
        /// Allocates table memory from the EventSys allocator, named "Hermes::System::TablePolicy".
        static void *Alloc(unsigned int bytes);

        static void Free(void *ptr, unsigned int bytes);

        /// \return  \a entries: the table has one node per entry.
        static unsigned int TableSize(unsigned int entries);

        /// Fails an assert (raise EVENTSYS_USER_PORTMESSAGE_MAP_WORST_COLLISION or
        /// EVENTSYS_USER_MAX_PORTMESSAGE_MAPS) and returns \a currententries: no growth.
        static unsigned int GrowRequest(unsigned int currententries, bool collisionoverflow);

        /// \return  The key rotated down to 32 bits by \a keyShift, modulo \a tableSize.
        static unsigned int KeyIndex(unsigned __int64 k, unsigned int tableSize, unsigned int keyShift);

        /// \return  \a index modulo \a tableSize.
        static unsigned int WrapIndex(unsigned int index, unsigned int tableSize, unsigned int keyShift);
    };

    /// (port, message kind) key -> the PortMessage of that pair.
    typedef EventSys::Internal::vechashmap64<PortMessage, System::TablePolicy, 64> PortMessageMap;

    /// Handler key -> the (port, message kind) key and PortMessage the handler is registered in.
    class PortKeyMap : public eastl::map<_h_HHANDLER__ *, PortKey, eastl::less<_h_HHANDLER__ *>, EventSys::Internal::eastl_alloc>
    {
        typedef eastl::map<_h_HHANDLER__ *, PortKey, eastl::less<_h_HHANDLER__ *>, EventSys::Internal::eastl_alloc> base;

    public:
        PortKeyMap();

        // The destructor is the implicit one (compiler-generated in the binary: 0x837283D0).
    };

private:
    static System *mObj;                ///< The instance (Init/Shutdown).
    PortMessageMap mPortMessageMap;
    System::PortKeyMap mPortKeyMap;

public:
    static void *operator new(unsigned int size, void *ptr);

    /// Allocates from the EventSys allocator, named "Hermes::System".
    static void *operator new(unsigned int size);

    static void operator delete(void *mem, void *ptr);

    static void operator delete(void *mem, unsigned int size);

    /// Creates the instance (asserts that there is none yet).
    static void Init();

    /// Destroys the instance (asserts that there is one).
    static void Shutdown();

    /// \return  The instance (asserts "mObj != 0").
    static System &Get();

private:
    /// \return  The bits of \a port (even bits) and \a messageID (odd bits) interleaved.
    static unsigned __int64 CreateKey(EventSys::Hash32 port, EventSys::Hash32 messageID);

    /// Prints the handlers of every PortMessage.
    void Print();

    void AddPortMessage(unsigned __int64 key, PortMessage *pm);

    void RemovePortMessage(unsigned __int64 key);

    /// \return  The PortMessage of \a key, or NULL.
    PortMessage *FindPortMessage(unsigned __int64 key);

    System::PortKeyMap &GetPortKeyMap();

    System();

    /// Asserts that no handler is registered any more.
    ~System();
};

} // namespace Hermes

namespace Hermes {
namespace Registry {

// Defined in the generated message table (sk8generated eventsys/messages/messagedefs.cpp); no
// header declares it.
const MessageDef *LookupMessage(EventSys::Hash32 key);

} // namespace Registry

unsigned int Handler::mKeyNext = 1;

} // namespace Hermes

/// Number of handlers registered (on all ports); Handler::Count.
static int TotalNumHermesHandlers;

namespace Hermes {

System *System::mObj;

/// Sizes of the posting event and of the handler lists.
enum
{
    /// EPostman's event size: sizeof(EPostman) rounded up to the event queues' 16-byte alignment.
    kPostmanEventSize = 16,

    /// Handlers a new PortMessage has room for.
    kInitialHandlerCapacity = 8,

    /// Size in bytes from which growing a handler list prints a warning.
    kHandlerBufferWarningSize = 1024
};

// 0x83721430
void *EPostman::operator new(unsigned int size, void *ptr)
{
    return ptr;
}

// 0x837214C8
void EPostman::operator delete(void *ptr)
{
}

/**
  \brief Queues a copy of a message: builds an EPostman in the event queue of the priority, which
  embeds the copy behind itself.
  \param message      The message.
  \param queue_index  The event queue (priority).
*/
// 0x83725820
void EPostman::Create(Message *message, int queue_index)
{
    new (Allocate(sizeof(EPostman), queue_index)) EPostman(message, queue_index);
}

/**
  \brief Copies the message into the event queue right behind the event.
  \param message      The message.
  \param queue_index  The event queue the event was built in.
*/
// 0x83721438
EPostman::EPostman(Message *message, int queue_index)
    : EventSys::Event(kPostmanEventSize)
{
#if defined(SK8_PC)
    // An overflow reported by EmbedField prints the queue, this event included, before the field
    // pointer is stored: Print must not read an uninitialised mMessage (the final build's Print
    // does not read it at all).
    mMessage = NULL;
#endif
    mMessage = static_cast<Message *>(EmbedField(queue_index, message, message->mSize));
}

/**
  \brief Runs the event: sends the message copy to the port it was queued for.
*/
// 0x8372C2D0
EPostman::~EPostman()
{
    mMessage->Send(mMessage->mPort);
}

/**
  \brief Prints the event (with the class name of the message it carries).
  \return  The end of the event: the next event in the queue.
*/
// 0x837214D0
inline const void *EPostman::Print() const
{
    const char *name = "?";
#if defined(SK8_PC)
    if (mMessage == NULL)
    {
        Sk8::EventSysPrint("Hemes::EPostman::%s\n", "(being created)");
        return reinterpret_cast<const char *>(this) + fEventSize;
    }
#endif
    const MessageDef *def = Registry::LookupMessage(mMessage->mKind);
    if (def != NULL && def->Name != NULL)
        name = def->Name;

    Sk8::EventSysPrint("Hemes::EPostman::%s\n", name);
    return reinterpret_cast<const char *>(this) + fEventSize;
}

// 0x83721550
const char *EPostman::GetEventName() const
{
    const MessageDef *def = Registry::LookupMessage(mMessage->mKind);
    if (def != NULL && def->Name != NULL)
        return def->Name;
    return "Hemes::EPostman";
}

// 0x837215A0
void *PortMessage::operator new(unsigned int size)
{
    return EventSys::Internal::Alloc(size, "Hermes::PortMessage");
}

// 0x837215C8
void PortMessage::operator delete(void *mem, unsigned int size)
{
    EventSys::Internal::Free(mem, size, "Hermes::PortMessage");
}

// 0x8372DC40
PortMessage::PortMessage()
{
    mHandlers.reserve(kInitialHandlerCapacity);
}

// 0x8372A690
PortMessage::~PortMessage()
{
}

// 0x83725890
bool PortMessage::IsEmpty()
{
    return mHandlers.size() == 0;
}

// 0x83728350
PortMessage::Handlers::Handlers()
{
}

// 0x837215F8
inline void *System::operator new(unsigned int size)
{
    return EventSys::Internal::Alloc(size, "Hermes::System");
}

// 0x83721620
inline void System::operator delete(void *mem, unsigned int size)
{
    EventSys::Internal::Free(mem, size, "Hermes::System");
}

// 0x83721650
inline System &System::Get()
{
#line 133
    XCORE_ASSERT(mObj != 0);
    return *mObj;
}

// 0x837216A8
void *System::TablePolicy::Alloc(unsigned int bytes)
{
    return EventSys::Internal::Alloc(bytes, "Hermes::System::TablePolicy");
}

// 0x837216D0
void System::TablePolicy::Free(void *ptr, unsigned int bytes)
{
    EventSys::Internal::Free(ptr, bytes, "Hermes::System::TablePolicy");
}

// 0x83721700
unsigned int System::TablePolicy::TableSize(unsigned int entries)
{
    return entries;
}

/**
  \brief Called when the port/message table is full or a probe chain got too long: the table has
  a fixed size, so this only reports which configuration value to raise.
  \param currententries     The table size.
  \param collisionoverflow  Whether a chain got too long (else the table is full).
  \return                   \a currententries: the table is rebuilt at the same size.
*/
// 0x83721708
inline unsigned int System::TablePolicy::GrowRequest(unsigned int currententries, bool collisionoverflow)
{
    if (collisionoverflow)
    {
#line 154
        XCORE_ASSERT(!"too many collisions in hermes handler mappings, increase EVENTSYS_USER_PORTMESSAGE_MAP_WORST_COLLISION.");
    }
    else
    {
#line 159
        XCORE_ASSERT(!"too many hermes port/message combinations, increase EVENTSYS_USER_MAX_PORTMESSAGE_MAPS.");
    }

    return currententries;
}

// 0x837258C0
unsigned int System::TablePolicy::KeyIndex(unsigned __int64 k, unsigned int tableSize, unsigned int keyShift)
{
    return EventSys::Internal::RotateNTo32(k, keyShift) % tableSize;
}

// 0x83721770
unsigned int System::TablePolicy::WrapIndex(unsigned int index, unsigned int tableSize, unsigned int keyShift)
{
    return index % tableSize;
}

// 0x8372A6E8
System::PortKeyMap::PortKeyMap()
{
}

/**
  \brief Creates the registry with an empty port/message table of its fixed size.
*/
// 0x8372A718
System::System()
    : mPortMessageMap(kPrimeSize_PortMessageMap)
{
}

// 0x8372A798
inline System::~System()
{
#line 201
    XCORE_ASSERT_MSG(mPortMessageMap.Size() == 0, "Hermes handlers still registered");
    XCORE_ASSERT_MSG(mPortKeyMap.empty(), "Hermes handlers still registered");
}

/**
  \brief Starts Hermes: creates the handler registry.
*/
// 0x8372C380
void Init()
{
    System::Init();
}

/**
  \brief Stops Hermes: destroys the handler registry (every handler should be destroyed by now).
*/
// 0x8372DC88
void Shutdown()
{
#line 217
    XCORE_ASSERT_MSG(TotalNumHermesHandlers == 0, "ERROR: Hermes::Handlers still registered during shutdown");
    System::Shutdown();
}

/**
  \brief Appends a copy of a handler; when the list is full its room is doubled first.
  \param handler  The handler.
*/
// 0x8372F660
void PortMessage::RegisterHandler(Handler &handler)
{
    ++TotalNumHermesHandlers;

    if (mHandlers.size() == mHandlers.capacity())
    {
        const unsigned int newCapacity = mHandlers.capacity() * 2;
        if (newCapacity * sizeof(Handler) >= kHandlerBufferWarningSize)
            Sk8::EventSysPrint("WARNING: Hermes::PortMessage::RegisterHandler() is reallocating handler buffer, and it's getting big. Is this a handler leak?\n");
        mHandlers.reserve(newCapacity);
    }

    mHandlers.push_back(handler);

    if (EventSys::Debug::IsVerbose(EventSys::Debug::VERBOSE_MESSAGES))
    {
        const MessageDef *def = Registry::LookupMessage(handler.mKind);
        if (def != NULL)
            Sk8::EventSysPrint("Hermes::Handler %d created for %s\n", handler.mKey, def->Name);
    }
}

/**
  \brief Removes the handler registered under a key.
  \param key  The handler's key.
*/
// 0x8372DCE0
void PortMessage::UnregisterHandler(_h_HHANDLER__ *key)
{
    --TotalNumHermesHandlers;

    for (Handlers::iterator handler = mHandlers.begin(); handler != mHandlers.end(); ++handler)
    {
        if (handler->mKey == key)
        {
            if (EventSys::Debug::IsVerbose(EventSys::Debug::VERBOSE_MESSAGES))
            {
                const MessageDef *def = Registry::LookupMessage(handler->mKind);
                if (def != NULL)
                    Sk8::EventSysPrint("Hermes::Handler %d removed for %s\n", handler->mKey, def->Name);
            }

            mHandlers.erase(handler);
            return;
        }
    }

#line 280
    XCORE_ASSERT(!"Invalid handler key");
}

// 0x837258F8
void PortMessage::Print()
{
    for (Handlers::iterator handler = mHandlers.begin(); handler != mHandlers.end(); ++handler)
    {
        const MessageDef *def = Registry::LookupMessage(handler->mKind);
        if (def == NULL)
            Sk8::EventSysPrint("Hermes::Handler of <unknown %x> HHANDLER %d\n", handler->mKind.Value, handler->mKey);
        else
            Sk8::EventSysPrint("Hermes::Handler of %s HHANDLER %d \n", def->Name, handler->mKey);
    }
}

/**
  \brief Sets whether the handler registered under a key takes only messages with its own ID.
  \param key      The handler's key (nothing happens when no handler has it).
  \param enabled  true: only its ID; false: any ID.
*/
// 0x83725970
void PortMessage::SetIDFilter(_h_HHANDLER__ *key, bool enabled)
{
    for (Handlers::iterator handler = mHandlers.begin(); handler != mHandlers.end(); ++handler)
    {
        if (handler->mKey == key)
        {
            handler->mNoFilter = !enabled;
            return;
        }
    }
}

/**
  \brief Calls, in registration order, every handler that takes the message (same kind, and the
  same ID unless the handler takes any).
  \param msg  The message.
*/
// 0x837259B0
void PortMessage::HandleMessage(Message *msg)
{
    for (Handlers::iterator handler = mHandlers.begin(); handler != mHandlers.end(); ++handler)
    {
        if (EventSys::Debug::IsVerbose(EventSys::Debug::VERBOSE_MESSAGES))
        {
            const MessageDef *def = Registry::LookupMessage(handler->mKind);
            if (def != NULL)
                Sk8::EventSysPrint("Hermes::Message received %s at handler %d\n", def->Name, handler->mKey);
        }

        handler->Call(msg);
    }
}

// 0x8372A820
void System::Init()
{
#line 338
    XCORE_ASSERT(Hermes::System::mObj == 0);
    mObj = new System;
}

// 0x8372C388
void System::Shutdown()
{
#line 344
    XCORE_ASSERT(Hermes::System::mObj != 0);
    delete mObj;
    mObj = NULL;
}

/**
  \brief Makes the key of a (port, message kind) pair by interleaving their bits (a Morton code).
  \param port       The port.
  \param messageID  The message kind.
  \return           The port's bits in the even bit positions, the kind's in the odd ones.
*/
// 0x83721788
unsigned __int64 System::CreateKey(EventSys::Hash32 port, EventSys::Hash32 messageID)
{
    // Spread the 32 bits of each value out to every other bit of 64: halve the distance between
    // groups of bits in each step (16-bit groups 16 apart, then bytes 8 apart, and so on).
    unsigned __int64 portBits = port.Value;
    portBits = (portBits | (portBits << 16)) & 0x0000FFFF0000FFFFULL;
    portBits = (portBits | (portBits << 8)) & 0x00FF00FF00FF00FFULL;
    portBits = (portBits | (portBits << 4)) & 0x0F0F0F0F0F0F0F0FULL;
    portBits = (portBits | (portBits << 2)) & 0x3333333333333333ULL;
    portBits = (portBits | (portBits << 1)) & 0x5555555555555555ULL;

    unsigned __int64 messageBits = messageID.Value;
    messageBits = (messageBits | (messageBits << 16)) & 0x0000FFFF0000FFFFULL;
    messageBits = (messageBits | (messageBits << 8)) & 0x00FF00FF00FF00FFULL;
    messageBits = (messageBits | (messageBits << 4)) & 0x0F0F0F0F0F0F0F0FULL;
    messageBits = (messageBits | (messageBits << 2)) & 0x3333333333333333ULL;
    messageBits = (messageBits | (messageBits << 1)) & 0x5555555555555555ULL;

    return portBits | (messageBits << 1);
}

// 0x8372C420
void System::AddPortMessage(unsigned __int64 key, PortMessage *pm)
{
    mPortMessageMap.Add(key, pm);
}

// 0x8372C428
void System::RemovePortMessage(unsigned __int64 key)
{
    mPortMessageMap.Remove(key);
}

/**
  \brief Prints the handlers of every port and message kind.
*/
// 0x837283D8
void System::Print()
{
    // GetNextValidIndex(i) looks from i + 1 on, so the walk starts from index -1.
    for (unsigned int index = mPortMessageMap.GetNextValidIndex(static_cast<unsigned int>(-1));
         mPortMessageMap.ValidIndex(index);
         index = mPortMessageMap.GetNextValidIndex(index))
    {
        mPortMessageMap.GetPtrAtIndex(index)->Print();
    }
}

// 0x8372A930
PortMessage *System::FindPortMessage(unsigned __int64 key)
{
    return mPortMessageMap.Find(key);
}

// 0x837218E8
System::PortKeyMap &System::GetPortKeyMap()
{
    return mPortKeyMap;
}

/**
  \brief Posts the message to a port when the event queue of a priority runs: a copy is queued.
  \param port         The port.
  \param queue_index  The event queue (priority).
*/
// 0x83725A78
void Message::Enqueue(EventSys::Hash32 port, int queue_index)
{
    mPort = port;
#line 412
    XCORE_ASSERT_MSG(mSize != 0, "Didn't expect a message size of zero");
    EPostman::Create(this, queue_index);
}

/**
  \brief Sends the message to a port now: the handlers registered there for its kind are called.
  \param port  The port.
*/
// 0x8372A938
void Message::Send(EventSys::Hash32 port)
{
    mPort = port;
    const unsigned __int64 key = System::CreateKey(mPort, mKind);
    PortMessage *portMessage = System::Get().FindPortMessage(key);
    if (portMessage != NULL)
        portMessage->HandleMessage(this);
}

/**
  \brief Registers this handler on a port: adds it to the handler list of the port and its
  message kind (created on first use) and records where it went under its key.
  \param port  The port.
  \return      The handler's key (NULL: nothing was registered).
*/
// 0x83731580
_h_HHANDLER__ *Handler::_AddToPort(EventSys::Hash32 port)
{
    _h_HHANDLER__ *key = mKey;
    if (key != NULL)
    {
        const unsigned __int64 portMessageKey = System::CreateKey(port, mKind);
        PortMessage *portMessage = System::Get().FindPortMessage(portMessageKey);
        if (portMessage == NULL)
        {
            portMessage = new PortMessage;
            System::Get().AddPortMessage(portMessageKey, portMessage);
        }

        PortKey portKey;
        portKey.key = portMessageKey;
        portKey.pm = portMessage;
        System::PortKeyMap &portKeyMap = System::Get().GetPortKeyMap();
        portKeyMap[key] = portKey;

        portMessage->RegisterHandler(*this);
    }

    return key;
}

/**
  \brief Unregisters the handler with a key; the handler list of its port and kind is destroyed
  when it was the last one.
  \param key  The handler's key (NULL: nothing happens).
*/
// 0x8372DDF8
void Handler::Destroy(_h_HHANDLER__ *key)
{
    if (key != NULL)
    {
        System::PortKeyMap &portKeyMap = System::Get().GetPortKeyMap();
        System::PortKeyMap::iterator entry = portKeyMap.find(key);
        if (entry != portKeyMap.end())
        {
            PortMessage *portMessage = entry->second.pm;
            const unsigned __int64 portMessageKey = entry->second.key;
            portMessage->UnregisterHandler(key);
            if (portMessage->IsEmpty())
            {
                System::Get().RemovePortMessage(portMessageKey);
                delete portMessage;
            }

            portKeyMap.erase(entry);
        }
        else
        {
#line 488
            XCORE_ASSERT(!"Hermes: PortMessage not found on handler unregistration");
        }
    }
}

/**
  \brief Sets whether the handler with a key takes only messages with its own ID.
  \param key      The handler's key (NULL or unknown: nothing happens).
  \param enabled  true: only its ID; false: any ID.
*/
// 0x83728518
void Handler::SetIDFilter(_h_HHANDLER__ *key, bool enabled)
{
    if (key != NULL)
    {
        System::PortKeyMap &portKeyMap = System::Get().GetPortKeyMap();
        System::PortKeyMap::iterator entry = portKeyMap.find(key);
        if (entry != portKeyMap.end())
            entry->second.pm->SetIDFilter(key, enabled);
    }
}

// 0x837218F0
int Handler::Count()
{
    return TotalNumHermesHandlers;
}

// 0x837285D8
void Handler::Print()
{
    System::Get().Print();
}

/**
  \brief Builds the message described by static data and sends or posts it.
  \param msgdata  The message's static data (kind and port).
  \param posted   Whether to post it (queue it) rather than send it.
*/
// 0x83721900
void Deliver(StaticData *msgdata, bool posted)
{
    const MessageDef *def = Registry::LookupMessage(msgdata->fMessageKind);
    if (def != NULL)
        def->Construct(msgdata, posted);
}

} // namespace Hermes
