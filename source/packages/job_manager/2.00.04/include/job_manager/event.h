// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Event: an action run when a job begins or ends (a write to memory or a callback).
///
/// The library shipped without debug info, so this header was rebuilt from the PDB type and the
/// binary. The class was in entry_point.h in the generated tree; the PDB file lists name this header.
/// The members are out of line in event.cpp.

#ifndef JOB_MANAGER_EVENT_H
#define JOB_MANAGER_EVENT_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Jobs {

/// An action run when a job begins or ends: a write to a memory location or a callback.
class Event
{
    typedef void Callback(void *);
public:
    enum When
    {
        EVENT_WHEN_JOB_BEGIN = 0,
        EVENT_WHEN_JOB_END = 1,
        EVENT_WHEN_NUM = 2,
    };

    enum Type
    {
        EVENT_TYPE_NONE = 0,
        EVENT_TYPE_WRITE = 1,
        EVENT_TYPE_CALLBACK = 2,
    };

private:
    Event::Type mType;
    union                               // by mType: the write (EVENT_TYPE_WRITE) or the callback
    {
        struct
        {
            unsigned int mWriteValue;
            unsigned int *mWriteLocation;
        };
        struct
        {
            void (*mCallback)(void *);
            void *mContext;
        };
    };
    unsigned int *mDecrementerLocation;

public:
    Event(Event::Type, Callback &, void *, unsigned int *);

    Event(Event::Type, unsigned int, unsigned int *, unsigned int *);

    Event();

    void Run();
};

} // namespace Jobs
} // namespace EA

#endif // JOB_MANAGER_EVENT_H
