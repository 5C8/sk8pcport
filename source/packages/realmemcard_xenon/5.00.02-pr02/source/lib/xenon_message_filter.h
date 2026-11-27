// (c) Electronic Arts. All Rights Reserved.

/// \file
/// RealmcIface::XenonMessageFilter: the Xbox 360 filter of the messages sent to the game.

#ifndef SOURCE_LIB_XENON_MESSAGE_FILTER_H
#define SOURCE_LIB_XENON_MESSAGE_FILTER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "realmemcard_core/messagefilter.h"

namespace RealmcIface {

/// Xbox 360 message filter: the core MessageFilter plus the platform rules for clear and TRC (system message)
/// messages; mWarningMsgShown remembers that a guidelines warning was already shown.
class XenonMessageFilter : public RealmcCore::MessageFilter
{
    bool mWarningMsgShown;

public:
    static void *operator new(unsigned int, void *);

    // 0x83A54888
    static void *operator new(unsigned int size)
    {
        return RealmcCore::AllocateMem("XenonMessageFilter", size);
    }

    static void operator delete(void *, void *);

    // 0x83A59ED0
    static void operator delete(void *ptr, unsigned int size)
    {
        RealmcCore::FreeMemSize(ptr, size);
    }

    static void *operator new[](unsigned int, void *);

    static void *operator new[](unsigned int);

    static void operator delete[](void *, void *);

    static void operator delete[](void *, unsigned int);

    XenonMessageFilter(RealmcCore::MemcardState *state);

    virtual ~XenonMessageFilter();

    virtual void ProcessMessage(const RealmcCore::MessageClear *m);

    virtual void ProcessMessage(const RealmcCore::MessageTrc *m);

    virtual void Reset();

protected:
    unsigned int FilterGuidelinesMessage(const RealmcCore::MessageTrc *m);
};

} // namespace RealmcIface

#endif // SOURCE_LIB_XENON_MESSAGE_FILTER_H
