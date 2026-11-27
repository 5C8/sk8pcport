// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 benchmark: running totals of the size and time of completed asset downloads.
/// The library (mac3.lib) shipped without debug info: this header was rebuilt from the binary (layout, member names
/// and the file name are reconstructions).

#ifndef MASSIVEBENCHMARK_H
#define MASSIVEBENCHMARK_H

#if defined _MSC_VER
    #pragma once
#endif

#include "MassiveBaseObject.h"

namespace MassiveAdClient3 {

/// Download statistics of the ad client (32 bytes): CMassiveAsset::HandleResponse adds each downloaded asset's data
/// length and download time through CMassiveClientCore::AddBenchmarkData; ExitZone resets them. The destructor is the
/// implicit one (0x834A5338 only branches to ~CMassiveBaseObject, without the vtable store a declared one makes).
class CMassiveBenchmark : public CMassiveBaseObject
{
public:
    CMassiveBenchmark();

    void AddData(unsigned int uSize, unsigned int uTime);

    void Reset();

private:
    // CMassiveZoneManager::Tick sends the totals with its zone requests (access reconstructed).
    friend class CMassiveZoneManager;

    unsigned int m_uTotalSize;
    unsigned int m_uTotalTime;
    unsigned int m_uCount;
};

} // namespace MassiveAdClient3

#endif // MASSIVEBENCHMARK_H
