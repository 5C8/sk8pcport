// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 critical section: a named platform lock that traces every enter and exit to the client log.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVECRITICALSECTION_H
#define MASSIVECRITICALSECTION_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Named lock (52 bytes: the base object, the platform CRITICAL_SECTION, a copy of the name); the Xbox 360
/// implementation is MassiveCriticalSectionX360.cpp. The caller names passed to Enter/TryEnter/Exit only go to the log.
class CMassiveCriticalSection : public CMassiveBaseObject
{
public:
    CMassiveCriticalSection(const char *szName);

    virtual ~CMassiveCriticalSection();

    void Enter(const char *szCaller);

    int TryEnter(const char *szCaller);

    void Exit(const char *szCaller);

private:
    CRITICAL_SECTION m_CriticalSection;
    char *m_szName;
};

} // namespace MassiveAdClient3

#endif // MASSIVECRITICALSECTION_H
