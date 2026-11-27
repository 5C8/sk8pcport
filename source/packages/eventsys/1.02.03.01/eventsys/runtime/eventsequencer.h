// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The event sequencer: engines of state machines (systems) that play actions and fire event
/// lists in response to stimuli, built from EventSeqEngine data.

#ifndef EVENTSYS_RUNTIME_EVENTSEQUENCER_H
#define EVENTSYS_RUNTIME_EVENTSEQUENCER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys.h"

namespace EventSys {
namespace Data {

struct EventSeqAction;
struct EventSeqState;
struct EventSeqSystem;

} // namespace Data
} // namespace EventSys

namespace EventSequencer {

class Engine;
struct IContext;
class System;

/**
  \brief What ProcessStimulus does with a stimulus that arrives while a system plays an action:
  drop it, queue it only into an empty queue, queue it while there is room, flush the queue
  first, or abort the action.
*/
enum QueueMode
{
    QUEUE_DISABLE = 0,
    QUEUE_SHALLOW = 1,
    QUEUE_ALLOW = 2,
    QUEUE_FLUSH = 3,
    QUEUE_ABORT = 4,
};

/**
  \brief A running sequencer engine: the systems built from one EventSeqEngine, driven by
  stimuli, triggers and the external time. Created by EventSequencer::Create.
*/
class IEngine
{
public:
    virtual unsigned int GetHandle() const = 0;

    virtual void Release() = 0;

    virtual const char *Name() const = 0;

    virtual void Unload() = 0;

    virtual bool IsLoaded() const = 0;

    virtual IContext *GetContext() const = 0;

    virtual void SetContext(IContext *) = 0;

    virtual unsigned int NumSystems() const = 0;

    virtual EventSys::Hash32 GetSystemID(unsigned int) const = 0;

    virtual System *GetSystemByIndex(unsigned int) const = 0;

    virtual System *FindSystem(EventSys::Hash32) const = 0;

    virtual bool AnySystemInAction() const = 0;

    virtual bool ProcessStimulus(EventSys::Hash32, EventSys::Hash32, float, IContext *, QueueMode) = 0;

    virtual bool ProcessStimulus(EventSys::Hash32, float, IContext *, QueueMode) = 0;

    virtual bool Trigger(float, IContext *, QueueMode) = 0;

    virtual bool FireEventTag(EventSys::Hash32, IContext *) = 0;

    virtual void Flush() = 0;

    virtual void Stop(float, bool, IContext *) = 0;

    virtual void Complete(float, bool, IContext *) = 0;

    virtual void Pause(float, IContext *) = 0;

    virtual void Resume(float, IContext *) = 0;

    virtual void Reset(float) = 0;

    virtual void SetVerbose(bool) = 0;

    virtual bool IsVerbose() const = 0;

protected:
    IEngine()
    {
    }

    virtual ~IEngine()
    {
    }
};

/**
  \brief One state machine of a running engine: its current state, the action it plays and
  the stimuli queued while the action plays.
*/
class System
{
public:
    /// Room in the stimulus queue.
    enum
    {
        kQueueLength = 4,
    };

private:
    Engine *mEngine;
    const EventSys::Data::EventSeqSystem *mSystem;
    const EventSys::Data::EventSeqState *mState;
    const EventSys::Data::EventSeqAction *mAction;
    float mActionRate;
    float mActionTime;
    float mActionLast;
    unsigned int mActionFlags;
    float mPausedAt;
    unsigned int mCurrentState;
    unsigned int mEndState;
    unsigned int mQueueEndState;
    unsigned int mQueuedStimuli[4];

public:
    EventSys::Hash32 ID() const;

    IContext *GetContext() const;

    IEngine *GetEngine() const;

    EventSys::Hash32 GetState() const;

    EventSys::Hash32 GetInitialState() const;

    EventSys::Hash32 GetDefaultState() const;

    EventSys::Hash32 GetAction() const;

