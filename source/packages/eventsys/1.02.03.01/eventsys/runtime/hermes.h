// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Hermes: EventSys's message passing. Messages are posted to a port; every handler registered on
/// that port for the message's kind (and ID, unless the handler takes all IDs) is called with it.

#ifndef EVENTSYS_RUNTIME_HERMES_H
#define EVENTSYS_RUNTIME_HERMES_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys.h"

#include <string.h>

namespace Hermes {

/// Opaque type behind a handler key (Handler::Create's result, the handle SmartHandle owns).
struct _h_HHANDLER__
{
    int unused;
};

class PortMessage;
struct StaticData;

/**
  \brief The fixed header every Hermes message starts with: what kind it is, where it is going,
  how large the whole message is and which ID it carries (handlers may filter on the ID).
*/
class Message
{
    EventSys::Hash32 mKind;     ///< Message kind (hash of the message class name).
    EventSys::Hash32 mPort;     ///< Port the message was posted to.
    unsigned int mSize;         ///< Size of the whole message, header included.
    unsigned int mID;           ///< Message ID (0 when none).

public:
    void Send(EventSys::Hash32 port);

    /// \return  Size of the whole message in bytes.
    unsigned int GetSize() const
    {
        return mSize;
    }

    /// \return  The message's kind.
    EventSys::Hash32 GetKind() const
    {
        return mKind;
    }

    /// \return  The message's ID.
    unsigned int GetID() const
    {
        return mID;
    }

    Message &SetID(unsigned int);

protected:
    /**
      \brief Fills in the header of a message about to be posted.
      \param kind  The message class's kind.
      \param size  Size of the whole message.
      \param id    Message ID (0 when none).
    */
    Message(EventSys::Hash32 kind, unsigned int size, unsigned int id)
        : mKind(kind),
          mPort(),
          mSize(size),
          mID(id)
    {
    }

    ~Message()
    {
    }

    void Enqueue(EventSys::Hash32 port, int queue_index);

    // The posting event reads the header (size, port, kind) of the message it carries.
    friend class EPostman;
};

/**
  \brief One registration of a callback for a message kind on a port.

  The handler is stored by value in the port's handler list; Buffer holds whatever the callback
  needs (a function pointer, or a member function pointer and the object to call it on).
*/
class Handler
{
    typedef void (*Callback)(const Message *, Handler *);
    unsigned int Buffer[8];         ///< Callback data (function or member function pointer, object).
    /// Buffer slot of the object of a member-function registration: after the member function pointer, which is
    /// 4 bytes in the MSVC ABI (single inheritance) but 8 in the Itanium ABI of the Linux build (SK8_PC).
    enum { kObjectSlot = 4 };
    Callback CallFn;                ///< Calls the user's function with Buffer's contents.
    EventSys::Hash32 mKind;         ///< Kind of message this handler takes.
    _h_HHANDLER__ *mKey;            ///< Unique key the registration is found by.
    unsigned int mID;               ///< Message ID to accept (unless mNoFilter).
    bool mNoFilter;                 ///< Accept every message of mKind whatever its ID.
    static unsigned int mKeyNext;   ///< Next key to hand out.

public:
    static void Destroy(_h_HHANDLER__ *key);

    static void SetIDFilter(_h_HHANDLER__ *key, bool enabled);

    static int Count();

    static void Print();

    static _h_HHANDLER__ *Create(EventSys::Hash32, void (*)(const Message &), EventSys::Hash32, unsigned int);

    /**
      \brief Registers \a handler, to be called on \a that, for messages of kind Msg posted to \a port.
      \param that     Object the member function is called on.
      \param handler  Member function taking the message.
      \param port     Port to listen on.
      \param id       Message ID to accept.
      \return         Key of the registration (give it to Destroy, or keep it in a SmartHandle).
    */
    template <typename Msg, typename T, typename Base>
    static _h_HHANDLER__ *Create(T *that, void (Base::*handler)(const Msg &), EventSys::Hash32 port, unsigned int id)
    {
        Handler registration;
        static_assert(sizeof(handler) <= kObjectSlot * sizeof(unsigned int), "member function pointer too large");
        registration.Buffer[kObjectSlot] = reinterpret_cast<unsigned int>(that);
        *reinterpret_cast<void (Base::**)(const Msg &)>(&registration.Buffer[0]) = handler;
        registration.mID = id;
        registration.mKey = reinterpret_cast<_h_HHANDLER__ *>(mKeyNext++);
        registration.CallFn = &MemberHandler<Msg, T, Base>::Call;
        registration.mKind = Msg::_GetKind();
        return registration._AddToPort(port);
    }

