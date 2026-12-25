// (c) Electronic Arts. All Rights Reserved.
/// \file
/// ChallengeRuntime::cLuaPostOffice: routes Hermes messages to the challenge activities that subscribed to them.
#include "luapostoffice.h"

#include "challenge/lua/luamessagedeliveryinfo.h"
#include "challenge/lua/luastateholder.h"
#include "challenge/stategraph/activity.h"
#include "eventsys/runtime/hermes.h"
#include "xcore/impl/assert.h"
#include "EASTL/algorithm.h"
#include "user/challengeuserinclude.h"

namespace ChallengeRuntime {

/**
  \brief Creates the Hermes handlers of the Lua-bound message types and lets them take messages of any id.
  \param stateHolder  Holder of the Lua state the activities run in.
*/
// 0x83784708
#line 22
cLuaPostOffice::cLuaPostOffice(ILuaStateHolder &stateHolder)
: LuaStateHolder(stateHolder)
{
    BindAllMessageHandlersToLua(BindingHandlers);

    for (unsigned int handlerIndex = 0; handlerIndex < BindingHandlers.size(); ++handlerIndex)
    {
        Hermes::Handler::SetIDFilter(BindingHandlers[handlerIndex], false);
    }
}

/**
  \brief Destroys the Hermes handlers and drops all subscriptions.
*/
// 0x83783C58
#line 33
cLuaPostOffice::~cLuaPostOffice()
{
    for (unsigned int handlerIndex = 0; handlerIndex < BindingHandlers.size(); ++handlerIndex)
    {
        Hermes::Handler::Destroy(BindingHandlers[handlerIndex]);
    }

    BindingHandlers.clear();
    Subscribers.clear();
}

/**
  \brief Delivers a message to every activity subscribed to its kind, with the Lua state and the activity recorded in
         the delivery info.
  \param deliveryInfo  The message being delivered.
*/
// 0x837858E8
#line 44
const void cLuaPostOffice::RouteMessage(cLuaMessageDeliveryInfo &deliveryInfo)
{
    tActivityList &subscribers = Subscribers[deliveryInfo.GetMessage().GetKind().Value];

    if (subscribers.size() != 0)
    {
        // Deliver to a copy of the list: a handler may subscribe or unsubscribe activities while the message is being
        // delivered.
        tActivityList activities;
        activities.reserve(subscribers.size());
        for (tActivityList::iterator subscriber = subscribers.begin(); subscriber != subscribers.end(); ++subscriber)
        {
            activities.push_back(*subscriber);
        }

#line 65
        lua_State *state = LuaStateHolder.GetLuaState();
        XCORE_ASSERT(state);
        deliveryInfo.SetLuaState(state);

        for (tActivityList::iterator it = activities.begin(); it != activities.end(); ++it)
        {
            cActivity *activity = *it;
            XCORE_ASSERT(activity != 0);
            SK8_ONLINE(if (!Sk8Online::RouteScriptMessage(*activity, deliveryInfo.GetMessage())) continue;)
            deliveryInfo.SetActivityContext(activity);
            activity->HandleMessage(deliveryInfo); SK8_ONLINE(Sk8Online::ScriptMessageHandled();)
        }
    }
}

/**
  \brief Subscribes an activity to a message kind (once).
  \param messageID  Message kind (hash of the message class name).
  \param activity   The subscriber.
*/
// 0x83785A88
#line 79
void cLuaPostOffice::RegisterHandler(unsigned int messageID, cActivity *activity)
{
    tActivityList &subscribers = Subscribers[messageID];

    if (eastl::find(subscribers.begin(), subscribers.end(), activity) == subscribers.end())
    {
        subscribers.push_back(activity);
    }
}

/**
  \brief Unsubscribes an activity from a message kind.
  \param messageID  Message kind (hash of the message class name).
  \param activity   The subscriber.
*/
// 0x83785B30
#line 90
void cLuaPostOffice::UnregisterHandler(unsigned int messageID, cActivity *activity)
{
    tActivityList &subscribers = Subscribers[messageID];
    subscribers.erase(eastl::remove(subscribers.begin(), subscribers.end(), activity),
                      subscribers.end());
}

} // namespace ChallengeRuntime