    void SetState(float externalTime, EventSys::Hash32 state);

    bool IsInTransition() const;

    bool IsInAction() const;

    bool IsPaused() const;

    bool IsLoaded() const
    {
        return mEngine != NULL;
    }

    float GetActionRate() const;

    float GetActionTime() const;

    float GetActionDuration() const;

    void SetActionRate(float rate);

    void Flush();

    void Stop(float externalTime, bool flush, IContext *ifiringcontext);

    void Complete(float externalTime, bool flush, IContext *ifiringcontext);

    void Pause(float externalTime, IContext *ifiringcontext);

    void Resume(float externalTime, IContext *ifiringcontext);

    void Reset(float externalTime, float rate, IContext *ifiringcontext);

    bool ProcessStimulus(EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext, QueueMode mode);

    bool Trigger(float externalTime, IContext *ifiringcontext, QueueMode mode);

private:
    bool FireEventTag(EventSys::Hash32 tag, float externalTime, IContext *ifiringcontext) const;

public:
    bool FireEventTag(EventSys::Hash32 tag, IContext *ifiringcontext) const;

private:
    System(Engine *engine, const EventSys::Data::EventSeqSystem *system, float externalTime, float rate);

    ~System();

    bool Update(unsigned int index, float externalTime);

    void StartAction(const EventSys::Data::EventSeqAction *action, unsigned int end_state, unsigned int actionflags, float externalTime, IContext *ifiringcontext);

    bool TerminateAction(EventSys::Hash32 tag, unsigned int index, float externalTime, bool flushQueue, IContext *ifiringcontext);

    bool InvokeStimulus(EventSys::Hash32 stimulus, float externalTime, IContext *ifiringcontext);

    void FireActionEventList(bool tagIndex, unsigned int index, IContext *ifiringcontext, float externalTime) const;

    void FireTimedEvents(float startActionTime, float endActionTime, float externalTime) const;

    void Unload();

    bool IsActionLooping() const;

    void InternalReset(float rate);

    unsigned int GetActiveIndex() const;

    EventSys::Hash32 ExecuteFilter(const EventSys::Data::EventSeqState *state, EventSys::Hash32 stimulus, IContext *ifiringcontext) const;

    // The engine constructs, unloads and destroys its systems; the global update ticks them.
    friend class Engine;
    friend void Update(float externalTime);
};

/// The context a sequencer runs and fires its events in: its owner, the dynamic data its
/// stimulus filters query, and a name for debug output.
struct IContext
{
    virtual void *GetContextOwner() = 0;

    virtual bool GetDynamicData(const System *, EventSys::DynamicData *) = 0;

    virtual int GetContextDebugName(char *, unsigned int) = 0;

protected:
    IContext();

    virtual ~IContext();
};

/// A context that carries its own copy of the dynamic data it supplies.
class DynamicContext : public EventSys::DynamicData, public IContext
{
    typedef EventSys::DynamicData base;

public:
    DynamicContext(const EventSys::DynamicData &);

    virtual ~DynamicContext();

    virtual void *GetContextOwner();

    virtual bool GetDynamicData(const System *, EventSys::DynamicData *);

    virtual int GetContextDebugName(char *, unsigned int);
};

void Init(int max_sequencers, bool keep_dictionary);

void Reset(float externalTime);

void Shutdown();

void Update(float externalTime);

void UpdateDelta(float deltaTime);

unsigned int RegisterEngines(const void *binary_data);

unsigned int UnregisterEngines(const void *binary_data);

unsigned int Count();

IEngine *GetAt(unsigned int index);

IEngine *Find(unsigned int handle);

IEngine *Create(IContext *context, EventSys::Hash32 name, float externalTime, float rate);

const char *DictionaryLookup(EventSys::Hash32 id);

} // namespace EventSequencer

#endif // EVENTSYS_RUNTIME_EVENTSEQUENCER_H
