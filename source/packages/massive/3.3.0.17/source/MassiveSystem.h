// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 system singleton: the client GUID, clocks, hardware address and debug output of the platform.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVESYSTEM_H
#define MASSIVESYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

namespace MassiveAdClient3 {

/// Platform services singleton (4 bytes: the client GUID string); the Xbox 360 implementation is
/// MassivePlatformX360.cpp.
class CMassiveSystem
{
public:
    CMassiveSystem();

    ~CMassiveSystem();

    static CMassiveSystem *Initialize();

    static CMassiveSystem *Instance();

    static int Shutdown();

    void ClearMassiveGuid();

    void CreateMassiveGuid();

    void SetGuid(char *szGuid);

    // 0x834A5020
    char *GetGuid()
    {
        return m_szGuid;
    }

    unsigned __int64 GetSystemTime();

    void GetServerTimeFormatted(unsigned __int64 uTime, char *szBuffer, unsigned int uBufferSize);

    void GetHardwareAddress(char **pszAddress);

    void OutputDebugWindow(char *szText);

    static void *operator new[](unsigned int size);

    static void operator delete[](void *pMemory);

    static void *operator new(unsigned int size);

    static void operator delete(void *pMemory);

private:
    char *m_szGuid;

    static CMassiveSystem *m_pInstance;
};

} // namespace MassiveAdClient3

#endif // MASSIVESYSTEM_H
