// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The event sequencer: engines of state machine systems driven by stimuli, triggers and time, the
/// table of running engines, the registered engine definitions and the name dictionary.
///
/// Asserts report __LINE__: the #line directives in front of them give them the line numbers of
/// the shipped file.

#include "eventsys/runtime/eventsequencer.h"

#include "eventsysdata.h"
#include "eventsysinternal.h"
#include "eventsys/runtime/eventsysutil.h"
#include "EASTL/algorithm.h"
#include "util/WorldPainter/dictionary.h"
#include "EASTL/map.h"
#include "EASTL/vector.h"

#include <string.h>

static const char *const kEventSeq_CreateStimulus = "create";
static const char *const kEventSeq_TriggerStimulus = "trigger";
static const char *const kEventSeq_StartAction = "start";
static const char *const kEventSeq_EndAction = "end";
static const char *const kEventSeq_StopAction = "stop";
static const char *const kEventSeq_PauseAction = "pause";
static const char *const kEventSeq_ResumeAction = "resume";
static const char *const kEventSeq_UnloadAction = "unload";

/// Sequencer limits and data constants.
enum
{
    kMaxActiveSystems = 1024,       ///< Systems that can play an action at once (gActiveSystemList).
    kMaxFilterQueries = 64,         ///< Queries a stimulus filter may have (ExecuteFilter's results).
    kEventSeqMajorVersion = 1,      ///< Data version this runtime reads: EventSeqEngine::mVersion / 10000 % 100
    kEventSeqMinorVersion = 2,      ///< and mVersion / 100 % 100.
    kEngineDataType = 'eE  ',       ///< Pipe data type of an EventSeqEngine (indexed, one per engine).
    kStringDataType = 'Strs'        ///< Pipe data type of a string table (names for the dictionary).
};

/// GetActiveIndex of a system that is not in the active list.
enum { kNotActive = -1 };

/// System::mActionFlags (from EventSeqState::mActionFlags) bits.
enum
{
    kActionFlagStateAction = 1,     ///< The action is its state's own; without it, it is a transition to mEndState.
    kActionFlagLooping = 2          ///< The action starts over when it reaches its duration.
};

namespace EventSys {
namespace Debug {

// Remote debugger reports (eventsysdebug.cpp).
void ReportSequencer(EventSequencer::IEngine *engine, bool added);
void ReportTaggedEvent(const EventSequencer::System *system, EventSys::Hash32 tag, float externalTime);
void ReportTimedEvent(const EventSequencer::System *system, float time, float externalTime);
void ReportEventList(const EventSequencer::System *system, EventSys::Hash32 eventlist, float externalTime);
void ReportSetState(const EventSequencer::System *system, EventSys::Hash32 state, float externalTime);
void ReportAction(const EventSequencer::System *system, EventSys::Hash32 newaction, float externalTime);
void ReportInvokeStimulus(const EventSequencer::System *system, EventSys::Hash32 stimulus, float externalTime);

} // namespace Debug

namespace Internal {

// Stimulus filter expressions (eventexpressions.cpp).
ExprValType EvaluateExpression(const EventSys::Data::Expression *expr, ExprValType (*lookup)(unsigned int, unsigned int, const void *, const ExprValType *), const void *context, const ExprValType *values);

} // namespace Internal
} // namespace EventSys

namespace EventSys {
namespace Data {

struct EventSeqEngine;

} // namespace Data

namespace Pipe {

class Data;

} // namespace Pipe
} // namespace EventSys

namespace EventSequencer {

/// The registered engine definitions, by engine name.
struct DataMap : public eastl::map<EventSys::Hash32,EventSys::Pipe::Data const *,eastl::less<EventSys::Hash32>,EventSys::Internal::eastl_alloc>
{
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size);

    ~DataMap();
};

/// The engine implementation: the systems of one EventSeqEngine and the context they fire in.
class Engine : public IEngine
{
    const EventSys::Data::EventSeqEngine *mEngine;
    IContext *mContext;
    System *mSystems;
    unsigned int mNumSystems;
    unsigned int mHandle;
    bool mVerbose;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size);

    static IEngine *CreateInstance(IContext *context, const EventSys::Pipe::Data *data, float externalTime, float rate);

    virtual void Unload();

    void Unload(const EventSys::Data::EventSeqEngine *engineData);

    Engine(IContext *context, const EventSys::Data::EventSeqEngine *engineData, float externalTime, float rate);

    virtual ~Engine();

    virtual unsigned int GetHandle() const;

    virtual void Release();

    virtual const char *Name() const;

    virtual bool IsLoaded() const;

    virtual IContext *GetContext() const;

    virtual void SetContext(IContext *context);

    virtual unsigned int NumSystems() const;

    virtual EventSys::Hash32 GetSystemID(unsigned int index) const;

    virtual System *GetSystemByIndex(unsigned int index) const;

    virtual System *FindSystem(EventSys::Hash32 systemID) const;

    virtual bool AnySystemInAction() const;

    virtual bool ProcessStimulus(EventSys::Hash32 systemID, EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext, QueueMode mode);

    virtual bool ProcessStimulus(EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext, QueueMode mode);

    virtual bool Trigger(float externalTime, IContext *ifiringcontext, QueueMode mode);

    virtual bool FireEventTag(EventSys::Hash32 tag, IContext *ifiringcontext);

    virtual void Flush();

    virtual void Stop(float externalTime, bool flush, IContext *ifiringcontext);

    virtual void Complete(float externalTime, bool flush, IContext *ifiringcontext);

    virtual void Pause(float externalTime, IContext *ifiringcontext);

    virtual void Resume(float externalTime, IContext *ifiringcontext);

    virtual void Reset(float externalTime);

    virtual void SetVerbose(bool verbose);

    IContext *Context() const;

    System *GetSystems() const;

    virtual bool IsVerbose() const;
};

/// The running engines, sorted by handle, up to a fixed limit.
class InstanceMap
{
public:
    /// One running engine and its handle.
    struct Node
    {
        unsigned int Handle;
        Engine *Ref;

        Node(unsigned int handle, Engine *refrence);

        Node();

        bool operator<(const InstanceMap::Node &e) const;
    };

    typedef eastl::vector<InstanceMap::Node,EventSys::Internal::eastl_alloc> List;
private:
    eastl::vector<InstanceMap::Node,EventSys::Internal::eastl_alloc> mList;
    unsigned int mHandle;

public:
    static void *operator new(unsigned int, void *);

    static void *operator new(unsigned int size);

    static void operator delete(void *, void *);

    static void operator delete(void *mem, unsigned int size);

    InstanceMap(int limit);

    ~InstanceMap();

    unsigned int Add(Engine *engine);

    void Remove(unsigned int handle);

    Engine *Find(unsigned int handle);

    bool Available();

    unsigned int Count();

    Engine *GetAt(unsigned int index);

    /// Calls \a f on every running engine.
    template <typename F>
    void ForEach(F f);

private:
    InstanceMap::Node *Search(unsigned int handle);
};

} // namespace EventSequencer

/// InstanceMap::ForEach functor that unloads every engine running the engine data being removed.
struct OnRemoveEngineData
{
    const EventSys::Data::EventSeqEngine *mEngineData;

