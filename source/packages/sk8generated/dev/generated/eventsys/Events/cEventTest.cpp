// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cEventTest: the generated EventSys test event, which only prints. The prints sit on their
/// original lines (21 and 30).

#include "ceventtest.h"

// kQueue and kEventID are initialized in the class; these definitions give them their symbols.
const int cEventTest::kQueue;
const unsigned int cEventTest::kEventID;
const EventSys::EventDef cEventTest::EventDefinition = { kEventID, "cEventTest", 0, NULL, 0, NULL, 0 };

/**
  \brief Creates the event (with the text and number it prints when it runs) and says so.
*/
// 0x827A6A10
cEventTest::cEventTest(const char *pTestEventText, float pTestEventFloat)
    : EventSys::Event(sizeof(cEventTest)), fTestEventText(pTestEventText), fTestEventFloat(pTestEventFloat)
{
    XCORE_SPAM("We have created the Test Event\n");
}

/**
  \brief Runs the event (the event queue destroys it when its turn comes): prints its fields.
*/
// 0x827A6AA8
cEventTest::~cEventTest()
{
    XCORE_SPAM("Test Event is being handled: %s, %f\n", fTestEventText, fTestEventFloat);
}

/**
  \brief Prints the event and its fields to the EventSys debug output.
  \return  The end of the event in its queue's buffer (fEventSize bytes on).
*/
// 0x827A6B40
const void *cEventTest::Print() const
{
    EventSys::Debug::Print<const char *>("cEventTest(");
    EventSys::Debug::Print<const char *>(" fTestEventText=");
    EventSys::Debug::Print(fTestEventText);
    EventSys::Debug::Print<const char *>(",");
    EventSys::Debug::Print<const char *>(" fTestEventFloat=");
    EventSys::Debug::Print(fTestEventFloat);
    EventSys::Debug::Print<const char *>(")\n");
    return reinterpret_cast<const char *>(this) + GetSize();
}

// 0x827A6BF8
const char *cEventTest::GetEventName() const
{
    return "cEventTest";
}
