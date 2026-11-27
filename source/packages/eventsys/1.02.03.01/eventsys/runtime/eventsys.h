// (c) Electronic Arts. All Rights Reserved.

/// \file
/// EventSys: name hashes (Hash32), events (Event) and their data, and the event system's set-up
/// and queue control.

#ifndef EVENTSYS_RUNTIME_EVENTSYS_H
#define EVENTSYS_RUNTIME_EVENTSYS_H

#if defined _MSC_VER
    #pragma once
#endif

#include "user/eventsysuserinclude.h"
#include "eventsys/runtime/eventdef.h"
#include "xcore/impl/assert.h"

#include <string.h>

/// event system types (eventsys.lib).
struct EVENTSYS_USER_DYNAMICDATA
{
};

namespace EventSys {

namespace Data { struct EventList; }
namespace Debug { struct IComms; }
namespace Pipe { class Group; }

/// A 32-bit name hash (makehash32 of the name, 0 for none).
struct Hash32
{
    unsigned int Value;

    // 0x827A7270
    Hash32(unsigned int hash_key)
    : Value(hash_key)
    {
    }

    // 0x827A7260
    Hash32(const Hash32 &rhs)
    : Value(rhs.Value)
    {
    }

    Hash32(const void *pdata, unsigned int datlen);

    Hash32(const char *k);

    // 0x827A7250
    Hash32()
    : Value(0)
    {
    }

    const Hash32 &operator=(const char *);

    // 0x827A7280
    const Hash32 &operator=(const Hash32 &rhs)
    {
        Value = rhs.Value;
        return *this;
    }

    // 0x8371D8D8
    bool operator==(const Hash32 &rhs) const
    {
        return Value == rhs.Value;
    }

    bool operator!=(const Hash32 &) const;

    bool operator<(const Hash32 &rhs) const;
};

struct DynamicData : public EVENTSYS_USER_DYNAMICDATA
{
    unsigned int fEventSeqEngine;
    Hash32 fEventSeqSystem;
    Hash32 fEventSeqState;

    // 0x8371D908
    DynamicData()
    : fEventSeqEngine(0)
    {
    }

    void Clear();
};

class Event
{
public:
    unsigned int fEventSize;

    // 0x827A67B0
    Event(unsigned int size)
    : fEventSize(size)
    {
    }

    // 0x827A67D0
    virtual ~Event()
    {
    }

    virtual const void *Print() const = 0;

    virtual const char *GetEventName() const = 0;

    // 0x827A67E8
    unsigned int GetSize() const
    {
        return fEventSize;
    }

    // 0x8371D920
    void SetSize(unsigned int size)
    {
        fEventSize = size;
    }

    static void *operator new(unsigned int);

    // 0x827A67F8
    // An event lives in its queue's buffer and is destroyed, never deleted, when the queue runs
    // it. (#line: the original header has this on line 646, the line the assert reports.)
#line 646
    static void operator delete(void *, unsigned int) { XCORE_ASSERT(!"Event::Invalid op delete"); }

protected:
    void *EmbedField(int priority, const void *ptr, unsigned int size);

    static void *Allocate(unsigned int size, int priority);
};

struct IAllocator
{
    virtual void *Alloc(unsigned int, const char *) = 0;

    virtual void Free(void *, unsigned int, const char *) = 0;

protected:
    // 0x82A5EDD0
    IAllocator()
    {
    }

    // 0x82A5EDE8
    virtual ~IAllocator()
    {
    }
};

struct InitParameters
{
    IAllocator *allocator;
    Debug::IComms *comms;
    unsigned int event_pool_sizes[11];
    int sequencer_limit;
    bool allow_messages;
    bool disable_dictionary;

    // 0x82BE8F68
    InitParameters()
    : allocator(NULL),
      comms(NULL),
      sequencer_limit(0),
      allow_messages(false),
      disable_dictionary(false)
    {
        memset(event_pool_sizes, 0, sizeof(event_pool_sizes));
    }
};

struct StaticData
{
    unsigned int fEventID;

    StaticData(unsigned int);

    StaticData();
};

void SetQueueDependancy(int parent, int child);

void Init(const InitParameters *parameters);

void Shutdown();

bool Exists();

void ClearQueues(int queue_index);

bool Pop(int queue_index);

int Flush(int queue_index);

void FireEvent(const StaticData *staticData, const DynamicData *dynamicData, bool verbose);

namespace Internal {

void FireEventList(const EventSys::Data::EventList *eventList, const EventSys::DynamicData *dynamicData, bool verbose);

void FireEvent(const EventSys::Data::EventList *eventList, unsigned int eventToFire, const EventSys::DynamicData *dynamicData, bool verbose);

bool ListHasEvent(const EventSys::Data::EventList *eventList, unsigned int eventID, const EventSys::StaticData **foundEvent);

} // namespace Internal

void AbortCurrentEventList();

void PrintQueues(int queue_index);

bool EventsQueued(int queue_index);

// 0x8371D8F0
inline bool Hash32::operator<(const Hash32 &rhs) const
{
    return Value < rhs.Value;
}

namespace Debug {

/// Prints a field for an event's Print: "?" for types without a format of their own.
// 0x827A6C48: Print<ChallengeRuntime::cActivity *>
template <typename T>
inline void Print(T)
{
    Sk8::EventSysPrint("?");
}

// 0x827A68B8
template <>
inline void Print<unsigned int>(unsigned int value)
{
    Sk8::EventSysPrint("%u", value);
}

// 0x827A68D0
template <>
inline void Print<float>(float value)
{
    Sk8::EventSysPrint("%f", value);
}

// 0x827A6910
template <>
inline void Print<const char *>(const char *value)
{
    Sk8::EventSysPrint("%s", value);
}

} // namespace Debug

namespace Query {

// 0x8371D928
inline bool Invoke(unsigned int, void *const, void *const, const void *, unsigned int, void *)
{
    return false;
}

// 0x8371D930
inline void ResolveStaticData(const void *, const EventSys::Pipe::Group *)
{
}

} // namespace Query

/// A 64-bit name hash (makehash64 of the name or data, 0 for none).
struct Hash64
{
    unsigned __int64 Value;

    Hash64(unsigned __int64);

    Hash64(const Hash64 &rhs)
    : Value(rhs.Value)
    {
    }

    Hash64(const void *pdata, unsigned int datlen);

    Hash64(const char *k);

    Hash64();

    const Hash64 &operator=(const char *);

    const Hash64 &operator=(const Hash64 &rhs)
    {
        Value = rhs.Value;
        return *this;
    }

    bool operator==(const Hash64 &) const;

    bool operator!=(const Hash64 &) const;

    bool operator<(const Hash64 &) const;
};

} // namespace EventSys

#endif // EVENTSYS_RUNTIME_EVENTSYS_H