    OnRemoveEngineData(const EventSys::Data::EventSeqEngine *engine);

    void operator()(EventSequencer::Engine *engine);
};

namespace EventSequencer {

/// The name dictionary (Init with keep_dictionary), for debug output.
Dictionary *gDictionary;

} // namespace EventSequencer

/// The systems playing an action, in the order they started; Update advances them.
static EventSequencer::System *gActiveSystemList[kMaxActiveSystems];
namespace EventSys {
namespace Internal {

EventSys::IAllocator *Allocator;

} // namespace Internal
} // namespace EventSys

static unsigned int gNumActiveSystems;
static float gLastUpdateTime;                       ///< The external time of the last Update.
static EventSequencer::DataMap *gEngineData;        ///< The registered engine definitions.
static EventSequencer::InstanceMap *gInstanceMap;   ///< The running engines.
namespace EventSequencer {

// Stimuli the sequencer sends itself and the event tags its actions fire.
static EventSys::Hash32 gCreateStimulus(kEventSeq_CreateStimulus);
static EventSys::Hash32 gTriggerStimulus(kEventSeq_TriggerStimulus);
static EventSys::Hash32 gStartAction(kEventSeq_StartAction);
static EventSys::Hash32 gEndAction(kEventSeq_EndAction);
static EventSys::Hash32 gStopAction(kEventSeq_StopAction);
static EventSys::Hash32 gPauseAction(kEventSeq_PauseAction);
static EventSys::Hash32 gResumeAction(kEventSeq_ResumeAction);
static EventSys::Hash32 gUnloadAction(kEventSeq_UnloadAction);
static EventSys::Hash32 gStimulusParameter("stimulus");
static EventSys::Hash32 gStimulusResult("result");

/// Prints a trace line of a system when its engine (or EventSys) is verbose: the names of the
/// engine, the system and its state, then the printf-style message args (in parentheses).
#define EVENTSEQ_TRACE(args) \
    do \
    { \
        if (mEngine != NULL && mEngine->IsVerbose()) \
        { \
            Sk8::EventSysPrint("EventSequencer::[%s %s %s]::", mEngine->Name(), DictionaryLookup(ID()), \
                               DictionaryLookup(EventSys::Hash32(mCurrentState))); \
            Sk8::EventSysPrint args; \
        } \
    } while (0)

/**
  \brief Removes a system from the active list, moving the systems after it down one slot.
  \param index  Its index in gActiveSystemList (System::GetActiveIndex).
  \return       Whether a system was removed (false for an index past the list, e.g. kNotActive).
*/
// 0x8371EC18
static bool EraseActiveSystem(unsigned int index)
{
    if (index >= gNumActiveSystems)
        return false;

    // (The compiler turned this loop into a _blkmov.)
    for (unsigned int i = index; i < gNumActiveSystems - 1; ++i)
        gActiveSystemList[i] = gActiveSystemList[i + 1];

    --gNumActiveSystems;
    gActiveSystemList[gNumActiveSystems] = NULL;
    return true;
}

// 0x8371EC90
void *DataMap::operator new(unsigned int size)
{
    return EventSys::Internal::Alloc(size, "EventSequencer::DataMap");
}

// 0x8371ECB8
void DataMap::operator delete(void *mem, unsigned int size)
{
    EventSys::Internal::Free(mem, size, "EventSequencer::DataMap");
}

/**
  \brief Destroys the map; every engine definition must have been unregistered.
*/
// 0x8372BBF8
DataMap::~DataMap()
{
#line 73
    XCORE_ASSERT(empty());
}

// 0x8371ECE8
void *InstanceMap::operator new(unsigned int size)
{
    // (The shipped code names the instance map's allocations after DataMap too.)
    return EventSys::Internal::Alloc(size, "EventSequencer::DataMap");
}

// 0x8371ED10
void InstanceMap::operator delete(void *mem, unsigned int size)
{
    EventSys::Internal::Free(mem, size, "EventSequencer::DataMap");
}

// 0x8371ED40
InstanceMap::Node::Node(unsigned int handle, Engine *refrence)
: Handle(handle)
, Ref(refrence)
{
}

/**
  \brief Orders the nodes by handle (the list is sorted by it).
*/
// 0x8371ED50
bool InstanceMap::Node::operator<(const InstanceMap::Node &e) const
{
    return Handle < e.Handle;
}

/**
  \brief Calls f on each running engine, in handle order.
*/
// 0x83721CE8: ForEach<OnRemoveEngineData>
template <typename F>
void InstanceMap::ForEach(F f)
{
    for (List::iterator it = mList.begin(); it != mList.end(); ++it)
        f(it->Ref);
}

/**
  \brief Constructs an empty map with room for limit engines (it never grows past that: see
         Available).
*/
// 0x8372D5D0
InstanceMap::InstanceMap(int limit)
{
    mList.reserve(limit);
    mHandle = 0;
}

/**
  \brief Destroys the map; every engine must have been released.
*/
// 0x83727568
InstanceMap::~InstanceMap()
{
#line 115
    XCORE_ASSERT(mList.empty());
}

/**
  \brief Adds a running engine under the next handle.
  \return  The handle. Handles only increase, so the list stays sorted.
*/
// 0x8372E3C0
unsigned int InstanceMap::Add(Engine *engine)
{
    mList.push_back(Node(++mHandle, engine));
    return mHandle;
}

/**
  \brief Removes the engine with the given handle, which must be in the map.
*/
// 0x8372EA88
void InstanceMap::Remove(unsigned int handle)
{
    InstanceMap::Node *iter = Search(handle);
#line 129
    XCORE_ASSERT(iter!=mList.end());
    mList.erase(iter);
}

/**
  \brief The engine with the given handle, or NULL.
*/
// 0x8372BC58
Engine *InstanceMap::Find(unsigned int handle)
{
    InstanceMap::Node *node = Search(handle);
    if (node == mList.end())
        return NULL;
    return node->Ref;
}

/**
  \brief Whether another engine fits (the list does not grow past the room Init gave it).
*/
// 0x837235E8
bool InstanceMap::Available()
{
    return mList.size() < mList.capacity();
}

// 0x83723618
unsigned int InstanceMap::Count()
{
    return mList.size();
}

/**
  \brief The engine at the given position, in handle order.
*/
// 0x83723630
Engine *InstanceMap::GetAt(unsigned int index)
{
#line 149
    XCORE_ASSERT(index< Count());
    return mList[index].Ref;
}

/**
  \brief Binary search of the list for a handle.
  \return  Its node, or mList.end().
*/
// 0x83729468
InstanceMap::Node *InstanceMap::Search(unsigned int handle)
{
    InstanceMap::Node *node = eastl::lower_bound(mList.begin(), mList.end(), Node(handle, NULL));
    if (node != mList.end() && node->Handle == handle)
        return node;
    return mList.end();
}

// 0x8371ED68
void *Dictionary::operator new(unsigned int size)
{
    return EventSys::Internal::Alloc(size, "EventSequencer::Dictionary");
}

// 0x83729510
void Dictionary::operator delete(void *mem, unsigned int size)
{
    EventSys::Internal::Free(mem, size, "EventSequencer::Dictionary");
}

// 0x837294D0
Dictionary::Dictionary()
{
}

/**
  \brief Destroys the dictionary; the strings of every registered engine data must have been
         removed (UnregisterEngines).
*/
// 0x83729550
Dictionary::~Dictionary()
{
#line 186
    XCORE_ASSERT_MSG(empty(), "Cannot shut down eventsequencer dictionary while sequences are still loaded\n");
}

/**
  \brief Adds a name under its hash (several names may share a hash).
*/
// 0x8372D620
void Dictionary::Add(const char *str, unsigned int key)
{
    insert(value_type(key, str));
}

/**
  \brief Removes the entry of this very string (by address) under its hash; it must be there.
*/
// 0x837295C8
void Dictionary::Remove(const char *str, unsigned int key)
{
    eastl::pair<iterator, iterator> range = equal_range(key);
    for (iterator it = range.first; it != range.second; ++it)
    {
        if (it->second == str)
        {
            erase(it);
            return;
        }
    }
#line 207
    XCORE_ASSERT(!"EventSys::Dictionary::Remove  corrupt dictionary");
}

/**
  \brief The first name with the given hash, or NULL.
*/
// 0x83729690
const char *Dictionary::Find(unsigned int key)
{
    eastl::pair<iterator, iterator> range = equal_range(key);
    if (range.first != end() && range.first->first == key)
        return range.first->second;
    return NULL;
}

// 0x8371ED90
void *Engine::operator new(unsigned int size)
{
    return EventSys::Internal::Alloc(size, "EventSequencer::Engine");
}

// 0x8372E5C8
void Engine::operator delete(void *mem, unsigned int size)
{
    EventSys::Internal::Free(mem, size, "EventSequencer::Engine");
}

/**
  \brief Creates a running engine from a registered engine definition and sends it the create
         stimulus.
  \param context       The context its systems run and fire their events in.
  \param data          The pipe data item holding the EventSeqEngine.
  \param externalTime  The current external time.
  \param rate          The action rate of its systems.
  \return              The engine, or NULL when the instance map is full.
*/
// 0x8372FEE8
IEngine *Engine::CreateInstance(IContext *context, const EventSys::Pipe::Data *data, float externalTime, float rate)
{
    if (!gInstanceMap->Available())
        return NULL;

    const EventSys::Data::EventSeqEngine *engineData = static_cast<const EventSys::Data::EventSeqEngine *>(data->GetDataConst());
    Engine *engine = new Engine(context, engineData, externalTime, rate);
    EventSys::Debug::ReportSequencer(engine, true);
    engine->ProcessStimulus(gCreateStimulus, externalTime, NULL, QUEUE_ALLOW);
    return engine;
}

/**
  \brief Unloads the engine if it runs the given engine definition (UnregisterEngines).
*/
// 0x8371EDB8
void Engine::Unload(const EventSys::Data::EventSeqEngine *engineData)
{
    if (engineData == mEngine)
        Unload();
}

/**
  \brief Constructs a running engine: registers it in the instance map, builds its systems and
         puts each into its initial state.
*/
// 0x8372E438
Engine::Engine(IContext *context, const EventSys::Data::EventSeqEngine *engineData, float externalTime, float rate)
: mEngine(engineData)
, mContext(context)
{
    mVerbose = false;
    mNumSystems = engineData->mNumSystems;
    mHandle = gInstanceMap->Add(this);

    // The systems live in one block; the shipped code constructs the first one with the
    // allocation (also when there are none) and the others in a loop.
    const EventSys::Data::EventSeqSystem *const *systems = mEngine->GetSystems();
    mSystems = new (EventSys::Internal::Alloc(mNumSystems * sizeof(System), "EventSequencerSystems")) System(this, systems[0], externalTime, rate);
    for (unsigned int i = 1; i < mNumSystems; ++i)
        new (&mSystems[i]) System(this, systems[i], externalTime, rate);

    for (unsigned int i = 0; i < mNumSystems; ++i)
        mSystems[i].SetState(externalTime, mSystems[i].GetInitialState());
}

/**
  \brief Destroys the systems (taking them off the active list) and leaves the instance map.
*/
// 0x8372EAF8
Engine::~Engine()
{
    for (unsigned int i = 0; i < mNumSystems; ++i)
        mSystems[i].~System();

    EventSys::Internal::Free(mSystems, mNumSystems * sizeof(System), "EventSequencerSystems");
    gInstanceMap->Remove(mHandle);
}

// 0x8372E5F8
unsigned int Engine::GetHandle() const
{
    return mHandle;
}

/**
  \brief Destroys the engine (reporting it to the debugger first).
*/
// 0x8372E7B0
void Engine::Release()
{
    EventSys::Debug::ReportSequencer(this, false);
    delete this;
}

/**
  \brief The name of the engine definition, or NULL once unloaded.
*/
// 0x8372E600
const char *Engine::Name() const
{
    if (mEngine != NULL)
        return mEngine->mName;
    return NULL;
}

// 0x8372E620
bool Engine::IsLoaded() const
{
    return mEngine != NULL;
}

/**
  \brief Unloads every system (each fires its unload tag) and drops the engine definition; the
         engine stays allocated until Release.
*/
// 0x8372ECE0
void Engine::Unload()
{
    if (mEngine != NULL)
    {
        EventSys::Debug::ReportSequencer(this, false);
        for (unsigned int i = 0; i < mNumSystems; ++i)
            mSystems[i].Unload();
        mEngine = NULL;
    }
}

// 0x8372E638
IContext *Engine::GetContext() const
{
    return mContext;
}

// 0x8372E640
void Engine::SetContext(IContext *context)
{
    mContext = context;
}

// 0x8372E648
unsigned int Engine::NumSystems() const
{
    return mNumSystems;
}

/**
  \brief The ID of the system at index, or 0 when unloaded or out of range.
*/
// 0x8372E650
EventSys::Hash32 Engine::GetSystemID(unsigned int index) const
{
    if (mEngine != NULL && index < mNumSystems)
        return EventSys::Hash32(mEngine->GetSystemIDs()[index]);
    return EventSys::Hash32();
}

// 0x8372E688
System *Engine::GetSystemByIndex(unsigned int index) const
{
    if (index >= mNumSystems)
        return NULL;
    return &mSystems[index];
}

/**
  \brief The system with the given ID, or NULL.
*/
// 0x8372E8C0
System *Engine::FindSystem(EventSys::Hash32 systemID) const
{
    if (mEngine == NULL)
        return NULL;
    return GetSystemByIndex(mEngine->FindSystemIndex(systemID.Value));
}

/**
  \brief Whether any system plays an action.
*/
// 0x8372E720
bool Engine::AnySystemInAction() const
{
    bool inAction = false;
    for (unsigned int i = 0; i < mNumSystems && !inAction; ++i)
        inAction |= mSystems[i].IsInAction();
    return inAction;
}

/**
  \brief Sends a stimulus to one system.
  \return  Whether the system took it (invoked or queued it).
*/
// 0x83732578
bool Engine::ProcessStimulus(EventSys::Hash32 systemID, EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext, QueueMode mode)
{
    if (!IsLoaded())
        return false;

    System *system = FindSystem(systemID);
    if (system == NULL)
        return false;
    return system->ProcessStimulus(stimulus, externalTime, ifiringcontext, mode);
}

/**
  \brief Sends a stimulus to every system.
  \return  Whether any system took it.
*/
// 0x83732620
bool Engine::ProcessStimulus(EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext, QueueMode mode)
{
    if (!IsLoaded())
        return false;

    bool processed = false;
    for (unsigned int i = 0; i < mNumSystems; ++i)
    {
        if (mSystems[i].ProcessStimulus(stimulus, externalTime, ifiringcontext, mode))
            processed = true;
    }
    return processed;
}

/**
  \brief Sends the trigger stimulus to every system.
  \return  Whether any system took it.
*/
// 0x837326E0
bool Engine::Trigger(float externalTime, IContext *ifiringcontext, QueueMode mode)
{
    if (!IsLoaded())
        return false;

    bool triggered = false;
    for (unsigned int i = 0; i < mNumSystems; ++i)
    {
        if (mSystems[i].ProcessStimulus(gTriggerStimulus, externalTime, ifiringcontext, mode))
            triggered = true;
    }
    return triggered;
}

/**
  \brief Fires the event list of a tag in every system whose action has it.
  \return  Whether any system fired it.
*/
// 0x8372ED48
bool Engine::FireEventTag(EventSys::Hash32 tag, IContext *ifiringcontext)
{
    if (!IsLoaded())
        return false;

    bool fired = false;
    for (unsigned int i = 0; i < mNumSystems; ++i)
    {
        if (mSystems[i].FireEventTag(tag, ifiringcontext))
            fired = true;
    }
    return fired;
}

// 0x8372E928
void Engine::Flush()
{
    for (unsigned int i = 0; i < mNumSystems; ++i)
        mSystems[i].Flush();
}

// 0x8372E978
void Engine::Stop(float externalTime, bool flush, IContext *ifiringcontext)
{
    for (unsigned int i = 0; i < mNumSystems; ++i)
        mSystems[i].Stop(externalTime, flush, ifiringcontext);
}

// 0x83730010
void Engine::Complete(float externalTime, bool flush, IContext *ifiringcontext)
{
    for (unsigned int i = 0; i < mNumSystems; ++i)
        mSystems[i].Complete(externalTime, flush, ifiringcontext);
}

// 0x83730080
void Engine::Pause(float externalTime, IContext *ifiringcontext)
{
    for (unsigned int i = 0; i < mNumSystems; ++i)
        mSystems[i].Pause(externalTime, ifiringcontext);
}

// 0x837300E8
void Engine::Resume(float externalTime, IContext *ifiringcontext)
{
    for (unsigned int i = 0; i < mNumSystems; ++i)
        mSystems[i].Resume(externalTime, ifiringcontext);
}

/**
  \brief Resets every system to its initial state (keeping its action rate) and sends the create
         stimulus again.
*/
// 0x83732848
void Engine::Reset(float externalTime)
{
    if (IsLoaded())
    {
        for (unsigned int i = 0; i < mNumSystems; ++i)
            mSystems[i].Reset(externalTime, mSystems[i].GetActionRate(), NULL);
        ProcessStimulus(gCreateStimulus, externalTime, NULL, QUEUE_ALLOW);
    }
}

// 0x8372E6B0
void Engine::SetVerbose(bool verbose)
{
    mVerbose = verbose;
}

// 0x8371EDD8
IContext *Engine::Context() const
{
    return mContext;
}

// 0x8371EDE0
System *Engine::GetSystems() const
{
    return mSystems;
}

/**
  \brief Whether the engine traces: set on the engine, or sequencer verbosity on for all.
*/
// 0x8372E6B8
bool Engine::IsVerbose() const
{
    return mVerbose || EventSys::Debug::IsVerbose(EventSys::Debug::VERBOSE_SEQUENCERS);
}

/**
  \brief Starts the sequencer (after EventSys::Init): the instance map, the engine data map and,
         if wanted, the name dictionary.
  \param max_sequencers   How many engines can run at once.
  \param keep_dictionary  Whether to keep the names of registered engine data for debug output.
*/
// 0x8372D670
void Init(int max_sequencers, bool keep_dictionary)
{
#line 549
    XCORE_ASSERT(EventSys::Exists());

    if (keep_dictionary)
        gDictionary = new Dictionary;
    else
        gDictionary = NULL;

    gInstanceMap = new InstanceMap(max_sequencers);
    gLastUpdateTime = 0.0f;
    gNumActiveSystems = 0;
    gEngineData = new DataMap;
}

/**
  \brief Sets the external time the next Update advances from.
*/
// 0x8371EDE8
void Reset(float externalTime)
{
    gLastUpdateTime = externalTime;
}

/**
  \brief Shuts the sequencer down; no system may still play an action.
*/
// 0x8372D830
void Shutdown()
{
#line 575
    XCORE_ASSERT(gNumActiveSystems == 0);

    delete gInstanceMap;
    gInstanceMap = NULL;
    delete gEngineData;
    gEngineData = NULL;
    delete gDictionary;
    gDictionary = NULL;
}

/**
  \brief Advances every system that plays an action to the given external time.
*/
// 0x83730150
void Update(float externalTime)
{
    if (externalTime > gLastUpdateTime)
    {
        for (unsigned int i = 0; i < gNumActiveSystems; )
        {
            // A system whose action ended leaves the list and the next one moves into slot i.
            if (!gActiveSystemList[i]->Update(i, externalTime))
                ++i;
        }
        gLastUpdateTime = externalTime;
    }
}

/**
  \brief Advances the systems by deltaTime past the last update.
*/
// 0x837301D0
void UpdateDelta(float deltaTime)
{
    if (deltaTime > 0.0f)
        Update(gLastUpdateTime + deltaTime);
}

/**
  \brief Registers the engine definitions of a loaded event sequence pipe group (and adds its
         string tables to the dictionary).
  \param binary_data  The group, in memory; its offsets are resolved in place.
  \return             The number of engine definitions.
*/
// 0x837318B0
unsigned int RegisterEngines(const void *binary_data)
{
#line 605
    XCORE_ASSERT_MSG(gEngineData != NULL, "EventSys: Sequencers not available, see EventSys::Init");

    // The data is used where it was loaded: its offsets become pointers in place.
    const EventSys::Pipe::Group *group = EventSys::Pipe::Group::Deserialize(binary_data, true, 0);
    EventSys::Data::ResolveTagReferences(group, 0);

    const unsigned int numEngines = group->DataCountType(kEngineDataType);
    for (unsigned int i = 0; i < numEngines; ++i)
    {
        const EventSys::Pipe::Data *data = group->DataLocate(kEngineDataType, i);
        const EventSys::Data::EventSeqEngine *engineData = static_cast<const EventSys::Data::EventSeqEngine *>(data->GetDataConst());
#line 616
        XCORE_ASSERT_MSG(engineData->mVersion / 10000 % 100 == kEventSeqMajorVersion, "EventSys: event sequence data major version mismatch");
        XCORE_ASSERT_MSG(engineData->mVersion / 100 % 100 == kEventSeqMinorVersion, "EventSys: event sequence data minor version mismatch");

        EventSys::Hash32 nameHash(engineData->mName);
#line 622
        XCORE_ASSERT_MSG(gEngineData->find(nameHash) == gEngineData->end(), "ERROR: duplicate event sequence engine name: \"%s\"", engineData->mName);
        (*gEngineData)[nameHash] = data;
    }

    if (gDictionary != NULL)
    {
        // Each string table is a run of NUL-terminated names.
        for (const EventSys::Pipe::Data *strings = group->DataLocateFirst(kStringDataType, EventSys::Pipe::kNoIndex, EventSys::Pipe::kNoIndex);
             strings != group->DataEnd() && strings->Type() == kStringDataType; ++strings)
        {
            const char *str = static_cast<const char *>(strings->GetDataConst());
            const char *end = str + strings->DataSize();
            for (; str < end; str += strlen(str) + 1)
                gDictionary->Add(str, EventSys::Hash32(str).Value);
        }
    }

    return numEngines;
}

} // namespace EventSequencer

