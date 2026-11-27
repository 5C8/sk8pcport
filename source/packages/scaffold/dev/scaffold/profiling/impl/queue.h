// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Profile::Queue: a thread's double-buffered queue of profile events.

#ifndef SCAFFOLD_PROFILING_IMPL_QUEUE_H
#define SCAFFOLD_PROFILING_IMPL_QUEUE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "handle.h"
#if defined(EA_PLATFORM_XENON)
#include "scaffold/profiling/impl/Xenon/counter.h"
#else
#include "scaffold/profiling/impl/PC/counter.h"
#endif

#include <new>

namespace Profile {

/// The profile events of one thread, double-buffered by frame: AddEvent records an event (type T,
/// the handle V of its scope and a counter sample U taken on the thread's core and counter
/// registers) into the current buffer; EndFrame swaps the buffers, so EventBegin/EventEnd give the
/// events of the frame before. A buffer holds Queue_Size events (the count has Queue_NumberBits bits).
template <typename T, typename U, typename V>
class Queue
{
public:
    enum
    {
        Queue_NumberBits = 14,
        Queue_Size = 16384,
    };

    typedef T EventType;
    typedef U CounterType;
    typedef V HandleType;
    typedef Queue<T,U,V> ThisType;

    /// One event: its type, the handle of its scope and the counters sampled when it was recorded.
    class EventData
    {
        T mType;
        V mID;
        U mData;

    public:
        // 0x827F4610: Queue<Event,Counter,Handle>::EventData::EventData
        EventData(T type, const V &id, int core, int index) : mType(type), mID(id), mData(core, index) {}

        // 0x82BEE2C0: Queue<Event,Counter,Handle>::EventData::GetID
        const V &GetID() const { return mID; }

        // 0x82BEE2D0: Queue<Event,Counter,Handle>::EventData::GetType
        const T &GetType() const { return mType; }

        // 0x82BEE2D8: Queue<Event,Counter,Handle>::EventData::GetData
        const U &GetData() const { return mData; }
    };

    /// One buffer: the storage of Queue_Size events, the first event and the number recorded.
    struct EventDataQueue
    {
        char data[655360];
        EventData *begin;
        unsigned int count : 14;

        // 0x82803440: Queue<Event,Counter,Handle>::EventDataQueue::EventDataQueue
        EventDataQueue()
        {
            begin = reinterpret_cast<EventData *>(data);
            Reset();
        }

        // 0x827F4700: Queue<Event,Counter,Handle>::EventDataQueue::Reset
        void Reset() { count = 0; }
    };

    typedef const EventData *EventIterator;
private:
    EventDataQueue mEventDataQueue[2];
    bool mCurrentQueue;
    int mCore;
    int mCounterIndex;

public:
    /// Empty buffers; the counter registers are those of the creating (recording) thread.
    // 0x828124C0: Queue<Event,Counter,Handle>::Queue
    Queue()
        : mCurrentQueue(false),
          mCore(0),
          mCounterIndex(0)
    {
        mCore = U::GetCore();
        mCounterIndex = U::GetCounterIndex();
    }

    void Reset();

    /// Starts a frame: empties the current buffer.
    // 0x8373FA20: Queue<Event,Counter,Handle>::BeginFrame
    void BeginFrame()
    {
        GetCurrentQueue().Reset();
    }

    /// Ends a frame: its buffer becomes the last one (read by EventBegin/EventEnd), the other the
    /// current one.
    // 0x8373A118: Queue<Event,Counter,Handle>::EndFrame
    void EndFrame()
    {
        mCurrentQueue = !mCurrentQueue;
    }

    /**
      \brief Records an event with a sample of the counters in the current buffer.
      \param event  The event type.
      \param id     Handle of the profiled scope.
    */
    // 0x828032E0: Queue<Event,Counter,Handle>::AddEvent
    void AddEvent(T event, const V &id)
    {
        EventDataQueue &queue = GetCurrentQueue();
        new (queue.begin + queue.count++) EventData(event, id, mCore, mCounterIndex);
    }

    /// The first event of the last frame.
    // 0x82BF4AD8: Queue<Event,Counter,Handle>::EventBegin
    const EventData *EventBegin() const
    {
        return GetLastQueue().begin;
    }

    /// The end of the last frame's events.
    // 0x82BF4B18: Queue<Event,Counter,Handle>::EventEnd
    const EventData *EventEnd() const
    {
        const EventDataQueue &queue = GetLastQueue();
        return queue.begin + queue.count;
    }

private:
    const EventDataQueue &GetCurrentQueue() const { return mEventDataQueue[mCurrentQueue]; }

    // 0x8373A160: Queue<Event,Counter,Handle>::GetCurrentQueue
    EventDataQueue &GetCurrentQueue() { return mEventDataQueue[mCurrentQueue]; }

    // 0x82BEE7C8: Queue<Event,Counter,Handle>::GetLastQueue (const)
    const EventDataQueue &GetLastQueue() const { return mEventDataQueue[!mCurrentQueue]; }

    EventDataQueue &GetLastQueue() { return mEventDataQueue[!mCurrentQueue]; }
};

} // namespace Profile

#endif // SCAFFOLD_PROFILING_IMPL_QUEUE_H
