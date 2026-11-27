// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The EventSys remote debugger link: messages to and from the debugger through the game's
/// IComms, the sequencer engines it has hooked, sequencer trace output, the verbosity flags and
/// the queue diagnostics callbacks.
///
/// Asserts report __LINE__: the #line directive in front of the one assert gives it the line
/// number of the shipped file.

#include "eventsysdata.h"
#include "eventsys/runtime/eventsequencer.h"
#include "eventsysinternal.h"
#include "eventsys/runtime/eventsys.h"
#include "EASTL/map.h"
#include "EASTL/vector.h"

namespace EventSys {
namespace Debug {

/// The sequencer engines the remote debugger has hooked, by engine name.
struct SequenceMap : public eastl::map<EventSys::Hash32,int,eastl::less<EventSys::Hash32>,EventSys::Internal::eastl_alloc>
{
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size);
};

} // namespace Debug
} // namespace EventSys
#line 15
#include "eventsys/runtime/eventsequencer.h"
#include "event/eventbroadcaster.h"

#include <stdio.h>
#include <string.h>

static EventSys::Debug::SequenceMap *TheSequenceMap;   ///< The hooked engines, by name (while a debugger is linked).
static EventSys::Debug::IComms *Comms;                 ///< The debugger link (Init), or NULL.
static void (*QueueDiagnostics[11])(int, unsigned int);    ///< Buffer usage callback of each event queue.

/**
  Prints a sequencer trace line for \a system of \a engine when the engine is verbose: a header
  naming the engine, the system and its state, then the message (printf arguments in
  parentheses). Arguments are evaluated right to left, as the shipped code calls them.
*/
#define EVENTSYS_DEBUG_TRACE(engine, system, args) \
    do \
    { \
        if ((engine)->IsVerbose()) \
        { \
            Sk8::EventSysPrint("EventSequencer::[%s %s %s]::", (engine)->Name(), \
                               EventSequencer::DictionaryLookup((system)->ID()), \
                               EventSequencer::DictionaryLookup((system)->GetState())); \
            Sk8::EventSysPrint args; \
        } \
    } while (0)

