// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 thread: a platform thread running one entry function.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVETHREAD_H
#define MASSIVETHREAD_H

#if defined _MSC_VER
    #pragma once
#endif

#include <xtl.h>

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Platform thread wrapper (24 bytes: the base object and the thread handle); the Xbox 360 implementation is
/// MassiveThreadX360.cpp. The handle is closed when the object is destroyed.
class CMassiveThread : public CMassiveBaseObject
{
public:
    CMassiveThread();

    virtual ~CMassiveThread();

    int Create(int (*pThreadFunc)(void *), void *pParam);

private:
    HANDLE m_hThread;
};

} // namespace MassiveAdClient3

#endif // MASSIVETHREAD_H
