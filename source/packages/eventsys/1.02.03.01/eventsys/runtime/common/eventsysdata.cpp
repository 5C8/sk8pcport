// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lookups in the event sequencer data (tags, times, responses, states, systems) and the tag
/// resolvers that, after a pipe is loaded, replace the tag references stored in that data with
/// the addresses of the data they name.
///
/// Asserts report __LINE__: the #line directives in front of them give them the line numbers of
/// the shipped file.

#include "eventsysdata.h"

#include "EASTL/algorithm.h"
#include "EASTL/fixed_vector.h"
#include "EASTL/sort.h"
#include "eventsys/runtime/eventdef.h"
#include "eventsys/runtime/eventsys.h"

#include <new>

namespace EventSys {
namespace Registry {

// Defined in the generated event table (sk8generated eventsys/Events/eventdefs.cpp); no header
// declares it.
const EventDef *LookupEvent(Hash32 kind);

} // namespace Registry
} // namespace EventSys

/// Pipe tags of the data handled here.
enum
{
    kEngineTag = 'eE  ',                ///< An EventSeqEngine.
    kSystemTag = 'eS  ',                ///< An EventSeqSystem.
    kStateTag = 'eT  ',                 ///< An EventSeqState.
    kActionTag = 'eA  ',                ///< An EventSeqAction.
    kStimulusFilterTag = 'sf  ',        ///< A StimulusFilter.
    kEventListTag = 'el  ',             ///< An EventList.
    kSectionSizesTag = 'Sect'           ///< The section sizes of a serialized pipe (32 words).
};

/// A tag reference holding this value names the group that contains it.
enum
{
    kContextReference = -1
};

static bool gResolversSorted;   ///< The resolver table is sorted by tag (no more resolvers may be added).
static bool gHaveInitialized;   ///< InitResolvers has filled the resolver table.
static bool gResolving;         ///< A Resolver is resolving a group (resolution does not nest).
static unsigned int gDeltaAddress;  ///< Relocation of the group being resolved (0: resolve tags by lookup).