    /**
      \brief Registers the function \a handler for messages of kind Msg posted to \a port.
      \param handler  Function taking the message.
      \param port     Port to listen on.
      \param id       Message ID to accept.
      \return         Key of the registration.
    */
    template <typename Msg>
    static _h_HHANDLER__ *Create(void (*handler)(const Msg &), EventSys::Hash32 port, unsigned int id)
    {
        Handler registration;
        registration.Buffer[0] = reinterpret_cast<unsigned int>(handler);
        registration.mID = id;
        registration.mKey = reinterpret_cast<_h_HHANDLER__ *>(mKeyNext++);
        registration.CallFn = &StaticHandler<Msg>::Call;
        registration.mKind = Msg::_GetKind();
        return registration._AddToPort(port);
    }

    /// Copies a registration (the handler lists keep them by value).
    Handler(const Handler &src)
    {
        memcpy(this, &src, sizeof(Handler));
    }

    /// An empty registration: no callback, kind 0.
    Handler()
    {
        memset(this, 0, sizeof(Handler));
    }

private:
    /// Calls a member function stored by Create: Buffer[0] is the member function, Buffer[kObjectSlot] the object.
    template <typename Msg, typename T, typename Base>
    struct MemberHandler
    {
        static void Call(const Message *msg, Handler *handler)
        {
            T *object = reinterpret_cast<T *>(handler->Buffer[kObjectSlot]);
            void (Base::*method)(const Msg &) = *reinterpret_cast<void (Base::**)(const Msg &)>(&handler->Buffer[0]);
            (object->*method)(*static_cast<const Msg *>(msg));
        }
    };

    /// Calls a function stored by Create: Buffer[0] is the function.
    template <typename Msg>
    struct StaticHandler
    {
        static void Call(const Message *msg, Handler *handler)
        {
            void (*function)(const Msg &) = reinterpret_cast<void (*)(const Msg &)>(handler->Buffer[0]);
            function(*static_cast<const Msg *>(msg));
        }
    };

    /**
      \brief Delivers \a msg if this handler takes it: the same kind, and the same ID unless the
      handler takes every ID.
    */
    void Call(const Message *msg)
    {
        if (msg->GetKind().Value == mKind.Value && (msg->GetID() == mID || mNoFilter))
            CallFn(msg, this);
    }

    _h_HHANDLER__ *_AddToPort(EventSys::Hash32 port);

    // The port's handler list reads and edits the registrations (kind, key, ID filter).
    friend class PortMessage;
};

/// A message with no payload of its own.
class MGeneric : public Message
{
public:
    static unsigned int _GetSize();

    static EventSys::Hash32 _GetKind();

    MGeneric(unsigned int);

    void Post(EventSys::Hash32, int);

    ~MGeneric();
};

/// Description of a message class (the generated message definitions table).
struct MessageDef
{
    typedef void (*Constructor)(const StaticData *, bool);
    unsigned int Kind;                          ///< Message kind.
    const char *Name;                           ///< Message class name.
    unsigned int Properties;                    ///< MessageProperties flags.
    Constructor Construct;                      ///< Builds the message from its static data.
    unsigned int PublicFieldCount;              ///< Number of entries in PublicFields.
    const EventSys::FieldDef *PublicFields;     ///< Fields visible to tools.
    unsigned int StaticDataSize;                ///< Size of the message's StaticData.

    bool IsExported() const;

    bool IsPersistent() const;
};

/// MessageDef::Properties flags.
enum MessageProperties
{
    IS_PERSISTENT = 1,
    IS_EXPORTED = 2,
};

/// A (port, message kind) key and the handler list registered for it.
struct PortKey
{
    unsigned __int64 key;
    PortMessage *pm;
};

/**
  \brief Owns one handler registration: destroys it when reassigned, released or destroyed.
*/
class SmartHandle
{
    _h_HHANDLER__ *mHandle;

public:
    SmartHandle(_h_HHANDLER__ *);

    SmartHandle()
        : mHandle(NULL)
    {
    }

    ~SmartHandle()
    {
        Release();
    }

    /**
      \brief Takes ownership of \a rhs, destroying the registration held until now.
      \param rhs  A handler key (Handler::Create's result), or NULL.
      \return     This handle.
    */
    const SmartHandle &operator=(_h_HHANDLER__ *rhs)
    {
        if (mHandle != rhs)
        {
            Release();
            mHandle = rhs;
        }

        return *this;
    }

    /**
      \brief Same as assignment: takes ownership of \a handle, destroying the previous registration.
      \param handle  A handler key, or NULL.
    */
    void Set(_h_HHANDLER__ *handle)
    {
        if (mHandle != handle)
        {
            Release();
            mHandle = handle;
        }
    }

    void Clear();

    /// Destroys the registration held, if any.
    void Release()
    {
        if (mHandle != NULL)
        {
            Handler::Destroy(mHandle);
            mHandle = NULL;
        }
    }
};

/// The persistent part of a message: its kind and the port it goes to.
struct StaticData
{
    EventSys::Hash32 fMessageKind;
    EventSys::Hash32 fMessagePort;

    StaticData(EventSys::Hash32, EventSys::Hash32);

    StaticData();
};

void Init();

void Shutdown();

void Deliver(StaticData *msgdata, bool posted);

} // namespace Hermes

#endif // EVENTSYS_RUNTIME_HERMES_H