/**
  \brief Constructs the functor for one engine definition.
*/
// 0x8371EDF8
OnRemoveEngineData::OnRemoveEngineData(const EventSys::Data::EventSeqEngine *engine)
: mEngineData(engine)
{
}

/**
  \brief Unloads the engine if it runs the engine definition being removed.
*/
// 0x8371EE00
void OnRemoveEngineData::operator()(EventSequencer::Engine *engine)
{
    engine->Unload(mEngineData);
}

namespace EventSequencer {

/**
  \brief Unregisters the engine definitions of a pipe group RegisterEngines registered: unloads
         the engines running them and removes its strings from the dictionary.
  \return  The number of engine definitions.
*/
// 0x837301F8
unsigned int UnregisterEngines(const void *binary_data)
{
#line 660
    XCORE_ASSERT_MSG(gEngineData != NULL, "EventSys: Sequencers not available, see EventSys::Init");

    // (Offsets were resolved by RegisterEngines.)
    const EventSys::Pipe::Group *group = EventSys::Pipe::Group::Deserialize(binary_data, false, 0);

    const unsigned int numEngines = group->DataCountType(kEngineDataType);
    for (unsigned int i = 0; i < numEngines; ++i)
    {
        const EventSys::Pipe::Data *data = group->DataLocate(kEngineDataType, i);
        const EventSys::Data::EventSeqEngine *engineData = static_cast<const EventSys::Data::EventSeqEngine *>(data->GetDataConst());
        EventSys::Hash32 nameHash(engineData->mName);

        gInstanceMap->ForEach(OnRemoveEngineData(engineData));
#line 673
        XCORE_ASSERT((*gEngineData)[nameHash] == data);
        gEngineData->erase(nameHash);
    }

    if (gDictionary != NULL)
    {
        for (const EventSys::Pipe::Data *strings = group->DataLocateFirst(kStringDataType, EventSys::Pipe::kNoIndex, EventSys::Pipe::kNoIndex);
             strings != group->DataEnd() && strings->Type() == kStringDataType; ++strings)
        {
            const char *str = static_cast<const char *>(strings->GetDataConst());
            const char *end = str + strings->DataSize();
            for (; str < end; str += strlen(str) + 1)
                gDictionary->Remove(str, EventSys::Hash32(str).Value);
        }
    }

    return numEngines;
}

} // namespace EventSequencer