namespace EventSys {
namespace Debug {

int Verbosity;

// 0x8371DAB0
void *SequenceMap::operator new(unsigned int size)
{
    return EventSys::Internal::Alloc(size, "EventSys::Debug::SequenceMap");
}

// 0x8371DAD8
void SequenceMap::operator delete(void *mem, unsigned int size)
{
    EventSys::Internal::Free(mem, size, "EventSys::Debug::SequenceMap");
}

/**
  \brief Links the debugger: keeps \a comms, creates the map of hooked engines and tells the
         debugger the game started.
  \param comms  The game's debugger link, or NULL for none.
*/
// 0x8372D430
void Init(IComms *comms)
{
    Comms = comms;
    if (comms != NULL)
    {
        TheSequenceMap = new SequenceMap;

        Stream stream("EventSys.Debug.Game.Init");
        stream.Commit();
    }
}

/**
  \brief Tells the debugger the game stops, drops the link and the map of hooked engines.
*/
// 0x8372D518
void Shutdown()
{
    Stream stream("EventSys.Debug.Game.Shutdown");
    stream.Commit();

    Comms = NULL;
    // (TheSequenceMap is not reset: Init creates a new one.)
    delete TheSequenceMap;
}

/**
  \brief Starts a message to the debugger on \a channel (nothing without a link).
*/
// 0x8371DB08
Stream::Stream(const char *channel)
    : mMessage(NULL)
{
    if (Comms != NULL)
        mMessage = Comms->BeginMessage(channel);
}

/// Drops the message if it was not committed.
// 0x8371DB68
Stream::~Stream()
{
    if (mMessage != NULL)
    {
        Comms->AbortMessage(mMessage);
        mMessage = NULL;
    }
}

/// Adds a key and its text to the message.
// 0x8371DBC0
void Stream::Append(const char *key, const char *data)
{
    if (mMessage != NULL)
        Comms->AddMessageContent(mMessage, key, data);
}

/// Sends the message.
// 0x8371DBF8
void Stream::Commit()
{
    if (mMessage != NULL)
    {
        Comms->CommitMessage(mMessage);
        mMessage = NULL;
    }
}

/**
  \brief Tells whether the debugger has hooked an engine.
  \param engine  Hash32 of the engine's name.
*/
// 0x837271B8
bool IsEngineHooked(EventSys::Hash32 engine)
{
    return TheSequenceMap->find(engine) != TheSequenceMap->end();
}

/**
  \brief Sends the debugger the state of a system: its engine's handle, the system, state and
         action hashes, the time and a value.
  \param channel       Message channel (what happened).
  \param system        The system.
  \param externalTime  Game time.
  \param value         What the event carries (a hash or a time, as text).
*/
// 0x83722E30
void ReportSystem(const char *channel, const EventSequencer::System *system, float externalTime, const char *value)
{
    EventSequencer::IEngine *engine = system->GetEngine();
    if (engine == NULL)
        return;

    char handle[64];
    char systemHash[64];
    char stateHash[64];
    char actionHash[64];
    char time[64];
    sprintf(handle, "%u", engine->GetHandle());
    sprintf(systemHash, "%u", system->ID().Value);
    sprintf(stateHash, "%u", system->GetState().Value);
    sprintf(actionHash, "%u", system->GetAction().Value);
    sprintf(time, "%0.3f", externalTime);

    Stream stream(channel);
    stream.Append("handle", handle);
    stream.Append("system_hash", systemHash);
    stream.Append("state_hash", stateHash);
    stream.Append("action_hash", actionHash);
    stream.Append("time", time);
    stream.Append("value", value);
    stream.Commit();
}

// The sequencer reports below each trace the event when the system's engine is verbose, and send
// it to the debugger when the debugger has hooked the engine.

/**
  \brief Reports a system firing an event list.
  \param system        The system.
  \param eventlist     Name of the event list.
  \param externalTime  Game time.
*/
// 0x8372B3F0
void ReportEventList(const EventSequencer::System *system, EventSys::Hash32 eventlist, float externalTime)
{
    EventSequencer::IEngine *engine = system->GetEngine();
    if (engine == NULL)
        return;

    EVENTSYS_DEBUG_TRACE(engine, system, ("FireEventList(%s)\n", EventSequencer::DictionaryLookup(eventlist)));

    if (Comms != NULL && TheSequenceMap != NULL && IsEngineHooked(EventSys::Hash32(engine->Name())))
    {
        char value[64];
        sprintf(value, "%u", eventlist.Value);
        ReportSystem("EventSys.Debug.System.EventList", system, externalTime, value);
    }
}

/**
  \brief Reports a system firing the timed events of its action.
  \param system        The system.
  \param time          Action time the events were fired from.
  \param externalTime  Game time.
*/
// 0x8372B540
void ReportTimedEvent(const EventSequencer::System *system, float time, float externalTime)
{
    EventSequencer::IEngine *engine = system->GetEngine();
    if (engine == NULL)
        return;

    EVENTSYS_DEBUG_TRACE(engine, system, ("FireTimedEvents(%f)\n", time));

    if (Comms != NULL && TheSequenceMap != NULL && IsEngineHooked(EventSys::Hash32(engine->Name())))
    {
        char value[256];
        sprintf(value, "%0.3f", time);
        ReportSystem("EventSys.Debug.System.TimedEvent", system, externalTime, value);
    }
}

/**
  \brief Reports a system firing the event list of an action tag.
  \param system        The system.
  \param tag           The tag.
  \param externalTime  Game time.
*/
// 0x8372B698
void ReportTaggedEvent(const EventSequencer::System *system, EventSys::Hash32 tag, float externalTime)
{
    EventSequencer::IEngine *engine = system->GetEngine();
    if (engine == NULL)
        return;

    EVENTSYS_DEBUG_TRACE(engine, system, ("FireEventTag(%s)\n", EventSequencer::DictionaryLookup(tag)));

    if (Comms != NULL && TheSequenceMap != NULL && IsEngineHooked(EventSys::Hash32(engine->Name())))
    {
        char value[64];
        sprintf(value, "%u", tag.Value);
        ReportSystem("EventSys.Debug.System.TaggedEvent", system, externalTime, value);
    }
}

/**
  \brief Reports a system entering a state.
  \param system        The system.
  \param state         The new state.
  \param externalTime  Game time.
*/
// 0x8372B7E8
void ReportSetState(const EventSequencer::System *system, EventSys::Hash32 state, float externalTime)
{
    EventSequencer::IEngine *engine = system->GetEngine();
    if (engine == NULL)
        return;

    EVENTSYS_DEBUG_TRACE(engine, system, ("SetState(%f, %s)\n", externalTime, EventSequencer::DictionaryLookup(state)));

    if (Comms != NULL && TheSequenceMap != NULL && IsEngineHooked(EventSys::Hash32(engine->Name())))
    {
        char value[64];
        sprintf(value, "%u", state.Value);
        ReportSystem("EventSys.Debug.System.SetState", system, externalTime, value);
    }
}

/**
  \brief Reports a system starting an action.
  \param system        The system.
  \param newaction     The action.
  \param externalTime  Game time.
*/
// 0x8372B948
void ReportAction(const EventSequencer::System *system, EventSys::Hash32 newaction, float externalTime)
{
    EventSequencer::IEngine *engine = system->GetEngine();
    if (engine == NULL)
        return;

    EVENTSYS_DEBUG_TRACE(engine, system, ("StartAction(%s)\n", EventSequencer::DictionaryLookup(newaction)));

    if (Comms != NULL && TheSequenceMap != NULL && IsEngineHooked(EventSys::Hash32(engine->Name())))
    {
        char value[64];
        sprintf(value, "%u", newaction.Value);
        ReportSystem("EventSys.Debug.System.StartAction", system, externalTime, value);
    }
}

/**
  \brief Reports a system responding to a stimulus.
  \param system        The system.
  \param stimulus      The stimulus.
  \param externalTime  Game time.
*/
// 0x8372BA98
void ReportInvokeStimulus(const EventSequencer::System *system, EventSys::Hash32 stimulus, float externalTime)
{
    EventSequencer::IEngine *engine = system->GetEngine();
    if (engine == NULL)
        return;

    EVENTSYS_DEBUG_TRACE(engine, system, ("InvokeStimulus(%s, %f)\n", EventSequencer::DictionaryLookup(stimulus), externalTime));

    if (Comms != NULL && TheSequenceMap != NULL && IsEngineHooked(EventSys::Hash32(engine->Name())))
    {
        char value[64];
        sprintf(value, "%u", stimulus.Value);
        // (The shipped channel name has the typo "Simulus".)
        ReportSystem("EventSys.Debug.System.InvokeSimulus", system, externalTime, value);
    }
}

/**
  \brief Sends the debugger an engine instance: its handle, its context's debug name (the
         handle when it has no context) and its engine name. (Inlined at each use.)
  \param channel  Message channel.
  \param engine   The engine instance.
*/
static void SendEngineInstance(const char *channel, EventSequencer::IEngine *engine)
{
    Stream stream(channel);

    char handle[64];
    sprintf(handle, "%u", engine->GetHandle());
    stream.Append("handle", handle);

    char name[256];
    strcpy(name, handle);
    EventSequencer::IContext *context = engine->GetContext();
    if (context != NULL)
        context->GetContextDebugName(name, sizeof(name));
    stream.Append("name", name);

    stream.Append("engine", engine->Name());
    stream.Commit();
}

/**
  \brief Reports an engine instance being created or removed, when the debugger has hooked its
         engine.
  \param engine  The engine instance.
  \param added   Created (else removed).
*/
// 0x83727210
void ReportSequencer(EventSequencer::IEngine *engine, bool added)
{
    if (Comms != NULL && TheSequenceMap != NULL && IsEngineHooked(EventSys::Hash32(engine->Name())))
    {
        if (added)
            SendEngineInstance("EventSys.Debug.Engine.Instance", engine);
        else
            SendEngineInstance("EventSys.Debug.Engine.Instance.End", engine);
    }
}

/**
  \brief Reads the engine name a debugger message carries (the last key containing "name").
  \param message  The message.
  \return         Hash32 of the name, or 0 when the message has none. (Inlined at each use.)
*/
static EventSys::Hash32 GetMessageEngineName(void *message)
{
    EventSys::Hash32 engineName(0u);
    for (int key = 0; key < Comms->GetMessageKeyCount(message); ++key)
    {
        char keyName[256];
        char content[256];
        if (Comms->GetMessageKey(message, key, keyName, 255) != 0 && strstr(keyName, "name") != NULL
            && Comms->GetMessageContent(message, key, content, 255) != 0)
        {
            engineName = EventSys::Hash32(content);
        }
    }

    return engineName;
}

/**
  \brief Handles a message from the debugger: "EventSys.Debug.Engine.On" hooks an engine (and
         reports its running instances), "EventSys.Debug.Engine.Off" unhooks it.
  \param message  The message.
  \return         Whether it was an EventSys message (handled).
*/
// 0x8372FA08
bool RecieveMessage(void *message)
{
    if (Comms == NULL || TheSequenceMap == NULL)
        return false;

    char channel[256] = { 0 };
    if (Comms->GetMessageChannel(message, channel, sizeof(channel)) == 0 || strstr(channel, "EventSys") != channel)
        return false;

    static const EventSys::Hash32 COMMSHASH_EVENTSYS_COMMCHANNEL_DEBUG_ENGINE_ON("EventSys.Debug.Engine.On");
    static const EventSys::Hash32 COMMSHASH_EVENTSYS_COMMCHANNEL_DEBUG_ENGINE_OFF("EventSys.Debug.Engine.Off");

    const EventSys::Hash32 channelHash(channel);
    if (channelHash == COMMSHASH_EVENTSYS_COMMCHANNEL_DEBUG_ENGINE_ON)
    {
        const EventSys::Hash32 engineName = GetMessageEngineName(message);
        (*TheSequenceMap)[engineName] = 1;

        // Report the instances of the engine already running.
        const unsigned int engineCount = EventSequencer::Count();
        for (unsigned int index = 0; index < engineCount; ++index)
        {
            EventSequencer::IEngine *engine = EventSequencer::GetAt(index);
            if (EventSys::Hash32(engine->Name()) == engineName)
                SendEngineInstance("EventSys.Debug.Engine.Instance", engine);
        }
    }
    else if (channelHash == COMMSHASH_EVENTSYS_COMMCHANNEL_DEBUG_ENGINE_OFF)
    {
        TheSequenceMap->erase(GetMessageEngineName(message));
    }

    Sk8::EventSysPrint("EventSys::CommsMessage %s\n", channel);
    return true;
}

/**
  \brief Turns verbosity flags on or off.
  \param type_mask  eVerbosity flags.
  \param enabled    On (else off).
  \return           The flags before the change.
*/
// 0x8371DC50
int SetVerbosity(int type_mask, bool enabled)
{
    const int previous = Verbosity;
    if (enabled)
        Verbosity = previous | type_mask;
    else
        Verbosity = previous & ~type_mask;
    return previous;
}

/**
  \brief Sets the callback that gets an event queue's buffer usage after each event it runs.
  \param queueid   The queue (priority).
  \param callback  Called as callback(queueid, bytes_used), or NULL for none.
*/
// 0x8371DC88
void SetQueueDiagnostics(int queueid, void (*callback)(int, unsigned int))
{
#line 448
    XCORE_ASSERT(queueid<Sk8::Events::Queues::eEQCount);
    QueueDiagnostics[queueid] = callback;
}

/// Passes a queue's buffer usage to its diagnostics callback, if it has one.
// 0x8371DCF0
void ReportBufferUsage(int queueid, unsigned int bytes_used)
{
    if (QueueDiagnostics[queueid] != NULL)
        QueueDiagnostics[queueid](queueid, bytes_used);
}

/// Prints an event being run, with VERBOSE_EVENTS on.
// 0x8371DD18
void ReportEvent(EventSys::Event *event, int queueid)
{
    if (Verbosity & VERBOSE_EVENTS)
    {
        Sk8::EventSysPrint("%s", "~");
        event->Print();
    }
}

} // namespace Debug
} // namespace EventSys