namespace EventSys {
namespace Data {

/// The resolver for each data tag, sorted by tag once InitResolvers has filled it.
static eastl::fixed_vector<TagResolverNode,16,false,eastl::allocator> gDataResolverMap;

/**
  \brief Finds a tag in the action's tag list.
  \param tag  Tag to look for.
  \return     Its index in the (sorted) tag list, or -1 if the action has no such tag.
*/
// 0x83729AC8
unsigned int EventSeqAction::GetTagIndex(unsigned int tag) const
{
    const unsigned int *tags = GetTagList();
    const unsigned int *tagsEnd = tags + mNumTags;
    const unsigned int *found = eastl::lower_bound(tags, tagsEnd, tag);

    if (found < tagsEnd && *found == tag)
        return found - tags;
    return (unsigned int)-1;
}

/**
  \brief Finds the first timed event list at or after a time.
  \param t  Time into the action, in seconds.
  \return   Index of the first entry of the (sorted) time list that is not less than \a t, or -1
            if every entry is.
*/
// 0x83729B48
unsigned int EventSeqAction::GetTimeIndex(float t) const
{
    const float *times = GetTimeList();
    const float *timesEnd = times + mNumTimes;
    const float *found = eastl::lower_bound(times, timesEnd, t);

    if (found < timesEnd)
        return found - times;
    return (unsigned int)-1;
}

/**
  \brief Finds the state's response to a stimulus.
  \param stimulus  Stimulus name (Hash32 value).
  \return          The response, or NULL if the state does not respond to \a stimulus.
*/
// 0x83729BC8
const EventSeqResponse *EventSeqState::FindResponse(unsigned int stimulus) const
{
    const unsigned int *stimuli = GetStimuli();
    const unsigned int *stimuliEnd = stimuli + mNumStimuli;
    const unsigned int *found = eastl::lower_bound(stimuli, stimuliEnd, stimulus);

    if (found < stimuliEnd && *found == stimulus)
        return &GetResponses()[found - stimuli];
    return NULL;
}

/**
  \brief Finds a state of the system.
  \param state  State name (Hash32 value).
  \return       The state, or NULL if the system has no such state.
*/
// 0x83729C68
const EventSeqState *EventSeqSystem::FindState(unsigned int state) const
{
    const unsigned int *stateIDs = GetStateIDs();
    const unsigned int *stateIDsEnd = stateIDs + mNumStates;
    const unsigned int *found = eastl::lower_bound(stateIDs, stateIDsEnd, state);

    if (found < stateIDsEnd && *found == state)
        return GetStates()[found - stateIDs];
    return NULL;
}

/**
  \brief Finds a system of the engine.
  \param ident  System name (Hash32 value).
  \return       Its index in the engine's (sorted) system list, or -1 if the engine has no such
                system.
*/
// 0x83729D00
const unsigned int EventSeqEngine::FindSystemIndex(unsigned int ident) const
{
    const unsigned int *systemIDs = GetSystemIDs();
    const unsigned int *systemIDsEnd = systemIDs + mNumSystems;
    const unsigned int *found = eastl::lower_bound(systemIDs, systemIDsEnd, ident);

    if (found < systemIDsEnd && *found == ident)
        return found - systemIDs;
    return (unsigned int)-1;
}

// 0x8371F9A8
TagResolverNode::TagResolverNode(unsigned int tag, void (*func)(const EventSys::Pipe::Data *, const EventSys::Pipe::Group *))
    : fTag(tag),
      fFunc(func)
{
}

// 0x8371F9B8
TagResolverNode::TagResolverNode(const TagResolverNode &trn)
    : fTag(trn.fTag),
      fFunc(trn.fFunc)
{
}

// 0x8371F9D0
const TagResolverNode &TagResolverNode::operator=(const TagResolverNode &trn)
{
    fTag = trn.fTag;
    fFunc = trn.fFunc;
    return *this;
}

/// Orders the resolver table by tag.
// 0x8371F9E8
bool TagResolverNode::operator<(const TagResolverNode &trn) const
{
    return fTag < trn.fTag;
}

/**
  \brief Empties the resolver table; the next ResolveTagReferences fills it again.
*/
// 0x83727728
static void ClearResolvers()
{
    gDataResolverMap.clear();
    gHaveInitialized = false;
    gResolversSorted = false;
}

// The resolvers below get data of their tag and the group that holds it. Each tag reference in
// the data is resolved in place: placement new runs TagReference's constructor over the stored
// tag, which replaces it with the address of the data it names.

/**
  \brief Resolves an engine: its name and its system pointers.
  \param d        The engine's data item.
  \param context  The group that holds it.
*/
// 0x83729D88
static void EventSeqEngineResolver(const EventSys::Pipe::Data *d, const EventSys::Pipe::Group *context)
{
    const EventSeqEngine *engine = static_cast<const EventSeqEngine *>(d->GetDataConst());

    new (const_cast<const char **>(&engine->mName)) TagReference(context);

    const EventSeqSystem *const *systems = engine->GetSystems();
    for (unsigned int i = 0; i < engine->mNumSystems; ++i)
        new (const_cast<const EventSeqSystem **>(&systems[i])) TagReference(context);
}

/**
  \brief Resolves a system: its state pointers.
  \param d        The system's data item.
  \param context  The group that holds it.
*/
// 0x83729E18
static void EventSeqSystemResolver(const EventSys::Pipe::Data *d, const EventSys::Pipe::Group *context)
{
    const EventSeqSystem *system = static_cast<const EventSeqSystem *>(d->GetDataConst());

    const EventSeqState *const *states = system->GetStates();
    for (unsigned int i = 0; i < system->mNumStates; ++i)
        new (const_cast<const EventSeqState **>(&states[i])) TagReference(context);
}

/**
  \brief Resolves a state: its stimulus filter, its action and the action of each response.
  \param d        The state's data item.
  \param context  The group that holds it.
*/
// 0x83729E98
static void EventSeqStateResolver(const EventSys::Pipe::Data *d, const EventSys::Pipe::Group *context)
{
    const EventSeqState *state = static_cast<const EventSeqState *>(d->GetDataConst());

    new (const_cast<const StimulusFilter **>(&state->mFilter)) TagReference(context);
    new (const_cast<const EventSeqAction **>(&state->mActionSeq)) TagReference(context);

    const EventSeqResponse *responses = state->GetResponses();
    for (unsigned int i = 0; i < state->mNumStimuli; ++i)
        new (const_cast<const EventSeqAction **>(&responses[i].mActionSeq)) TagReference(context);
}

/**
  \brief Resolves an action: its event list pointers (one per tag, then one per time).
  \param d        The action's data item.
  \param context  The group that holds it.
*/
// 0x83729F40
static void EventSeqActionResolver(const EventSys::Pipe::Data *d, const EventSys::Pipe::Group *context)
{
    const EventSeqAction *action = static_cast<const EventSeqAction *>(d->GetDataConst());

    const EventList *const *eventLists = action->GetEventListArray();
    for (unsigned int i = 0; i < action->mNumTimes + action->mNumTags; ++i)
        new (const_cast<const EventList **>(&eventLists[i])) TagReference(context);
}

/**
  \brief Resolves an event list: the static data fields that the event definitions mark as tag
         references, in the events of tagged classes.
  \param d        The event list's data item.
  \param context  The group that holds it.
*/
// 0x83729FC8
static void EventListResolver(const EventSys::Pipe::Data *d, const EventSys::Pipe::Group *context)
{
    const EventList *list = static_cast<const EventList *>(d->GetDataConst());
    const EventData *eventData = list->Event();

    for (unsigned int remaining = list->fNumEvents; remaining != 0; --remaining, eventData = eventData->NextEvent())
    {
        const EventDef *def = Registry::LookupEvent(Hash32(eventData->fEventID));
#line 156
        XCORE_ASSERT_MSG(def != NULL, "EventListResolver: Received event (%d) with no definition", eventData->fEventID);
        if (def == NULL || !def->IsTagged())
            continue;
#line 159
        XCORE_ASSERT_MSG(def->StaticFields != NULL, "EventListResolver: Received tagged event (%s) with no static fields", def->Name);

        // The fields follow the StaticData header (the event ID) in field-list order.
        char *field = const_cast<char *>(eventData->StaticData()) + sizeof(EventSys::StaticData);
        for (unsigned int fieldIndex = 0; fieldIndex < def->StaticFieldsCount; ++fieldIndex)
        {
            if (def->StaticFields[fieldIndex].IsTagReference())
                new (field) TagReference(context);
            field += def->StaticFields[fieldIndex].Size;
        }
    }
}

/**
  \brief Resolver of stimulus filters, which hold no tag references.
  \param d        The filter's data item.
  \param context  The group that holds it.
*/
// 0x8371FA00
static void StimulusFilterResolver(const EventSys::Pipe::Data *d, const EventSys::Pipe::Group *context)
{
    // The shipped code fetches the filter and does nothing with it (only a dead read of the
    // data's embedded flag is left in the binary).
    const StimulusFilter *filter = static_cast<const StimulusFilter *>(d->GetDataConst());
    (void)filter;
}

/**
  \brief Registers the resolver of a data tag. Only allowed before the table is sorted
         (InitResolvers).
  \param dataTag  Data type (tag with the index characters as spaces).
  \param dtrFunc  Resolver called for each data item of that type.
*/
// 0x8372F5B8
void AddDataTagResolver(unsigned int dataTag, void (*dtrFunc)(const EventSys::Pipe::Data *, const EventSys::Pipe::Group *))
{
#line 203
    XCORE_ASSERT(!gResolversSorted);
    gDataResolverMap.push_back(TagResolverNode(dataTag, dtrFunc));
}

/**
  \brief Calls the resolver registered for a data item's type, if there is one.
  \param g  The group that holds the item.
  \param d  The data item.
*/
// 0x8372A110
void ResolveData(const EventSys::Pipe::Group *g, const EventSys::Pipe::Data *d)
{
#line 210
    XCORE_ASSERT(gResolversSorted);
    const unsigned int type = d->Type();

    TagResolverNode *node = eastl::lower_bound(gDataResolverMap.begin(), gDataResolverMap.end(), TagResolverNode(type, NULL));
    if (node != gDataResolverMap.end() && node->fTag == type)
        node->fFunc(d, g);
}

/**
  \brief Constructs a resolver that relocates by \a deltaAddress (0: resolves tags by lookup).
*/
// 0x8371FA10
Resolver::Resolver(unsigned int deltaAddress)
    : fDeltaAddress(deltaAddress)
{
}

// 0x8371FA40
Resolver::~Resolver()
{
}

/// Symbol references are not used: nothing to do.
// 0x8371FA50
void Resolver::ProcessSymRefs(const EventSys::Pipe::Group *g)
{
}

/**
  \brief Resolves the tag references of every data item of a group.
  \param g  The group.
  \return   true.
*/
// 0x8372A208
bool Resolver::ProcessTagRefs(const EventSys::Pipe::Group *g)
{
#line 243
    XCORE_ASSERT(!gResolving);
    gDeltaAddress = fDeltaAddress;
    gResolving = true;

    const EventSys::Pipe::Data *dataEnd = g->DataEnd();
    for (const EventSys::Pipe::Data *d = g->DataBegin(); d != dataEnd; ++d)
        ResolveData(g, d);

    gResolving = false;
    return true;
}

/**
  \brief Resolves the data of each group the walk enters; the walk then skips the data items
         themselves.
  \param g  The group.
  \return   true.
*/
// 0x8372A2E8
bool Resolver::StartGroup(const EventSys::Pipe::Group *g)
{
    ProcessTagRefs(g);
    SkipData();
    return true;
}

/**
  \brief Fills the resolver table with the sequencer data resolvers and sorts it (once).
*/
// 0x837306A0
void InitResolvers()
{
    if (!gHaveInitialized)
    {
        gDataResolverMap.reserve(16);
        AddDataTagResolver(kEngineTag, EventSeqEngineResolver);
        AddDataTagResolver(kSystemTag, EventSeqSystemResolver);
        AddDataTagResolver(kStateTag, EventSeqStateResolver);
        AddDataTagResolver(kActionTag, EventSeqActionResolver);
        AddDataTagResolver(kStimulusFilterTag, StimulusFilterResolver);
        AddDataTagResolver(kEventListTag, EventListResolver);
        eastl::quick_sort(gDataResolverMap.begin(), gDataResolverMap.end());
        gHaveInitialized = true;
        gResolversSorted = true;
    }
}

/**
  \brief Resolves the tag references of every group of a loaded pipe.
  \param g             The pipe's root group.
  \param deltaAddress  Relocation of the pipe (0: resolve tags by lookup).
  \return              Size of the pipe's last section (entry 31 of its 'Sect' data), or 0 if
                       the pipe has no section sizes.
*/
// 0x83730788
unsigned int ResolveTagReferences(const EventSys::Pipe::Group *g, unsigned int deltaAddress)
{
    if (!gHaveInitialized)
        InitResolvers();

    Resolver resolver(deltaAddress);
    g->ProcessBreadthFirst(resolver);

    const EventSys::Pipe::Data *sectSizes = g->DataLocateTag(kSectionSizesTag);
    if (sectSizes == g->DataEnd())
        return 0;

#line 301
    XCORE_ASSERT(sectSizes->DataSize() == (32 * sizeof(uint32_t)));
    return static_cast<const uint32_t *>(sectSizes->GetDataConst())[31];
}

/**
  \brief Resolves the tag stored in this reference (placement-constructed over it): adds the
         relocation when one is set, else replaces the tag with the address of the data it
         names in \a context (NULL if there is none), or with \a context itself for
         kContextReference. A zero tag stays zero.
  \param context  The group that holds the reference.
*/
// 0x83727750
TagReference::TagReference(const EventSys::Pipe::Group *context)
{
    if (fData == 0)
        return;

    if (gDeltaAddress != 0)
    {
        fData += gDeltaAddress;
    }
    else if (fData == kContextReference)
    {
        fData = reinterpret_cast<unsigned int>(context);
    }
    else
    {
        const EventSys::Pipe::Data *target = context->DataLocateTag(fData);
        if (target == context->DataEnd())
            fData = 0;
        else
            fData = reinterpret_cast<unsigned int>(target->GetDataConst());
    }
}

/// Sets up the data resolvers.
// 0x83730898
void Init()
{
    InitResolvers();
}

/// Empties the resolver table.
// 0x83727828
void Shutdown()
{
    ClearResolvers();
}

} // namespace Data
} // namespace EventSys
