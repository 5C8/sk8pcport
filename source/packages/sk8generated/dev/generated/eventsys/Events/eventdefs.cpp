// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The generated EventSys event registry: the definitions of the game's event classes, looked
/// up by kind or by index. It is also the unit's bulk-build file (eventdefs.obj, whose code starts
/// with that of cEventChangeState.cpp and cEventTest.cpp): it compiles the event classes with it.
/// The assert in LookupEvent sits on its original line (35).

#include "cEventChangeState.cpp"
#include "cEventTest.cpp"

/// Number of event classes in the registry.
enum { kEventCount = 2 };

/// The event kinds as an implicit binary search tree: the children of entry i are entry 2i + 1
/// (smaller kinds) and entry 2i + 2 (greater kinds).
static const unsigned int gEventKeyOrderTable[kEventCount] = { cEventTest::kEventID, cEventChangeState::kEventID };

/// The event definitions, in the order of gEventKeyOrderTable.
static const EventSys::EventDef *gEventDefs[kEventCount] = { &cEventTest::EventDefinition, &cEventChangeState::EventDefinition };

namespace EventSys {
namespace Registry {

/**
  \brief Finds the definition of an event class.

  Descends gEventKeyOrderTable from its root, as a binary search tree.
  \param kind  The event's kind (EventSys::Hash32 of its class name); must not be 0.
  \return      The definition, or NULL when no event class has that kind.
*/
// 0x827A6E60
const EventSys::EventDef *LookupEvent(EventSys::Hash32 kind)
{
    XCORE_ASSERT_MSG(kind.Value != 0, "Invalid tag in resolving event");

    unsigned int index = 0;
    while (index < kEventCount && gEventKeyOrderTable[index] != kind.Value)
    {
        // smaller kinds go to the left child, greater ones to the right
        index = 2 * index + 1 + (gEventKeyOrderTable[index] < kind.Value ? 1 : 0);
    }

    return index < kEventCount ? gEventDefs[index] : NULL;
}

/**
  \brief Gets the definition of an event class by its place in the registry.
  \param index  Index of the event class, from 0 to EventCount() - 1.
  \return       The definition, or NULL when index is out of range.
*/
// 0x827A6C08
const EventSys::EventDef *LookupEventAt(unsigned int index)
{
    return index < kEventCount ? gEventDefs[index] : NULL;
}

/**
  \brief Gets the number of event classes in the registry.
  \return  The number of event classes.
*/
// 0x827A6C38
unsigned int EventCount()
{
    return kEventCount;
}

} // namespace Registry
} // namespace EventSys

// Compiler output of this unit that has no source line (PDB: compiler generated).
// The code without a source line of eventdefs.obj, the unit of
// packages/sk8generated/dev/generated/eventsys/Events/eventdefs.cpp (which holds the unit's source).
// Nothing to write here: the PDB attributes only compiler output to it, the scalar/vector deleting
// destructors of EventSys::Event (0x827A6840), cEventChangeState (0x827A6CB0) and cEventTest
// (0x827A6DE0).