/**
  \brief The registered engine definition with the given name, or NULL.
*/
// 0x83727670
static const EventSys::Pipe::Data *FindEngineData(EventSys::Hash32 name)
{
    EventSequencer::DataMap::iterator it = gEngineData->find(name);
    if (it == gEngineData->end())
        return NULL;
    return it->second;
}

namespace EventSequencer {

/**
  \brief The number of running engines.
*/
// 0x837236D0
unsigned int Count()
{
    if (gInstanceMap != NULL)
        return gInstanceMap->Count();
    return 0;
}

/**
  \brief The running engine at the given position, in handle order.
*/
// 0x83723700
IEngine *GetAt(unsigned int index)
{
    if (gInstanceMap != NULL)
        return gInstanceMap->GetAt(index);
    return NULL;
}

/**
  \brief The running engine with the given handle, or NULL.
*/
// 0x8372BD80
IEngine *Find(unsigned int handle)
{
    if (gInstanceMap == NULL)
        return NULL;
    return gInstanceMap->Find(handle);
}

/**
  \brief Creates a running engine from the registered engine definition with the given name.
  \return  The engine, or NULL when the name is unknown or no more engines fit.
*/
// 0x837305C8
IEngine *Create(IContext *context, EventSys::Hash32 name, float externalTime, float rate)
{
    if (gInstanceMap == NULL || !gInstanceMap->Available())
        return NULL;

    const EventSys::Pipe::Data *data = FindEngineData(name);
    if (data == NULL)
        return NULL;
    return Engine::CreateInstance(context, data, externalTime, rate);
}

/**
  \brief The name of a hash, for debug output: "<null>" for 0, "<unknown>" when the dictionary
         is off or lacks it.
*/
// 0x83729770
const char *DictionaryLookup(EventSys::Hash32 id)
{
    if (id.Value == 0)
        return "<null>";
    if (gDictionary == NULL)
        return "<unknown>";

    const char *name = gDictionary->Find(id.Value);
    if (name == NULL)
        return "<unknown>";
    return name;
}

/**
  \brief The system's ID in its engine definition (0 once unloaded).
*/
// 0x8371EE28
EventSys::Hash32 System::ID() const
{
    if (mSystem != NULL && mEngine != NULL)
        return mEngine->GetSystemID(this - mEngine->GetSystems());
    return EventSys::Hash32();
}

// 0x8371EE98
IEngine *System::GetEngine() const
{
    return mEngine;
}

/**
  \brief The engine's context, or NULL once unloaded.
*/
// 0x8371EEA0
IContext *System::GetContext() const
{
    if (mEngine != NULL)
        return mEngine->Context();
    return NULL;
}

// 0x8371EEC0
EventSys::Hash32 System::GetState() const
{
    return EventSys::Hash32(mCurrentState);
}

// 0x8371EED0
EventSys::Hash32 System::GetInitialState() const
{
    return EventSys::Hash32((mSystem != NULL) ? mSystem->mInitialState : 0);
}

// 0x8371EEF0
EventSys::Hash32 System::GetDefaultState() const
{
    return EventSys::Hash32((mSystem != NULL) ? mSystem->mDefaultState : 0);
}

/**
  \brief Puts the system into a state (its default state for an unknown one), stopping the
         action it plays and starting the state's own action.
*/
// 0x8372BDE8
void System::SetState(float externalTime, EventSys::Hash32 state)
{
    if (mSystem != NULL && mEngine != NULL)
    {
        if (IsInAction())
            Stop(externalTime, true, NULL);

        EventSys::Debug::ReportSetState(this, state, externalTime);

        const EventSys::Data::EventSeqSystem *system = mSystem;
        mState = system->FindState(state.Value);
        if (mState != NULL)
        {
            mCurrentState = state.Value;
        }
        else
        {
            mState = system->FindState(system->mDefaultState);
            mCurrentState = system->mDefaultState;
        }
#line 829
        XCORE_ASSERT(mState != 0);

        if (mState->mActionSeq != NULL)
            StartAction(mState->mActionSeq, 0, mState->mActionFlags, externalTime, NULL);
    }
}

/**
  \brief Whether the action plays in a loop.
*/
// 0x8371EF10
bool System::IsActionLooping() const
{
    return mAction != NULL && (mActionFlags & kActionFlagLooping) != 0;
}

/**
  \brief Whether the action is a transition into mEndState (not the current state's own action);
         stimuli arriving meanwhile are queued.
*/
// 0x8371EF40
bool System::IsInTransition() const
{
    return mAction != NULL && (mActionFlags & kActionFlagStateAction) == 0;
}

// 0x8371EF70
bool System::IsInAction() const
{
    return mAction != NULL;
}

/**
  \brief The name of the action playing, or 0.
*/
// 0x8371EF88
EventSys::Hash32 System::GetAction() const
{
    return EventSys::Hash32((mAction != NULL) ? mAction->mName : 0);
}

/**
  \brief Whether the action is paused (mPausedAt holds the external time it was paused at, -1
         when not paused).
*/
// 0x8371EFA8
bool System::IsPaused() const
{
    return mPausedAt >= 0.0f;
}

// 0x8371EFD0
float System::GetActionRate() const
{
    return mActionRate;
}

/**
  \brief How far the action has played, scaled by the action rate (0 when none plays).
*/
// 0x8371EFD8
float System::GetActionTime() const
{
    if (mAction != NULL)
        return mActionTime * mActionRate;
    return 0.0f;
}

/**
  \brief The action's duration scaled by the action rate (0 when none plays or the action has no
         end, a negative duration).
*/
// 0x8371F000
float System::GetActionDuration() const
{
    if (mAction == NULL)
        return 0.0f;

    const float duration = mAction->mDuration;
    if (duration >= 0.0f)
        return mActionRate * duration;
    return 0.0f;
}

// 0x837297D8
void System::SetActionRate(float rate)
{
    mActionRate = rate;
    EVENTSEQ_TRACE(("SetActionRate(%f)\n", rate));
}

/**
  \brief Drops the queued stimuli.
*/
// 0x837298A0
void System::Flush()
{
    if (IsLoaded())
    {
        for (unsigned int entry = 0; entry < kQueueLength; ++entry)
            mQueuedStimuli[entry] = 0;
        mQueueEndState = mEndState;
        EVENTSEQ_TRACE(("Flush()\n"));
    }
}

/**
  \brief Stops the action playing (firing the stop tag); a transition still ends in its state.
  \param flush  Whether to drop the queued stimuli.
*/
// 0x83729970
void System::Stop(float externalTime, bool flush, IContext *ifiringcontext)
{
    if (IsInAction())
    {
        EVENTSEQ_TRACE(("Stop(%f)\n", externalTime));
#line 933
        XCORE_ASSERT(externalTime >= 0.0f);
        TerminateAction(gStopAction, GetActiveIndex(), externalTime, flush, ifiringcontext);
    }
}

/**
  \brief Ends the action playing as if it had played to its end: fires its remaining timed events
         and its end tag.
  \param flush  Whether to drop the queued stimuli.
*/
// 0x8372EE58
void System::Complete(float externalTime, bool flush, IContext *ifiringcontext)
{
    if (IsInAction())
    {
        EVENTSEQ_TRACE(("Complete(%f)\n", externalTime));
#line 950
        XCORE_ASSERT(externalTime >= 0.0f);
        // (The shipped code passes mActionLast, the external time of the last update, as the
        // action time to fire the timed events from.)
        FireTimedEvents(mActionLast, mAction->mDuration, externalTime);
        TerminateAction(gEndAction, GetActiveIndex(), externalTime, flush, ifiringcontext);
    }
}

/**
  \brief Pauses the action (firing the pause tag).
*/
// 0x8372EFD0
void System::Pause(float externalTime, IContext *ifiringcontext)
{
#line 959
    XCORE_ASSERT(externalTime >= 0.0f);
    if (!IsPaused())
    {
        EVENTSEQ_TRACE(("Pause(%f)\n", externalTime));
        mPausedAt = externalTime;
        FireEventTag(gPauseAction, externalTime, ifiringcontext);
    }
}

/**
  \brief Resumes a paused action (firing the resume tag); the time spent paused does not count.
*/
// 0x8372F108
void System::Resume(float externalTime, IContext *ifiringcontext)
{
    if (IsLoaded())
    {
#line 980
        XCORE_ASSERT(externalTime >= 0.0f);
        if (IsPaused())
        {
            EVENTSEQ_TRACE(("Resume(%f)\n", externalTime));
            mActionLast += externalTime - mPausedAt;
            mPausedAt = -1.0f;
            FireEventTag(gResumeAction, externalTime, ifiringcontext);
        }
    }
}

/**
  \brief Resets the system to its initial state with a new action rate and sends it the create
         stimulus.
*/
// 0x837327A0
void System::Reset(float externalTime, float rate, IContext *ifiringcontext)
{
    if (IsLoaded())
    {
        InternalReset(rate);
        SetState(externalTime, GetInitialState());
        ProcessStimulus(gCreateStimulus, externalTime, ifiringcontext, QUEUE_ALLOW);
    }
}

/**
  \brief Handles a stimulus: invokes it now, or queues it while a transition plays.
  \param mode  What to do with a stimulus that arrives during a transition (QueueMode).
  \return      Whether the stimulus was invoked or queued.
*/
// 0x83732170
bool System::ProcessStimulus(EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext, QueueMode mode)
{
    if (!IsLoaded())
        return false;

    bool processed = false;
    if (mSystem != NULL)
    {
#line 1017
        XCORE_ASSERT(externalTime >= 0.0f);

        if (mode == QUEUE_ABORT)
        {
            if (IsInTransition())
                Stop(externalTime, true, NULL);
        }
        else if (mode == QUEUE_FLUSH && mQueuedStimuli[0] != 0)
        {
            Flush();
        }

        if (!IsInTransition())
            return InvokeStimulus(stimulus, externalTime, ifiringcontext);

        // A transition plays: the stimulus may wait in the queue.
        bool canQueue;
        if (mode == QUEUE_DISABLE)
            return false;
        else if (mode == QUEUE_SHALLOW)
            canQueue = mQueuedStimuli[0] == 0;
        else if (mode == QUEUE_ALLOW)
            canQueue = mQueuedStimuli[kQueueLength - 1] == 0;
        else
            canQueue = false;

        if (canQueue)
        {
            unsigned int entry = 0;
            while (mQueuedStimuli[entry] != 0)
            {
#line 1042
                XCORE_ASSERT(entry < kQueueLength);
                ++entry;
            }

            // The state the system will be in when the stimulus comes out of the queue: where
            // the last queued stimulus leads, or where the transition ends.
            unsigned int queueEndState;
            if (IsInTransition())
                queueEndState = (mQueuedStimuli[0] != 0) ? mQueueEndState : mEndState;
            else
                queueEndState = mCurrentState;

            const EventSys::Data::EventSeqSystem *system = mSystem;
            const EventSys::Data::EventSeqState *endState = system->FindState(queueEndState);
            if (endState == NULL)
                endState = system->FindState(system->mDefaultState);
#line 1062
            XCORE_ASSERT(endState != 0);

            stimulus = ExecuteFilter(endState, stimulus, ifiringcontext);
            const EventSys::Data::EventSeqResponse *response = endState->FindResponse(stimulus.Value);
            if (response != NULL)
            {
                mQueuedStimuli[entry] = stimulus.Value;
                mQueueEndState = response->mEndState;
                EVENTSEQ_TRACE(("QueuedStimulus(%s, %f, %d)\n", DictionaryLookup(stimulus), externalTime, mode));
                processed = true;
            }
        }
    }
    return processed;
}

/**
  \brief Sends the trigger stimulus to the system.
*/
// 0x83732500
bool System::Trigger(float externalTime, IContext *ifiringcontext, QueueMode mode)
{
#line 1093
    XCORE_ASSERT(externalTime >= 0.0f);
    return ProcessStimulus(gTriggerStimulus, externalTime, ifiringcontext, mode);
}

/**
  \brief Fires the event list of a tag if the action playing has the tag.
  \return  Whether it fired.
*/
// 0x8372D918
bool System::FireEventTag(EventSys::Hash32 tag, float externalTime, IContext *ifiringcontext) const
{
    const EventSys::Data::EventSeqAction *action = mAction;
    if (action == NULL)
        return false;

    const unsigned int tagIndex = mAction->GetTagIndex(tag.Value);
    if (tagIndex >= action->mNumTags)
        return false;

    EventSys::Debug::ReportTaggedEvent(this, tag, externalTime);
    FireActionEventList(true, tagIndex, ifiringcontext, externalTime);
    return true;
}

/**
  \brief Fires the event list of a tag at the time of the last update.
*/
// 0x8372D9A8
bool System::FireEventTag(EventSys::Hash32 tag, IContext *ifiringcontext) const
{
    return FireEventTag(tag, gLastUpdateTime, ifiringcontext);
}

/**
  \brief Constructs a system of an engine in no state (Engine sets the initial one).
*/
// 0x837276E0
System::System(Engine *engine, const EventSys::Data::EventSeqSystem *system, float externalTime, float rate)
: mEngine(engine)
, mSystem(system)
, mState(NULL)
, mAction(NULL)
{
    InternalReset(rate);
}

// 0x83723728
System::~System()
{
    if (IsInAction())
        EraseActiveSystem(GetActiveIndex());
}

/**
  \brief Advances the action playing to the given external time: fires the timed events passed
         and ends a transition (or restarts a looping action) at the action's end.
  \param index  The system's index in the active list.
  \return       Whether the system left the active list.
*/
// 0x8372F268
bool System::Update(unsigned int index, float externalTime)
{
    if (!IsLoaded())
        return false;

#line 1137
    XCORE_ASSERT(this->IsInAction());
    XCORE_ASSERT(externalTime >= 0.0f);

    if (mActionLast < externalTime && !IsPaused())
    {
        const float startActionTime = mActionTime;
        if (mActionLast < 0.0f)
            mActionTime = 0.0f;     // the action's first update
        else
            mActionTime += (externalTime - mActionLast) * mActionRate;
        FireTimedEvents(startActionTime, mActionTime, externalTime);

        // A negative duration never ends.
        const float duration = mAction->mDuration;
        if (duration >= 0.0f && mActionTime >= duration)
        {
            if (IsInTransition())
                return TerminateAction(gEndAction, index, externalTime, false, NULL);
            if (IsActionLooping())
                mActionTime = 0.0f;
        }
        mActionLast = externalTime;
    }
    return false;
}

/**
  \brief Ends the action playing (firing the given tag) and runs the oldest queued stimulus. A
         transition ends by entering the state it leads to.
  \param index       The system's index in the active list.
  \param flushQueue  Whether to drop the queued stimuli first.
  \return            Whether the system left the active list.
*/
// 0x8372D9E0
bool System::TerminateAction(EventSys::Hash32 tag, unsigned int index, float externalTime, bool flushQueue, IContext *ifiringcontext)
{
    if (!IsLoaded())
        return false;

    bool erased = false;
    if (flushQueue)
        Flush();

    if (IsInTransition())
    {
        FireEventTag(tag, externalTime, ifiringcontext);
        mAction = NULL;
        mPausedAt = -1.0f;
        erased = EraseActiveSystem(index);
        SetState(externalTime, EventSys::Hash32(mEndState));
    }
    else if (IsInAction())
    {
        // The state's own action ends; the system stays in its state.
        FireEventTag(tag, externalTime, ifiringcontext);
        mAction = NULL;
        mPausedAt = -1.0f;
        return EraseActiveSystem(index);
    }

    if (mQueuedStimuli[0] != 0)
    {
        // Pop the oldest stimulus: every entry moves down one, 0 comes in at the back.
        unsigned int stimulus = 0;
        for (int entry = kQueueLength - 1; entry >= 0; --entry)
        {
            const unsigned int next = mQueuedStimuli[entry];
            mQueuedStimuli[entry] = stimulus;
            stimulus = next;
        }
        InvokeStimulus(EventSys::Hash32(stimulus), externalTime, ifiringcontext);
    }
    return erased;
}

/**
  \brief Starts an action: puts the system on the active list, fires the start tag and runs the
         first update.
  \param end_state    The state a transition action leads to.
  \param actionflags  kActionFlagStateAction / kActionFlagLooping.
*/
// 0x8372F448
void System::StartAction(const EventSys::Data::EventSeqAction *action, unsigned int end_state, unsigned int actionflags, float externalTime, IContext *ifiringcontext)
{
    if (!IsLoaded())
        return;

    if (gNumActiveSystems >= kMaxActiveSystems)
    {
        if (mEngine != NULL && mEngine->IsVerbose())
            Sk8::EventSysPrint("EventSequencer out of active system slots, limit of %d, could not start action %s\n", kMaxActiveSystems, DictionaryLookup(EventSys::Hash32(action->mName)));
        return;
    }

#line 1244
    XCORE_ASSERT(action!=0);
    XCORE_ASSERT(!this->IsInAction());

    mAction = action;
    mEndState = end_state;
    mActionFlags = actionflags;
    mActionTime = -1.0f;
    mActionLast = -1.0f;

    const unsigned int index = gNumActiveSystems++;
    gActiveSystemList[index] = this;

    EventSys::Debug::ReportAction(this, EventSys::Hash32(mAction->mName), externalTime);
    FireEventTag(gStartAction, externalTime, ifiringcontext);
    Update(index, externalTime);
}

/**
  \brief Runs a stimulus through the current state's filter and starts the action of the
         state's response to it (ending the state's own action first).
  \return  Whether the state responded.
*/
// 0x83731EE8
bool System::InvokeStimulus(EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext)
{
    if (!IsLoaded())
        return false;

    if (mState == NULL)
    {
        EVENTSEQ_TRACE(("InvokeStimulus Failed(%s, %f), system not in any state\n", DictionaryLookup(stimulus), externalTime));
        return false;
    }

#line 1282
    XCORE_ASSERT(!this->IsInTransition());

    stimulus = ExecuteFilter(mState, stimulus, ifiringcontext);
    const EventSys::Data::EventSeqResponse *response = mState->FindResponse(stimulus.Value);
    if (response == NULL)
        return false;

    if (gNumActiveSystems >= kMaxActiveSystems)
    {
        if (mEngine != NULL && mEngine->IsVerbose())
            Sk8::EventSysPrint("EventSequencer out of active system slots, limit of %d, could not invoke stimulus %s\n", kMaxActiveSystems, DictionaryLookup(stimulus));
        return false;
    }

    if (IsInAction())
        TerminateAction(gEndAction, GetActiveIndex(), externalTime, false, ifiringcontext);

    EventSys::Debug::ReportInvokeStimulus(this, stimulus, externalTime);
    StartAction(response->mActionSeq, response->mEndState, 0, externalTime, ifiringcontext);
    return true;
}

/**
  \brief Fires one event list of the action, with the dynamic data of this system as the engine's
         context and the firing context complete it.
  \param tagIndex  Whether index is a tag index (else a time index).
  \param index     Which tag or time of the action.
*/
// 0x8372BEE0
void System::FireActionEventList(bool tagIndex, unsigned int index, IContext *ifiringcontext, float externalTime) const
{
#line 1323
    XCORE_ASSERT(mAction != 0);
    XCORE_ASSERT(index < (tagIndex ? mAction->mNumTags : mAction->mNumTimes));

    EventSys::DynamicData data;
    data.fEventSeqSystem = ID();
    data.fEventSeqState = mCurrentState;
    data.fEventSeqEngine = mEngine->GetHandle();

    IContext *context = mEngine->Context();
    if (context != NULL && !context->GetDynamicData(this, &data))
    {
        EVENTSEQ_TRACE(("Context refused GetDynamicData\n"));
        return;
    }
    if (ifiringcontext != NULL && !ifiringcontext->GetDynamicData(this, &data))
    {
        EVENTSEQ_TRACE(("Firing Context refused GetDynamicData\n"));
        return;
    }

    const EventSys::Data::EventList *event_list = mAction->GetEventList(tagIndex, index);
#line 1373
    XCORE_ASSERT(event_list != 0);
    EventSys::Debug::ReportEventList(this, EventSys::Hash32(event_list->fNameHash), externalTime);
    EventSys::Internal::FireEventList(event_list, &data, mEngine->IsVerbose());
}

/**
  \brief Fires the timed events of the action between two action times: after startActionTime
         (an event exactly at it fired with the previous update) up to endActionTime.
*/
// 0x8372C200
void System::FireTimedEvents(float startActionTime, float endActionTime, float externalTime) const
{
    unsigned int index = mAction->GetTimeIndex(startActionTime);
    const float *times = mAction->GetTimeList();
    if (index >= mAction->mNumTimes)
        return;

    if (times[index] == startActionTime)
        ++index;

    for (; index < mAction->mNumTimes; ++index)
    {
        if (times[index] > endActionTime)
            break;
        EventSys::Debug::ReportTimedEvent(this, times[index], externalTime);
        FireActionEventList(false, index, NULL, externalTime);
    }
}

/**
  \brief Detaches the system from its engine (firing the unload tag).
*/
// 0x8372DB60
void System::Unload()
{
    if (IsLoaded())
    {
        EVENTSEQ_TRACE(("Unload()\n"));
        FireEventTag(gUnloadAction, gLastUpdateTime, NULL);
        InternalReset(mActionRate);
        mEngine = NULL;
    }
}

/**
  \brief Clears the system's state, action and queue (taking it off the active list).
*/
// 0x83723778
void System::InternalReset(float rate)
{
    if (IsInAction())
        EraseActiveSystem(GetActiveIndex());

    mActionRate = rate;
    mAction = NULL;
    mCurrentState = 0;
    mEndState = 0;
    mQueueEndState = 0;
    mPausedAt = -1.0f;
    mActionFlags = 0;
    mActionLast = -1.0f;
    mState = NULL;
    mActionTime = 0.0f;
    for (unsigned int entry = 0; entry < kQueueLength; ++entry)
        mQueuedStimuli[entry] = 0;
}

/**
  \brief The system's index in the active list, or kNotActive.
*/
// 0x8371F040
unsigned int System::GetActiveIndex() const
{
    for (unsigned int i = 0; i < gNumActiveSystems; ++i)
    {
        if (gActiveSystemList[i] == this)
            return i;
    }
    return kNotActive;
}

} // namespace EventSequencer

