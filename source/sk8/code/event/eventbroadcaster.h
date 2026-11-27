// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Event broadcasters, the game's front end to Hermes messaging: they post messages to a port, on
/// the event queue of each message's kind, and register member functions as message handlers.

#ifndef EVENT_EVENTBROADCASTER_H
#define EVENT_EVENTBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eathread/eathread_mutex.h"
#include "eathread/eathread_atomic.h"
#include "eventsys/runtime/hermes.h"
#include "xcore/impl/assert.h"
#include "xcore/containers/xvector.h"
#include "memory.h"
#line 19
namespace Sk8 {
namespace Events {
namespace Queues {

/// Base of the broadcasters: posts to, and registers handlers on, the port given with each call.
class cEventBroadcaster
{
public:
    void RemoveHandler(Hermes::_h_HHANDLER__ *);

    /// Posts msg to port, on the event queue of its kind (Msg::kQueue).
    // 0x827FD5B0: SendPortMsg<cMsgAssetPresDRegSchema>
    template <typename Msg>
    void SendPortMsg(Msg &msg, EventSys::Hash32 port)
    {
        msg.Post(port);
    }

    /// Registers handler, called on container, for the Msg messages posted to port with ID id.
    // 0x828E7F88: AddHandler<cMsgPlayMenuSound, Sk8::Audio::AudioSystem, Sk8::Audio::AudioSystem>
    template <typename Msg, typename Container, typename ContainerBase>
    Hermes::_h_HHANDLER__ *AddHandler(Container *container, void (ContainerBase::*handler)(const Msg &), EventSys::Hash32 port, unsigned int id)
    {
        return Hermes::Handler::Create<Msg, Container, ContainerBase>(container, handler, port, id);
    }
};

/// The event queues (Hermes queue indices) messages are posted on; each message kind has one (kQueue).
enum eEventQueue
{
    eEQJuiceThread = 0,
    eEQGeneral = 1,
    eEQSimulationThread = 2,
    eEQPresentationThread = 3,
    eEQGameSim = 4,
    eEQGamePres = 5,
    eEQGameInput = 6,
    eEQChallenge = 7,
    eEQFrontEnd = 8,
    eEQWorldPainter = 9,
    eEQAudio = 10,
    eEQCount = 11,
};

/// A broadcaster bound to one port and one event queue, which Dispatch flushes.
class cSinglePortBroadcaster : public cEventBroadcaster
{
    EventSys::Hash32 BroadcasterPort;
    eEventQueue QueueID;

public:
    cSinglePortBroadcaster(EventSys::Hash32, eEventQueue);

    // 0x828BCCE8
    cSinglePortBroadcaster(const char *port, eEventQueue queueID) : BroadcasterPort(port), QueueID(queueID) {}

    // 0x828BCD50
    virtual ~cSinglePortBroadcaster() {}

    // 0x8280A288: SendMsg<cMsgAssetPresDRegSchema>
    template <typename Msg>
    void SendMsg(Msg &msg)
    {
        // Posts msg to this broadcaster's port: its kind must belong to this broadcaster's queue.
        XCORE_ASSERT(int(msg.kQueue) == int(this->QueueID));
        SendPortMsg(msg, BroadcasterPort);
    }

    /// Registers handler, called on container, for the Msg messages posted to this broadcaster's
    /// port with ID id; returns the key of the registration.
    // 0x828F5030: AddHandler<cMsgPlayMenuSound, Sk8::Audio::AudioSystem, Sk8::Audio::AudioSystem>
    template <typename Msg, typename Container, typename ContainerBase>
    Hermes::_h_HHANDLER__ *AddHandler(Container *container, void (ContainerBase::*handler)(const Msg &), unsigned int id)
    {
        return cEventBroadcaster::AddHandler(container, handler, BroadcasterPort, id);
    }

    /// Delivers the messages posted on this broadcaster's queue.
    // 0x828BCD68
    void Dispatch()
    {
        EventSys::Flush(QueueID);
    }
};

/// A single-port broadcaster usable from any thread: sending, registering and dispatching hold its
/// mutex, and GetDispatchTick counts the dispatches so far.
class ThreadSafeSinglePortBroadcaster : private cSinglePortBroadcaster
{
    typedef cSinglePortBroadcaster Base;
    EA::Thread::Mutex mMutex;
    EA::Thread::AtomicInt<unsigned int> mDispatchTick;

public:
    ThreadSafeSinglePortBroadcaster(EventSys::Hash32, eEventQueue);

    // 0x828CD100
    ThreadSafeSinglePortBroadcaster(const char *port, eEventQueue queueID)
        : Base(port, queueID), mMutex(NULL, true), mDispatchTick(0)
    {
    }

    // 0x828BCDD8
    virtual ~ThreadSafeSinglePortBroadcaster()
    {
    }

    /// Delivers the messages posted on the queue and counts the dispatch.
    // 0x828CD1B0
    void Dispatch()
    {
        EA::Thread::AutoMutex lock(mMutex);
        Base::Dispatch();
        ++mDispatchTick;
    }

    /// Posts msg to the port (see cSinglePortBroadcaster::SendMsg) under the mutex.
    // 0x8281A8D8: SendMsg<cMsgAssetPresDRegSchema>
    template <typename Msg>
    void SendMsg(Msg &msg)
    {
        EA::Thread::AutoMutex lock(mMutex);
        Base::SendMsg(msg);
    }

    /// Registers a handler on the port (see cSinglePortBroadcaster::AddHandler) under the mutex.
    // 0x828F7F30: AddHandler<cMsgPlayMenuSound, Sk8::Audio::AudioSystem, Sk8::Audio::AudioSystem>
    template <typename Msg, typename Container, typename ContainerBase>
    Hermes::_h_HHANDLER__ *AddHandler(Container *container, void (ContainerBase::*handler)(const Msg &), unsigned int id)
    {
        EA::Thread::AutoMutex lock(mMutex);
        return Base::AddHandler(container, handler, id);
    }

    /// Number of Dispatch calls so far.
    // 0x82BF2C38
    unsigned int GetDispatchTick() const
    {
        return mDispatchTick.GetValue();
    }
};

} // namespace Queues
} // namespace Events
} // namespace Sk8

#endif // EVENT_EVENTBROADCASTER_H
