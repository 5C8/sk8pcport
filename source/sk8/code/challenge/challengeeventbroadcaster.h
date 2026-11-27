// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The challenge system's event broadcaster: the "Challenge" port on the challenge event queue, usable from
/// any thread.

#ifndef CHALLENGE_CHALLENGEEVENTBROADCASTER_H
#define CHALLENGE_CHALLENGEEVENTBROADCASTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challengesignupmanager.h"
#include "debug/debugoverlay.h"
#include "event/eventbroadcaster.h"
#include "generated/eventsys/messages/cmsghudoverlay.h"

namespace Sk8 {
namespace Challenge {

/// Broadcaster of the challenge messages ("Challenge" port, eEQChallenge queue): sending, registering
/// handlers and dispatching hold its mutex.
class cChallengeEventBroadcaster : public Sk8::Events::Queues::cSinglePortBroadcaster
{
    EA::Thread::Mutex Mutex;

public:
    // 0x829B18B8
    cChallengeEventBroadcaster()
    : cSinglePortBroadcaster("Challenge", Sk8::Events::Queues::eEQChallenge)
    , Mutex(NULL, true)
    {
    }

    /**
      \brief Delivers the messages posted on the challenge queue.
      \param simulated  Dispatching from the simulation: the handlers run inside a debug overlay block of
                        this broadcaster.
    */
    // 0x829B9198
    void Dispatch(bool simulated)
    {
        EA::Thread::AutoMutex lock(Mutex);

        if (simulated)
        {
            Sk8::Debug::DebugOverlayScope scope(this, Sk8::Debug::DebugOverlayScope::ET_Default);
            cSinglePortBroadcaster::Dispatch();
        }
        else
        {
            cSinglePortBroadcaster::Dispatch();
        }
    }

    /// Registers handler, called on container, for the Msg messages posted to the challenge port with ID id,
    /// under the mutex; returns the key of the registration.
    // 0x829CC798: AddHandler<cMsgHUDOverlay, Sk8::Challenge::cChallengeSignUpManager, Sk8::Challenge::cChallengeSignUpManager>
    // 0x83842B98: AddHandler<cMsgSecuritySpotted, Sk8::FE::FrontEndManager, Sk8::FE::FrontEndManager> (and 6 more instances)
    template <typename Msg, typename Container, typename ContainerBase>
    Hermes::_h_HHANDLER__ *AddHandler(Container *container, void (ContainerBase::*handler)(const Msg &), unsigned int id)
    {
        EA::Thread::AutoMutex lock(Mutex);
        return cSinglePortBroadcaster::AddHandler(container, handler, id);
    }

    /// Posts msg to the challenge port (see cSinglePortBroadcaster::SendMsg) under the mutex.
    // 0x8281AAA8: SendMsg<cMsgPlayerRadiusExit> (and 54 more instances)
    template <typename Msg>
    void SendMsg(Msg &msg)
    {
        EA::Thread::AutoMutex lock(Mutex);
        cSinglePortBroadcaster::SendMsg(msg);
    }
};

// 0x829B1940: ~cChallengeEventBroadcaster() (compiler-generated)

} // namespace Challenge
} // namespace Sk8

#endif // CHALLENGE_CHALLENGEEVENTBROADCASTER_H
