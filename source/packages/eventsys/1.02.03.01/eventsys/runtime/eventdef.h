// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FieldDef and EventDef: the generated descriptions of event classes and their static data.

#ifndef EVENTSYS_RUNTIME_EVENTDEF_H
#define EVENTSYS_RUNTIME_EVENTDEF_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EventSys {

/// FieldDef::Properties flags.
enum FieldProperties { IS_EMBEDDED = 1, IS_TAGREFERENCE = 2 };

/// One field of an event's or a message's static data, as tools see it.
struct FieldDef
{
    unsigned int Type;              ///< Hash32 of "Type_" and the type name ("Type_int", "Type_float", ...).
    unsigned int Name;              ///< Hash32 of the member's name ("fPlayerID").
    unsigned short Properties;      ///< FieldProperties flags.
    unsigned short Size;            ///< Size of the field in bytes.

    bool IsEmbedded() const;

    bool IsTagReference() const { return (Properties & IS_TAGREFERENCE) != 0; }
};

/// EventDef::Properties flags.
enum EventProperties { IS_PERSISTENT = 1, IS_EXPORTED = 2, IS_TAGGED = 4 };

class Event;
struct DynamicData;
struct StaticData;
namespace Pipe { class Group; }

/// Describes an event class: the generated table (EventSys::Registry) has one per class.
struct EventDef
{
    typedef Event *(*Constructor)(const StaticData *, const DynamicData *);
    typedef void (*Resolver)(void *, const Pipe::Group *);
    unsigned int ID;                    ///< The event's kind: Hash32 of its class name.
    const char *Name;                   ///< Class name.
    unsigned int Properties;            ///< EventProperties flags.
    Constructor Construct;              ///< Queues the event from its data (NULL: not persistent).
    unsigned int StaticFieldsCount;     ///< Number of entries in StaticFields.
    const FieldDef *StaticFields;       ///< Fields of the event's static data, as tools see them.
    unsigned int StaticDataSize;        ///< Size of the event's static data.

    bool IsExported() const;
    bool IsPersistent() const;
    bool IsTagged() const { return (Properties & IS_TAGGED) != 0; }
};

} // namespace EventSys

#endif // EVENTSYS_RUNTIME_EVENTDEF_H
