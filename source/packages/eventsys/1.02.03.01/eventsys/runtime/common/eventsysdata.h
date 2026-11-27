// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The binary layouts of the event sequencer data (engines, systems, states, actions, event
/// lists, stimulus filters) as they sit in a loaded EventSys pipe, and the resolvers that turn
/// their tag references into pointers after loading.

#ifndef EVENTSYS_RUNTIME_COMMON_EVENTSYSDATA_H
#define EVENTSYS_RUNTIME_COMMON_EVENTSYSDATA_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsyspipe.h"

namespace EventSys {
namespace Data {

struct EventSeqState;
struct EventSeqSystem;
struct StimulusFilter;

/// One event of an EventList: the event's ID and size, and where its static data starts.
struct EventData
{
    unsigned int fEventID;
    unsigned int fEventSize;
    unsigned int fDataOffset;
    unsigned int fPad;

    const char *StaticData() const
    {
        return reinterpret_cast<const char *>(this) + fDataOffset;
    }

    char *StaticData();

    const EventData *NextEvent() const
    {
        return this + 1;
    }

    EventData *NextEvent();
};

/// A named list of events (fired together by an action); the EventData entries follow the header.
struct EventList
{
    unsigned int fNumEvents;
    unsigned int fNameHash;
    unsigned int fPad[2];

    const EventData *Event() const
    {
        return reinterpret_cast<const EventData *>(this + 1);
    }

    EventData *Event();
};

/**
  \brief An action a sequencer state plays: a timeline of mDuration seconds whose event lists fire
  on tags or at given times. The tag list, the time list and the event list pointers (one per
  tag, then one per time) follow the header.
*/
struct EventSeqAction
{
    unsigned int mName;
    unsigned int mNumTags;
    unsigned int mNumTimes;
    float mDuration;

    unsigned int *GetTagList();

    const unsigned int *GetTagList() const
    {
        return reinterpret_cast<const unsigned int *>(this + 1);
    }

    float *GetTimeList();

    const float *GetTimeList() const
    {
        return reinterpret_cast<const float *>(GetTagList() + mNumTags);
    }

    EventList **GetEventListArray();

    const EventList *const *GetEventListArray() const
    {
        return reinterpret_cast<const EventList *const *>(GetTimeList() + mNumTimes);
    }

    const EventList *GetEventList(bool tagIndex, unsigned int index) const
    {
        // The tag event lists come first in the array, the time event lists after them.
        return GetEventListArray()[tagIndex ? index : mNumTags + index];
    }

    unsigned int GetTagIndex(unsigned int tag) const;

    unsigned int GetTimeIndex(float t) const;
};

/// A sequencer engine definition: its systems, by ID and by pointer, follow the header.
struct EventSeqEngine
{
    const char *mName;
    unsigned int mNumSystems;
    unsigned int mVersion;

    unsigned int *GetSystemIDs();

    const unsigned int *GetSystemIDs() const
    {
        return reinterpret_cast<const unsigned int *>(this + 1);
    }

    EventSeqSystem **GetSystems();

    const EventSeqSystem *const *GetSystems() const
    {
        return reinterpret_cast<const EventSeqSystem *const *>(GetSystemIDs() + mNumSystems);
    }

    const unsigned int FindSystemIndex(unsigned int ident) const;

    const EventSeqSystem *FindSystem(unsigned int) const;
};

/// What a state does on one stimulus: the state to end in and the action to play on the way.
struct EventSeqResponse
{
    unsigned int mEndState;
    const EventSeqAction *mActionSeq;
};

/// A sequencer state: the stimuli it reacts to (one response each), the filter that may
/// redirect them, and the action it plays. The stimuli and responses follow the header.
struct EventSeqState
{
    unsigned int mNumStimuli;
    const StimulusFilter *mFilter;
    const EventSeqAction *mActionSeq;
    unsigned int mActionFlags;

    unsigned int *GetStimuli();

    const unsigned int *GetStimuli() const
    {
        return reinterpret_cast<const unsigned int *>(this + 1);
    }

    EventSeqResponse *GetResponses();

    const EventSeqResponse *GetResponses() const
    {
        return reinterpret_cast<const EventSeqResponse *>(GetStimuli() + mNumStimuli);
    }

    const EventSeqResponse *FindResponse(unsigned int stimulus) const;
};

/// A sequencer system (one state machine of an engine): its states, by ID and by pointer, follow
/// the header.
struct EventSeqSystem
{
    unsigned int mInitialState;
    unsigned int mDefaultState;
    unsigned int mNumStates;

    unsigned int *GetStateIDs();

    const unsigned int *GetStateIDs() const
    {
        return reinterpret_cast<const unsigned int *>(this + 1);
    }

    EventSeqState **GetStates();

    const EventSeqState *const *GetStates() const
    {
        return reinterpret_cast<const EventSeqState *const *>(GetStateIDs() + mNumStates);
    }

    const EventSeqState *FindState(unsigned int state) const;
};

/// A compiled stimulus filter expression: the names of its parameters, then its opcodes.
struct Expression
{
    unsigned int mNumOpCodes;
    unsigned int mNumParams;

