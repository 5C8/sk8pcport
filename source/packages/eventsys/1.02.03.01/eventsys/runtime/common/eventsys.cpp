// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The event system: its event queues (one per priority), set-up and shut-down, running queued
/// events, and firing the events of event lists.
///
/// Asserts report __LINE__: the #line directives in front of them give them the line numbers of
/// the shipped file.

#include "eventsys/runtime/eventsys.h"

#include "eventsysdata.h"
#include "eventsysinternal.h"
#include "eventsys/runtime/eventdef.h"
#include "eventsys/runtime/eventsequencer.h"
#include "eventsys/runtime/hermes.h"

#include <string.h>

namespace EventSys {

class Event;

namespace Internal {

/**
  \brief A first-in first-out queue of events in one fixed buffer.

  Events are constructed in place at the creation point, each rounded up to 16 bytes (fields an
  event embeds follow it and count in its size). Pop runs the oldest event by destroying it
  (an event does its work in its destructor) and moves the deletion point past it; once the
  queue is empty both points go back to the start of the buffer. A queue may have a dependant
  queue (SetQueueDependancy), which is popped first.
*/
class Queue
{
    char *mMemoryBuffer;                    ///< The buffer (mEventBufferSize bytes).
    char *mCreationPoint;                   ///< Where the next event is created.
    char *mDeletionPoint;                   ///< The oldest event: the next one Pop runs.
    const unsigned int mEventBufferSize;    ///< Size of mMemoryBuffer.
    const char *mName;                      ///< Allocation name of the buffer.
    EventSys::Event *mCurrentEvent;         ///< The event Pop is running, NULL between events.
    Queue *mDependant;                      ///< Queue popped before this one, or NULL.
    const int mQueueID;                     ///< The queue's priority (its index).

public:
    static void *operator new(unsigned int size, void *ptr);

    /// Allocates from the EventSys allocator, named "EventSys::Internal::Queue".
    static void *operator new(unsigned int size);

    static void operator delete(void *mem, void *ptr);

    static void operator delete(void *mem, unsigned int size);

    /// Allocates the \a pool_size byte buffer (named \a name); \a priority becomes the queue's ID.
    Queue(unsigned int pool_size, const char *name, int priority);

    /// Frees the buffer.
    ~Queue();

    /// Makes \a q the queue popped before this one (NULL: none).
    void SetDependant(Queue *q);

    /// Empties the queue (not allowed while one of its events is running).
    void Reset();

    /// \return  Whether this queue or its dependant has an event waiting.
    bool Ready();

    /// \return  Whether one of the queue's events is running.
    bool Active();

    /// Runs one event: the dependant queue's, if it has one, else this queue's oldest.
    /// \return  Whether an event was run.
    bool Pop();

    /// Prints the waiting events (each event's Print returns the address of the next).
    void Print();

    /// \return  Room for an event of \a size bytes (rounded up to 16) at the creation point.
    void *New(unsigned int size);

    /// Copies \a size bytes from \a ptr behind \a event, the last event created, and adds them
    /// (rounded up to 16) to its size.
    /// \return  The copy, or NULL when there is nothing to copy.
    void *EmbedField(EventSys::Event *event, const void *ptr, unsigned int size);

    /// \return  The event being run, or NULL.
    EventSys::Event *CurrentEvent();

private:
    const Queue &operator=(const Queue &);  // not assignable (never defined)
};

} // namespace Internal
} // namespace EventSys

namespace EventSys {

/// Number of event queues (priorities): the game's Sk8::Events::Queues::eEQCount
/// (EVENTSYS_USER_NUM_QUEUES of the user configuration).
enum
{
    NUM_QUEUES = 11
};

namespace Registry {

// Defined in the generated event table (sk8generated eventsys/Events/eventdefs.cpp); no header
// declares it.
const EventDef *LookupEvent(Hash32 kind);

} // namespace Registry

namespace Debug {

// Remote debugger set-up and reports (eventsysdebug.cpp).
void Init(IComms *comms);
void Shutdown();
void ReportBufferUsage(int queueid, unsigned int bytes_used);
void ReportEvent(EventSys::Event *event, int queueid);

} // namespace Debug
} // namespace EventSys

/// Events, and the fields they embed, start on 16-byte boundaries in their queue.
enum
{
    kEventAlignment = 16
};

/// \a size rounded up to a multiple of kEventAlignment.
#define EVENTSYS_ALIGN_SIZE(size) (((size) + kEventAlignment - 1) & ~(kEventAlignment - 1))