/**
  \brief The input lookup of stimulus filter expressions: one value of an input among the query
         results ExecuteFilter gathered.
  \param name      The input (QueryDesc::mInputName).
  \param subindex  Which of the input's values.
  \param context   The StimulusFilter.
  \param values    The query results.
  \return          The value; 0 for an unknown input or a subindex past the input's values.
*/
// 0x83723850
static EventSys::Internal::ExprValType StimulusFilterLookup(unsigned int name, unsigned int subindex, const void *context, const EventSys::Internal::ExprValType *values)
{
    const EventSys::Data::StimulusFilter *filter = static_cast<const EventSys::Data::StimulusFilter *>(context);
    const unsigned int numQueries = filter->mNumQueries;
    const unsigned int query = EventSys::BTree::Search(numQueries, filter->GetQueries(), name);

    EventSys::Internal::ExprValType value;
    if (query >= numQueries || subindex >= filter->GetQueries()[query].mCount)
        value.u = 0;
    else
        value = values[filter->GetQueries()[query].mIndex + subindex];
    return value;
}

namespace EventSequencer {

/**
  \brief Runs a stimulus through a state's filter: its expression may turn it into another
         stimulus.
  \param state     The state whose filter applies.
  \param stimulus  The stimulus.
  \return          The stimulus to respond to (the same one when the state has no filter).
*/
// 0x83731DB8
EventSys::Hash32 System::ExecuteFilter(const EventSys::Data::EventSeqState *state, EventSys::Hash32 stimulus, IContext *ifiringcontext) const
{
    if (state->mFilter != NULL)
    {
        // Both contexts are asked for their owner, though nothing here uses it.
        IContext *context = GetContext();
        if (context != NULL)
            context->GetContextOwner();
        if (ifiringcontext != NULL)
            ifiringcontext->GetContextOwner();

        const EventSys::Data::StimulusFilter *filter = state->mFilter;
#line 1482
        XCORE_ASSERT_MSG(filter->mNumQueries < kMaxFilterQueries, "Some crazy person created a filter with %d queries!", filter->mNumQueries);

        // Only queries without a query name, which stand for the stimulus itself, get a value.
        EventSys::Internal::ExprValType values[kMaxFilterQueries];
        const EventSys::Data::QueryDesc *queries = filter->GetQueries();
        for (unsigned int i = 0; i < filter->mNumQueries; ++i)
        {
            if (queries[i].mQueryName == 0)
                values[i].u = stimulus.Value;
        }

        stimulus = EventSys::Hash32(EventSys::Internal::EvaluateExpression(filter->GetExpression(), StimulusFilterLookup, filter, values).u);
    }
    return stimulus;
}

} // namespace EventSequencer