    const unsigned int *ParamNames() const
    {
        return reinterpret_cast<const unsigned int *>(this + 1);
    }

    unsigned int *ParamNames();

    const unsigned char *OpCodes() const
    {
        return reinterpret_cast<const unsigned char *>(ParamNames() + mNumParams);
    }

    unsigned char *OpCodes();

    unsigned int Size() const;
};

/// The opcodes of an Expression.
enum ExpressionOpCodes
{
    kExpOpCode_Nop = 0,
    kExpOpCode_Literal = 1,
    kExpOpCode_Input = 2,
    kExpOpCode_Add = 3,
    kExpOpCode_Sub = 4,
    kExpOpCode_Mul = 5,
    kExpOpCode_Div = 6,
    kExpOpCode_Pow = 7,
    kExpOpCode_Negate = 8,
    kExpOpCode_Not = 9,
    kExpOpCode_And = 10,
    kExpOpCode_Or = 11,
    kExpOpCode_Equal = 12,
    kExpOpCode_NotEqual = 13,
    kExpOpCode_Less = 14,
    kExpOpCode_LessEqual = 15,
    kExpOpCode_Greater = 16,
    kExpOpCode_GreaterEqual = 17,
    kExpOpCode_Select = 18,
    kExpOpCode_Func1 = 19,
    kExpOpCode_Func2 = 20,
    kExpOpCode_Func3 = 21,
    kExpOpCode_Func4 = 22,
};

/// One query of a stimulus filter: which query runs on which input, and where its arguments are
/// in the filter's static data. Ordered and compared by input name.
struct QueryDesc
{
    unsigned int mQueryName;
    unsigned int mInputName;
    unsigned int mIndex;
    unsigned int mCount;
    unsigned int mDataOffset;

    QueryDesc(unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);

    QueryDesc();

    bool operator<(unsigned int rhs) const;

    bool operator<(const QueryDesc &) const;

    bool operator==(unsigned int rhs) const
    {
        return mInputName == rhs;
    }

    bool operator==(const QueryDesc &) const;

    bool operator!=(unsigned int rhs) const
    {
        return mInputName != rhs;
    }

    bool operator!=(const QueryDesc &) const;
};

/// Pipe group processor that resolves the tag references in every group's data after loading
/// (moved by fDeltaAddress when the data was relocated).
class Resolver : public EventSys::Pipe::Group::Processor
{
    unsigned int fDeltaAddress;

public:
    Resolver(unsigned int deltaAddress);

    virtual ~Resolver();

    void ProcessSymRefs(const EventSys::Pipe::Group *g);

    bool ProcessTagRefs(const EventSys::Pipe::Group *g);

    virtual bool StartGroup(const EventSys::Pipe::Group *g);
};

/// The filter on a state's stimuli: its queries, then the expression, then the static data the
/// queries read.
struct StimulusFilter
{
    unsigned int mNumQueries;
    unsigned int mNumInputs;
    unsigned int mExpressionSize;
    unsigned int mPad;

    const QueryDesc *GetQueries() const
    {
        return reinterpret_cast<const QueryDesc *>(this + 1);
    }

    QueryDesc *GetQueries();

    const Expression *GetExpression() const
    {
        return reinterpret_cast<const Expression *>(GetQueries() + mNumQueries);
    }

    Expression *GetExpression();

    const char *GetStaticData() const
    {
        return reinterpret_cast<const char *>(GetExpression()) + mExpressionSize;
    }

    char *GetStaticData();
};

/// A reference to tagged data of the same pipe group: loaded as the data tag (-1 for the group
/// itself) and replaced in place by the address it resolves to.
struct TagReference
{
    unsigned int fData;

    TagReference(const EventSys::Pipe::Group *context);

    TagReference(unsigned int);

    TagReference();
};

/// Binds a data tag to the function that resolves the references inside data of that tag; the
/// resolver table is sorted by tag.
struct TagResolverNode
{
    unsigned int fTag;
    void (*fFunc)(const EventSys::Pipe::Data *, const EventSys::Pipe::Group *);

    TagResolverNode(const TagResolverNode &trn);

    TagResolverNode(unsigned int tag, void (*func)(const EventSys::Pipe::Data *, const EventSys::Pipe::Group *));

    TagResolverNode();

    const TagResolverNode &operator=(const TagResolverNode &trn);

    bool operator<(const TagResolverNode &trn) const;
};

void AddDataTagResolver(unsigned int dataTag, void (*dtrFunc)(const EventSys::Pipe::Data *, const EventSys::Pipe::Group *));

void ResolveData(const EventSys::Pipe::Group *g, const EventSys::Pipe::Data *d);

void InitResolvers();

unsigned int ResolveTagReferences(const EventSys::Pipe::Group *g, unsigned int deltaAddress);

void Init();

void Shutdown();

// 0x8371DEB8
inline bool QueryDesc::operator<(unsigned int rhs) const
{
    return mInputName < rhs;
}

} // namespace Data
} // namespace EventSys

#endif // EVENTSYS_RUNTIME_COMMON_EVENTSYSDATA_H