/// Whether \a pointer is aligned to kEventAlignment.
#define EVENTSYS_IS_ALIGNED(pointer) ((reinterpret_cast<unsigned int>(pointer) & (kEventAlignment - 1)) == 0)

static EventSys::Internal::Queue *Queues[EventSys::NUM_QUEUES];    ///< The queue of each priority.
static bool Inited;             ///< EventSys::Init has run.
static bool fgHaltCurrentList;  ///< AbortCurrentEventList was called: FireEventList stops.
static bool HermesInitied;      ///< Init started Hermes messaging.
static bool SequencersInited;   ///< Init started the event sequencer.

namespace EventSys {
namespace Internal {

// 0x8371DF38
void *Queue::operator new(unsigned int size)
{
    return Alloc(size, "EventSys::Internal::Queue");
}

// 0x8371DF60
void Queue::operator delete(void *mem, unsigned int size)
{
    Free(mem, size, "EventSys::Internal::Queue");
}

// 0x837274C0
Queue::Queue(unsigned int pool_size, const char *name, int priority)
    : mMemoryBuffer(NULL),
      mCreationPoint(NULL),
      mDeletionPoint(NULL),
      mEventBufferSize(pool_size),
      mName(name),
      mCurrentEvent(NULL),
      mDependant(NULL),
      mQueueID(priority)
{
    mMemoryBuffer = static_cast<char *>(Alloc(pool_size, name));
    Reset();
}

// 0x8371DF90
Queue::~Queue()
{
    Free(mMemoryBuffer, mEventBufferSize, mName);
}

// 0x8371DFB8
void Queue::SetDependant(Queue *q)
{
    mDependant = q;
}

// 0x83723000
void Queue::Reset()
{
#line 49
    XCORE_ASSERT_MSG(mCurrentEvent == NULL, "Event Queue attempting to reset from inside an event");

    // Both points go back to the first aligned address of the buffer.
    char *start = reinterpret_cast<char *>(EVENTSYS_ALIGN_SIZE(reinterpret_cast<unsigned int>(mMemoryBuffer)));
    mCreationPoint = start;
    mDeletionPoint = start;
}

// 0x8371DFC0
bool Queue::Ready()
{
    return mDeletionPoint < mCreationPoint || (mDependant != NULL && mDependant->Ready());
}

// 0x8371E028
bool Queue::Active()
{
    return mCurrentEvent != NULL;
}

// 0x83723078
bool Queue::Pop()
{
#line 67
    XCORE_ASSERT_MSG(mMemoryBuffer != NULL, "Event Queue not Initialized, can't Pop an event");
    XCORE_ASSERT_MSG(mCurrentEvent == NULL, "Event Queue attempting to empty from inside an event");

    // The dependant queue runs first.
    if (mDependant != NULL && mDependant->Pop())
        return true;

    if (mDeletionPoint >= mCreationPoint)
        return false;

    // An event does its work in its destructor. Its size is read back after the destructor ran
    // (the memory is still there) to step over it and the fields it embedded.
    EventSys::Event *event = reinterpret_cast<EventSys::Event *>(mDeletionPoint);
    mCurrentEvent = event;
    EventSys::Debug::ReportEvent(event, mQueueID);
    event->~Event();
    mDeletionPoint += event->GetSize();
    mCurrentEvent = NULL;

#line 91
    XCORE_ASSERT_MSG(EVENTSYS_IS_ALIGNED(mDeletionPoint), "Alignment error while deleting an event");
    XCORE_ASSERT_MSG(mDeletionPoint < &mMemoryBuffer[mEventBufferSize], "Too many events created, increase event pool size for priority %d", mQueueID);
    XCORE_ASSERT_MSG(mDeletionPoint <= mCreationPoint, "Event deletion size did not equal creation size");

    EventSys::Debug::ReportBufferUsage(mQueueID, mCreationPoint - mMemoryBuffer);

    if (mDeletionPoint == mCreationPoint)
        Reset();
    return true;
}

// 0x8371E040
void Queue::Print()
{
    Sk8::EventSysPrint("Events int queue #%d:\n", mQueueID);

    // Each event prints itself and returns the address of the event after it.
    const EventSys::Event *event = reinterpret_cast<const EventSys::Event *>(mDeletionPoint);
    while (reinterpret_cast<const char *>(event) < mCreationPoint)
        event = static_cast<const EventSys::Event *>(event->Print());
}

// 0x8371E0A8
void *Queue::New(unsigned int size)
{
    const unsigned int alignedSize = EVENTSYS_ALIGN_SIZE(size);
    char *event = mCreationPoint;

    // Overflow is only reported here (with the queue's contents); the assert below stops it.
    if (event + alignedSize >= &mMemoryBuffer[mEventBufferSize])
    {
        Sk8::EventSysPrint("Event Queue Memory Overflow. Queue #%d:\n", mQueueID);
        Print();
    }

    mCreationPoint += alignedSize;
#line 137
    XCORE_ASSERT_MSG(EVENTSYS_IS_ALIGNED(mCreationPoint), "Alignment error while creating an event");
    XCORE_ASSERT_MSG(mCreationPoint < &mMemoryBuffer[mEventBufferSize], "Too many events created, increase gEventBufferSize");
    return event;
}

// 0x8371E170
void *Queue::EmbedField(EventSys::Event *event, const void *ptr, unsigned int size)
{
    if (ptr == NULL || size == 0)
        return NULL;

    // The copy is made before the room check (shipped order: an overflowing field is written
    // past the buffer before the overflow is reported).
    char *field = mCreationPoint;
    memcpy(field, ptr, size);

    const unsigned int alignedSize = EVENTSYS_ALIGN_SIZE(size);
#line 153
    XCORE_ASSERT_MSG(reinterpret_cast<char *>(event) + event->GetSize() == field, "A field can only be embedded during an event's constructor");
    event->SetSize(event->GetSize() + alignedSize);

    if (mCreationPoint + alignedSize >= &mMemoryBuffer[mEventBufferSize])
    {
        Sk8::EventSysPrint("Event Queue Memory Overflow. Queue #%d:\n", mQueueID);
        Print();
    }

    mCreationPoint += alignedSize;
#line 165
    XCORE_ASSERT_MSG(EVENTSYS_IS_ALIGNED(mCreationPoint), "Alignment error while embedding an event field");
    XCORE_ASSERT_MSG(mCreationPoint < &mMemoryBuffer[mEventBufferSize], "Too many events created, increase gEventBufferSize");
    return field;
}

} // namespace Internal

/**
  \brief Makes one queue run another queue's events first.
  \param parent  Priority of the queue.
  \param child   Priority of the queue it pops first, or negative for none.
*/
// 0x8371E2A8
void SetQueueDependancy(int parent, int child)
{
#line 203
    XCORE_ASSERT(parent>=0);
    XCORE_ASSERT(parent<EventSys::NUM_QUEUES);
    XCORE_ASSERT(child<EventSys::NUM_QUEUES);

    if (child < 0)
        Queues[parent]->SetDependant(NULL);
    else
        Queues[parent]->SetDependant(Queues[child]);
}

/**
  \brief Starts the event system: the allocator, the debugger link, one queue per priority, the
         data resolvers and, as asked, the event sequencer and Hermes messaging.
  \param parameters  Set-up (every queue needs a pool size).
*/
// 0x837316D8
void Init(const InitParameters *parameters)
{
#line 216
    XCORE_ASSERT_MSG(!Inited, "EventManager already initialized");
    Internal::Allocator = parameters->allocator;
    Debug::Init(parameters->comms);

    for (int priority = 0; priority < NUM_QUEUES; ++priority)
    {
        const unsigned int poolSize = parameters->event_pool_sizes[priority];
#line 225
        XCORE_ASSERT_MSG(poolSize != 0, "Error, invalid pool size for priority %d", priority);
        Queues[priority] = new Internal::Queue(poolSize, "EventSys::Internal::Queue", priority);
    }

    Inited = true;
    ClearQueues(-1);
    Data::Init();

    if (parameters->sequencer_limit > 0)
    {
        EventSequencer::Init(parameters->sequencer_limit, !parameters->disable_dictionary);
        SequencersInited = true;
    }

    if (parameters->allow_messages)
    {
        Hermes::Init();
        HermesInitied = true;
    }
}

/**
  \brief Stops the event system: Hermes and the sequencer if Init started them, the queues, the
         data resolvers and the debugger link. Not allowed from inside an event.
*/
// 0x8372E230
void Shutdown()
{
#line 251
    XCORE_ASSERT_MSG(Inited, "EventSys not Initialized, can't Shutdown");
    for (int priority = 0; priority < NUM_QUEUES; ++priority)
    {
#line 254
        XCORE_ASSERT_MSG(!Queues[priority]->Active(), "Cannot shut down eventsys from inside an event");
    }

    if (HermesInitied)
    {
        Hermes::Shutdown();
        HermesInitied = false;
    }

    if (SequencersInited)
    {
        EventSequencer::Shutdown();
        SequencersInited = false;
    }

    for (int priority = 0; priority < NUM_QUEUES; ++priority)
    {
        delete Queues[priority];
        Queues[priority] = NULL;
    }

    Data::Shutdown();
    Debug::Shutdown();
    Internal::Allocator = NULL;
    Inited = false;
}

/// \return  Whether the event system is running (initialized, with an allocator).
// 0x8371E3D0
bool Exists()
{
    return Inited && Internal::Allocator != NULL;
}

/**
  \brief Throws away the waiting events of one queue or of all of them. Not allowed from inside
         an event.
  \param queue_index  Priority of the queue, or negative for every queue.
*/
// 0x83723240
void ClearQueues(int queue_index)
{
#line 293
    XCORE_ASSERT(queue_index<EventSys::NUM_QUEUES);
    XCORE_ASSERT_MSG(Inited, "EventManager not Initialized, can't Reset");
    for (int priority = 0; priority < NUM_QUEUES; ++priority)
    {
#line 297
        XCORE_ASSERT_MSG(!Queues[priority]->Active(), "Cannot shut down eventsys from inside an event");
    }

    if (queue_index < 0)
    {
        for (int priority = 0; priority < NUM_QUEUES; ++priority)
            Queues[priority]->Reset();
    }
    else
    {
        Queues[queue_index]->Reset();
    }
}

/**
  \brief Runs the oldest waiting event of a queue (its dependant queue's first).
  \param queue_index  Priority of the queue.
  \return             Whether an event was run.
*/
// 0x837233A8
bool Pop(int queue_index)
{
#line 316
    XCORE_ASSERT(queue_index>=0);
    XCORE_ASSERT(queue_index<EventSys::NUM_QUEUES);
    XCORE_ASSERT_MSG(Inited, "EventManager not Initialized, can't run");
    XCORE_ASSERT_MSG(!Queues[queue_index]->Active(), "Cannot run events from inside an event");
    return Queues[queue_index]->Pop();
}

/**
  \brief Runs a queue until it is empty (events queued meanwhile run too).
  \param queue_index  Priority of the queue.
  \return             Number of events run.
*/
// 0x83723468
int Flush(int queue_index)
{
#line 325
    XCORE_ASSERT(queue_index>=0);
    XCORE_ASSERT(queue_index<EventSys::NUM_QUEUES);

    int eventCount = 0;
    while (Pop(queue_index))
        ++eventCount;
    return eventCount;
}

/**
  \brief Queues the event that static data describes, through its class's constructor function.
  \param staticData   The event's static data (its first word is the event's kind).
  \param dynamicData  The firing context.
  \param verbose      Print the event once it is queued.
*/
// 0x8371E400
void FireEvent(const StaticData *staticData, const DynamicData *dynamicData, bool verbose)
{
#line 340
    XCORE_ASSERT(staticData!=0);

    const EventDef *def = Registry::LookupEvent(Hash32(staticData->fEventID));
    if (def == NULL)
    {
        Sk8::EventSysPrint("EventSys::FireEvent:  Could find defintion for event id %x\n", staticData->fEventID);
    }
    else if (def->Construct == NULL)
    {
        Sk8::EventSysPrint("EventSys::FireEvent: '%s is not persitant, could not fire from event list\n", def->Name);
    }
    else
    {
        Event *event = def->Construct(staticData, dynamicData);
        if (event != NULL && verbose)
            event->Print();
    }
}

namespace Internal {

/**
  \brief Fires every event of an event list in order, until one calls AbortCurrentEventList.
  \param eventList    The list.
  \param dynamicData  The firing context.
  \param verbose      Print each event once it is queued.
*/
// 0x8371E4C8
void FireEventList(const EventSys::Data::EventList *eventList, const EventSys::DynamicData *dynamicData, bool verbose)
{
#line 370
    XCORE_ASSERT(eventList != 0);

    // Lists fire lists: the halt request of the list that fires this one is kept and restored.
    const bool outerHalt = fgHaltCurrentList;
    fgHaltCurrentList = false;

    const EventSys::Data::EventData *eventData = eventList->Event();
    for (unsigned int i = 0; i < eventList->fNumEvents && !fgHaltCurrentList; ++i, eventData = eventData->NextEvent())
        EventSys::FireEvent(reinterpret_cast<const EventSys::StaticData *>(eventData->StaticData()), dynamicData, verbose);

    fgHaltCurrentList = outerHalt;
}

/**
  \brief Fires one event of an event list.
  \param eventList    The list.
  \param eventToFire  Index of the event in the list.
  \param dynamicData  The firing context.
  \param verbose      Print the event once it is queued.
*/
// 0x8371E570
void FireEvent(const EventSys::Data::EventList *eventList, unsigned int eventToFire, const EventSys::DynamicData *dynamicData, bool verbose)
{
#line 388
    XCORE_ASSERT(eventList != 0);
    XCORE_ASSERT((eventToFire < eventList->fNumEvents));

    const EventSys::Data::EventData *eventData = eventList->Event();
    for (unsigned int i = 0; i < eventList->fNumEvents; ++i, eventData = eventData->NextEvent())
    {
        if (i == eventToFire)
        {
            EventSys::FireEvent(reinterpret_cast<const EventSys::StaticData *>(eventData->StaticData()), dynamicData, verbose);
            return;
        }
    }
}

/**
  \brief Looks for an event of a kind in an event list.
  \param eventList   The list.
  \param eventID     The kind (Hash32 value of the event's class name).
  \param foundEvent  Receives the static data of the first such event, if not NULL.
  \return            Whether the list has such an event.
*/
// 0x8371E620
bool ListHasEvent(const EventSys::Data::EventList *eventList, unsigned int eventID, const EventSys::StaticData **foundEvent)
{
#line 406
    XCORE_ASSERT(eventList != 0);

    const EventSys::Data::EventData *eventData = eventList->Event();
    for (unsigned int i = 0; i < eventList->fNumEvents; ++i, eventData = eventData->NextEvent())
    {
        if (eventData->fEventID == eventID)
        {
            if (foundEvent != NULL)
                *foundEvent = reinterpret_cast<const EventSys::StaticData *>(eventData->StaticData());
            return true;
        }
    }

    return false;
}

} // namespace Internal

/// Stops the event list being fired (FireEventList) after the current event.
// 0x8371E6B8
void AbortCurrentEventList()
{
    fgHaltCurrentList = true;
}

/**
  \brief Prints the waiting events of one queue or of all of them (nothing before Init).
  \param queue_index  Priority of the queue, or negative for every queue.
*/
// 0x8371E6C8
void PrintQueues(int queue_index)
{
#line 433
    XCORE_ASSERT(queue_index<EventSys::NUM_QUEUES);
    if (!Inited)
        return;

    if (queue_index < 0)
    {
        for (int priority = 0; priority < NUM_QUEUES; ++priority)
            Queues[priority]->Print();
    }
    else
    {
        Queues[queue_index]->Print();
    }
}

/**
  \brief Tells whether a queue (or its dependant) has events waiting.
  \param queue_index  Priority of the queue.
  \return             Whether Pop would run an event (false before Init).
*/
// 0x8371E760
bool EventsQueued(int queue_index)
{
#line 454
    XCORE_ASSERT(queue_index<EventSys::NUM_QUEUES);
    XCORE_ASSERT(queue_index>=0);
    return Inited && Queues[queue_index]->Ready();
}

/**
  \brief Copies data behind this event, the last one created in its queue (only from its
         constructor), and adds it to the event's size.
  \param priority  The event's queue.
  \param ptr       Data to copy.
  \param size      Bytes to copy.
  \return          The copy, or NULL when there is nothing to copy.
*/
// 0x8371E7F8
void *Event::EmbedField(int priority, const void *ptr, unsigned int size)
{
#line 470
    XCORE_ASSERT_MSG(priority < NUM_QUEUES, "Event priority %d larger than number of event sys queues, increase EVENTSYS_USER_NUM_QUEUES", priority);
    return Queues[priority]->EmbedField(this, ptr, size);
}

/**
  \brief Makes room for an event in a queue (the events' operator new).
  \param size      Size of the event.
  \param priority  The queue.
  \return          The room, or NULL for a size of 0.
*/
// 0x8371E868
void *Event::Allocate(unsigned int size, int priority)
{
    if (size != 0)
    {
#line 481
        XCORE_ASSERT_MSG(priority < NUM_QUEUES, "Event priority %d larger than number of event sys queues, increase EVENTSYS_USER_NUM_QUEUES", priority);
        return Queues[priority]->New(size);
    }

#line 484
    XCORE_ASSERT(!"EventSys::Event::Allocate: Invalid allocation size of 0");
    return NULL;
}

} // namespace EventSys
