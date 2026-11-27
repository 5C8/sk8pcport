// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::EventLogger, a timing log of named events (single and duration events) that the movie player can
/// keep and dump to EventLog.txt, with its Event and Entry types.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (Skate 2, rwmovie
/// 3.01.01, names this header; the classes have the Skate 2 PDB layouts, which match the Skate 1 offsets).

#ifndef RWMOVIE_SUPPLEMENTAL_EVENTLOGGER_H
#define RWMOVIE_SUPPLEMENTAL_EVENTLOGGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {
class ICoreAllocator;
}
namespace Thread {
class Mutex;
}
} // namespace EA

namespace rw {
namespace core {
namespace timer {
class Stopwatch;
}
} // namespace core
} // namespace rw

namespace rw {
namespace movie {

class EventLogger;

/// A loggable event: its message and the tag the event logger gives it when it is registered.
class Event
{
    unsigned int mTag;
    const char *mMessage;

    Event(const Event &);

public:
    Event(const char *message);

    // 0x839CF1F8
    unsigned int Tag() const
    {
        return mTag;
    }

    // 0x839CF200
    const char *Message() const
    {
        return mMessage;
    }

    // 0x839D0000
    bool IsRegistered() const
    {
        return mTag != UnregisteredTag();
    }

private:
    Event &operator=(const Event &);

    // 0x839CF208
    static unsigned int UnregisteredTag()
    {
        return 0xFFFFFFFF;
    }

    // 0x839CF210
    void Register(unsigned int tag)
    {
        mTag = tag;
    }

    // 0x839CF218
    void Deregister()
    {
        mTag = UnregisteredTag();
    }

    friend class EventLogger;
};

/// One log entry: the time of a single event, or the start and stop times of a duration event.
struct Entry
{
    float timeStamp;
    const Event *event;
    int eventContext;
    float timeStart;
    float timeStop;
    bool isDurationEvent;
};

/// Logs registered events with the time of a stopwatch (milliseconds), under a mutex; Dump writes the log and
/// the per-event duration statistics to EventLog.txt and the debug output.
class EventLogger
{
    EA::Allocator::ICoreAllocator *mAllocator;
    rw::core::timer::Stopwatch *mStopwatch;
    EA::Thread::Mutex *mMutex;
    unsigned int mMaxEntries;
    Entry *mEntriesList;
    unsigned int mEntryPos;
    unsigned int mMaxEvents;
    unsigned int mEventTag;
    Event **mEventList;

public:
    EventLogger(EA::Allocator::ICoreAllocator *allocator, unsigned int maxEvents, unsigned int maxEntries);

    ~EventLogger();

    void RegisterEvent(Event &e);

    void Start();

    void Log(Event &e, int context);

    void LogStart(Event &e, int context);

    void LogStop(Event &e, int context);

    void Dump();
};

} // namespace movie
} // namespace rw

#endif // RWMOVIE_SUPPLEMENTAL_EVENTLOGGER_H
