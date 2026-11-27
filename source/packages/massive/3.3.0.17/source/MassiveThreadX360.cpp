// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 thread, Xbox 360 implementation over CreateThread.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveThread.h"
#include "MassivePlatform.h"
#include "Log.h"

namespace MassiveAdClient3 {

/**
 \brief Creates the thread object; no platform thread exists until Create.
*/
// 0x834B2D80
CMassiveThread::CMassiveThread() : CMassiveBaseObject("MassiveThread")
{
    m_hThread = NULL;
}

/**
 \brief Closes the thread handle (the thread itself is not stopped).
*/
// 0x834B2DD0
CMassiveThread::~CMassiveThread()
{
    CloseHandle(m_hThread);
}

/**
 \brief Starts the platform thread.
 \param pThreadFunc  Entry function.
 \param pParam       Its argument.
 \return             1 if the thread was started, 0 if it could not be created or this object already has one.
*/
// 0x834B2E18
int CMassiveThread::Create(int (*pThreadFunc)(void *), void *pParam)
{
    if (!m_hThread)
    {
        DWORD threadId = 0;
        m_hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)pThreadFunc, pParam, 0, &threadId);
        if (!m_hThread)
        {
            CLog::Log(LOG_LEVEL_ERROR, m_szModuleName, "Could not create platform level thread");
            return 0;
        }

        ResumeThread(m_hThread);
        CLog::Log(LOG_LEVEL_DEBUG, m_szModuleName, "Successfully created and started platform level thread");
        return 1;
    }

    CLog::Log(LOG_LEVEL_ERROR, m_szModuleName,
              "Thread object already has a platform level handle, not creating platform level thread");
    return 0;
}

} // namespace MassiveAdClient3
