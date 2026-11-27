// (c) Electronic Arts. All Rights Reserved.

/// \file
/// rw::movie::EventLogger: registers events, logs single and duration events with the time of a stopwatch, and
/// dumps the log with per-event duration statistics to EventLog.txt and the debug output.
/// The rwmovie library shipped without debug info, so this file was rebuilt from the binary (asserts on the
/// binary's lines; names from the Skate 2 PDB, rwmovie 3.01.01, which has the same file).

#include "rwmovie/supplemental/eventlogger.h"
#include <new>
#include "coreallocator/icoreallocator_interface.h"
#include "eaassert/eaassert.h"
#include "eathread/eathread_mutex.h"
#include "rw/core/filesys/async.h"
#include "rw/core/stdc/string.h"
#include "rw/core/timer/stopwatch.h"
#include "rwmovie/private/debug.h"

namespace rw {
namespace movie {

/// Size of the line buffer Dump formats into.
enum { kDumpLineSize = 256 };

#line 36
/**
  \brief Creates the entry and event lists, the stopwatch (milliseconds) and the mutex from the allocator.
  \param allocator   The allocator for everything the logger creates.
  \param maxEvents   The number of events that can be registered.
  \param maxEntries  The number of log entries.
*/
// 0x839CF228
EventLogger::EventLogger(EA::Allocator::ICoreAllocator *allocator, unsigned int maxEvents, unsigned int maxEntries)
    : mAllocator(allocator)
    , mStopwatch(NULL)
    , mMutex(NULL)
    , mMaxEntries(maxEntries)
    , mEntriesList(NULL)
    , mEntryPos(0)
    , mMaxEvents(maxEvents)
    , mEventTag(0)
    , mEventList(NULL)
{
    EA_ASSERT_MSG(allocator, "allocator is NULL\n");
    EA_ASSERT_MSG(maxEvents>0, "maxEvents is zero\n");


    mEntriesList = static_cast<Entry *>(mAllocator->Alloc(sizeof(Entry) * mMaxEntries, "EntriesList", EA::Allocator::MEM_PERM, 0, 0));
    EA_ASSERT_MSG(mEntriesList, "Can't allocate EntriesList\n");



    mStopwatch = static_cast<rw::core::timer::Stopwatch *>(mAllocator->Alloc(sizeof(rw::core::timer::Stopwatch), "Stopwatch object", EA::Allocator::MEM_PERM));
    EA_ASSERT_MSG(mStopwatch, "EventLogger::EventLogger: Unable to create mStopwatch\n");
    mStopwatch = new (mStopwatch) rw::core::timer::Stopwatch(rw::core::timer::Stopwatch::UnitsMilliseconds, false);


    mMutex = static_cast<EA::Thread::Mutex *>(mAllocator->Alloc(sizeof(EA::Thread::Mutex), "Mutex object", EA::Allocator::MEM_PERM));
    EA_ASSERT_MSG(mMutex, "EventLogger::EventLogger: Unable to create Mutex\n");
    mMutex = new (mMutex) EA::Thread::Mutex(NULL, true);


    mEventList = static_cast<Event **>(mAllocator->Alloc(sizeof(Event *) * mMaxEvents, "EventsList", EA::Allocator::MEM_PERM, 0, 0));
    EA_ASSERT_MSG(mEventList, "Can't allocate EventList\n");
}


/**
  \brief Destroys the mutex and the stopwatch, deregisters every registered event and frees the lists.
*/
// 0x839D0020
EventLogger::~EventLogger()
{
    if (mMutex != NULL)
    {
        mMutex->~Mutex();
        mAllocator->Free(mMutex, 0);
        mMutex = NULL;
    }
    if (mStopwatch != NULL)
    {
        mStopwatch->~Stopwatch();
        mAllocator->Free(mStopwatch, 0);
        mStopwatch = NULL;
    }
    if (mEventList != NULL)
    {
        // The events outlive the logger: make them registrable again.
        for (unsigned int i = 0; i < mEventTag; ++i)
            mEventList[i]->Deregister();
        mAllocator->Free(mEventList, 0);
        mEventList = NULL;
    }
    if (mEntriesList != NULL)
    {
        mAllocator->Free(mEntriesList, 0);
        mEntriesList = NULL;
    }
}

/**
  \brief Gives an event the next tag and adds it to the event list.
  \param e  The event (must not be registered yet).
*/
// 0x839D0150
void EventLogger::RegisterEvent(Event &e)
{
    EA_ASSERT_MSG(!e.IsRegistered(), "event is already registered\n");

    int res = mMutex->Lock();
    EA_ASSERT_MSG(res>0, "Unable to lock Mutex!\n");

    if (mEventTag < mMaxEvents)
    {
        e.Register(mEventTag);
        mEventList[mEventTag++] = &e;
    }
    else
    {

        EA_FAIL_MSG("Exceeded maximum number of loggable events.\n");
    }


    res = mMutex->Unlock();
    EA_ASSERT_MSG(res>=0, "Error unlocking Mutex!\n");
}

/// \brief Starts the stopwatch the entries are timed with.
// 0x839D02C8
void EventLogger::Start()
{
    mStopwatch->Start();
}

/// \brief Logs a single event \a e with the value \a context at the current time, registering the event first
///        if needed; nothing when the entry list is full.
// 0x839D0328
void EventLogger::Log(Event &e, int context)
{
    if (!e.IsRegistered())
        RegisterEvent(e);
    int res = mMutex->Lock();
    EA_ASSERT_MSG(res>0, "Unable to lock Mutex!\n");

    if (mEntryPos < mMaxEntries)
    {
        (mEntriesList+mEntryPos)->timeStamp = mStopwatch->GetElapsedTimeFloat();
        (mEntriesList+mEntryPos)->event = &e;
        (mEntriesList+mEntryPos)->eventContext = context;
        (mEntriesList+mEntryPos)->timeStart = 0.0f;
        (mEntriesList+mEntryPos)->timeStop = 0.0f;
        (mEntriesList+mEntryPos)->isDurationEvent = false;
        ++mEntryPos;
    }






    res = mMutex->Unlock();
    EA_ASSERT_MSG(res>=0, "Error unlocking Mutex!\n");
}


/// \brief Logs the start of duration event \a e (\a context tells concurrent durations apart; LogStop ends it),
///        registering the event first if needed; nothing when the entry list is full.
// 0x839D04D0
void EventLogger::LogStart(Event &e, int context)
{
    if (!e.IsRegistered())
        RegisterEvent(e);
    int res = mMutex->Lock();
    EA_ASSERT_MSG(res>0, "Unable to lock Mutex!\n");

    if (mEntryPos < mMaxEntries)
    {
        float elapsedTime = mStopwatch->GetElapsedTimeFloat();

        (mEntriesList+mEntryPos)->timeStamp = 0.0f;
        (mEntriesList+mEntryPos)->event = &e;
        (mEntriesList+mEntryPos)->eventContext = context;
        (mEntriesList+mEntryPos)->timeStart = elapsedTime;
        (mEntriesList+mEntryPos)->timeStop = 0.0f;
        (mEntriesList+mEntryPos)->isDurationEvent = true;
        ++mEntryPos;
    }




    res = mMutex->Unlock();
    EA_ASSERT_MSG(res>=0, "Error unlocking Mutex!\n");
}





/// \brief Logs the end of duration event \a e: sets the stop time of the latest entry with the same event and
///        \a context (registers the event first if needed; nothing when no entry matches).
// 0x839D0678
void EventLogger::LogStop(Event &e, int context)
{
    if (!e.IsRegistered())
        RegisterEvent(e);
    int res = mMutex->Lock();
    EA_ASSERT_MSG(res>0, "Unable to lock Mutex!\n");

    // Search back from the latest entry for the start of this duration.
    unsigned int tries;
    for (tries = 1; tries <= mEntryPos; ++tries)
    {
        if ((mEntriesList+mEntryPos-tries)->event == &e && (mEntriesList+mEntryPos-tries)->eventContext == context)
            break;
    }

    if (tries <= mEntryPos)
    {
        float elapsedTime = mStopwatch->GetElapsedTimeFloat();





        EA_ASSERT_MSG((mEntriesList+mEntryPos-tries)->isDurationEvent == true, "This tag doesn't correspond to a DurationEvent\n");
        EA_ASSERT_MSG((mEntriesList+mEntryPos-tries)->event == &e, "Event doesn't match!\n");
        EA_ASSERT_MSG((mEntriesList+mEntryPos-tries)->eventContext == context, "Context doesn't match!\n");

        (mEntriesList+mEntryPos-tries)->timeStop = elapsedTime;
    }


    res = mMutex->Unlock();
    EA_ASSERT_MSG(res>=0, "Error unlocking Mutex!\n");
}

#line 256
/**
  \brief Writes the log to EventLog.txt and the debug output: per event the duration statistics (number,
         total, average, minimum, maximum) or that it is a single event, then every entry in time order,
         then the entries of each event.
*/
// 0x839CF510
void EventLogger::Dump()
{
    rw::core::filesys::AsyncOp op;
    op.Open("EventLog.txt", rw::core::filesys::AsyncOp::FOPEN_READWRITE | rw::core::filesys::AsyncOp::FOPEN_CREATE | rw::core::filesys::AsyncOp::FOPEN_OVERWRITE, NULL, NULL, 0);
    rw::core::filesys::Handle *handle = op.GetResultHandle();
    if (handle == NULL)
    {
        EA_FAIL_MSG("Unable to open EventLog.txt for writing");
    }

    if (mEntryPos >= mMaxEntries)
        debug::Print("**Entries log capacity reached.  Increase number of entries**");

    char str[kDumpLineSize];
    int res;
    unsigned __int64 offset = 0;

    // The duration statistics of each event.
    for (unsigned int i = 0; i < mEventTag; ++i)
    {
        // The first entry of the event tells whether it is a duration event.
        bool isDurationEvent = false;
        for (unsigned int j = 0; j < mEntryPos; ++j)
        {
            if ((mEntriesList+j)->event->Tag() == i)
            {
                isDurationEvent = (mEntriesList+j)->isDurationEvent;
                break;
            }
        }

        if (isDurationEvent)
        {
            const char *separator = "-------------------------------------------------------------------------\n";
            debug::Print("\n%s", separator);
            op.Write(handle, separator, offset, rw::core::stdc::StringLength(separator), NULL, NULL, 0);
            offset += op.GetResultSize();







            res = rw::core::stdc::Snprintf(str, kDumpLineSize, "EventTag %d is a duration event\n", i);
            EA_ASSERT_MSG(res>=0, "Snprintf failed\n");
            debug::Print("%s\n", str);
            op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
            offset += op.GetResultSize();



            res = rw::core::stdc::Snprintf(str, kDumpLineSize, ",%s \n", mEventList[i]->Message());
            EA_ASSERT_MSG(res>=0, "Snprintf failed\n");
            debug::Print("%s", str);
            op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
            offset += op.GetResultSize();

            float minDuration = 1000000.0f;
            float maxDuration = -1000000.0f;
            float totalDuration = 0.0f;
            int numberEvents = 0;
            for (unsigned int j = 0; j < mEntryPos; ++j)
            {
                if ((mEntriesList+j)->event->Tag() == i)
                {



                    EA_ASSERT_MSG((mEntriesList+j)->isDurationEvent, "Entry is not a duration event!");
                    float duration = (mEntriesList+j)->timeStop - (mEntriesList+j)->timeStart;
                    totalDuration += duration;
                    if (duration < minDuration)
                        minDuration = duration;
                    if (duration > maxDuration)
                        maxDuration = duration;
                    ++numberEvents;
                }
            }

            float averageDuration = totalDuration / numberEvents;
            res = rw::core::stdc::Snprintf(str, kDumpLineSize,
                                           "NumberEvents: %5d, TotalDuration: %12.4f ms\nAve: %12.4f ms = %6.2f Hz\nMin: %12.4f ms = %6.2f Hz\nMax: %12.4f ms = %6.2f Hz\n",
                                           numberEvents, totalDuration, averageDuration, 1000.0f / averageDuration,
                                           minDuration, 1000.0f / minDuration, maxDuration, 1000.0f / maxDuration);
            EA_ASSERT_MSG(res>=0, "Snprintf failed\n");
            debug::Print("%s", str);
            op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
            offset += op.GetResultSize();

            debug::Print("%s", separator);
            op.Write(handle, separator, offset, rw::core::stdc::StringLength(separator), NULL, NULL, 0);
            offset += op.GetResultSize();
        }
        else
        {



            res = rw::core::stdc::Snprintf(str, kDumpLineSize, "EventTag %d is not a duration event \n", i);
            EA_ASSERT_MSG(res>=0, "Snprintf failed\n");
            debug::Print("%s", str);
            op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
            offset += op.GetResultSize();
        }
    }

    // Every entry in time order.
    const char *title = "EVENT LOGGER DUMP ----------------------------------";
    debug::Print("%s", title);
    op.Write(handle, title, offset, rw::core::stdc::StringLength(title), NULL, NULL, 0);
    offset += op.GetResultSize();

    const char *timeHeader = "Time (ms): \n";
    debug::Print("%s", timeHeader);
    op.Write(handle, timeHeader, offset, rw::core::stdc::StringLength(timeHeader), NULL, NULL, 0);
    offset += op.GetResultSize();

    for (unsigned int j = 0; j < mEntryPos; ++j)
    {
        if ((mEntriesList+j)->isDurationEvent)
        {
            res = rw::core::stdc::Snprintf(str, kDumpLineSize, "<%12.4f : %12.4f> = %12.4f: %s%d\n",
                                           (mEntriesList+j)->timeStart, (mEntriesList+j)->timeStop,
                                           (mEntriesList+j)->timeStop - (mEntriesList+j)->timeStart,
                                           mEventList[(mEntriesList+j)->event->Tag()]->Message(), (mEntriesList+j)->eventContext);
        }
        else
        {
            res = rw::core::stdc::Snprintf(str, kDumpLineSize, "%12.4f: %s%d\n", (mEntriesList+j)->timeStamp,
                                           mEventList[(mEntriesList+j)->event->Tag()]->Message(), (mEntriesList+j)->eventContext);
        }
#line 401
        EA_ASSERT_MSG(res>=0, "Snprintf failed");
        debug::Print("%s", str);
        op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
        offset += op.GetResultSize();
    }

    if (mEntryPos >= mMaxEntries)
    {
        const char *warning = "**Entries log capacity reached.  Increase number of entries**";
        debug::Print("%s", warning);
        op.Write(handle, warning, offset, rw::core::stdc::StringLength(warning), NULL, NULL, 0);
        offset += op.GetResultSize();
    }

    // The entries of each event.
    debug::Print("%s\n", title);
    op.Write(handle, title, offset, rw::core::stdc::StringLength(title), NULL, NULL, 0);
    offset += op.GetResultSize();

    for (unsigned int i = 0; i < mEventTag; ++i)
    {
        const char *separator = "-------------------------------------------------------------------------";
        debug::Print("\n%s", separator);
        op.Write(handle, separator, offset, rw::core::stdc::StringLength(separator), NULL, NULL, 0);
        offset += op.GetResultSize();




        res = rw::core::stdc::Snprintf(str, kDumpLineSize, ",%s \n", mEventList[i]->Message());
        EA_ASSERT_MSG(res>=0, "Snprintf failed");
        debug::Print("%s", str);
        op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
        offset += op.GetResultSize();

        for (unsigned int j = 0; j < mEntryPos; ++j)
        {
            if ((mEntriesList+j)->event->Tag() == i)
            {
                if ((mEntriesList+j)->isDurationEvent)
                {




                    res = rw::core::stdc::Snprintf(str, kDumpLineSize, "%04d, %12.4f -> %12.4f = %12.4f,\n", (mEntriesList+j)->eventContext,
                                                   (mEntriesList+j)->timeStart, (mEntriesList+j)->timeStop,
                                                   (mEntriesList+j)->timeStop - (mEntriesList+j)->timeStart);
                    EA_ASSERT_MSG(res>=0, "Snprintf failed");
                    debug::Print("%s", str);
                    op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
                    offset += op.GetResultSize();
                }
                else
                {



                    res = rw::core::stdc::Snprintf(str, kDumpLineSize, "%04d, %12.4f,\n", (mEntriesList+j)->eventContext, (mEntriesList+j)->timeStamp);
                    EA_ASSERT_MSG(res>=0, "Snprintf failed");
                    debug::Print("%s", str);
                    op.Write(handle, str, offset, rw::core::stdc::StringLength(str), NULL, NULL, 0);
                    offset += op.GetResultSize();
                }
            }
        }

        debug::Print("%s", separator);
        op.Write(handle, separator, offset, rw::core::stdc::StringLength(separator), NULL, NULL, 0);
        offset += op.GetResultSize();
    }

    op.Close(handle, NULL, NULL, 0);
    op.GetStatus(EA::Thread::kTimeoutNone);
}

} // namespace movie
} // namespace rw
