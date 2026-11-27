// (c) Electronic Arts. All Rights Reserved.
/// \file
/// MassiveAdClient3 benchmark: running totals of the size and time of completed asset downloads.
/// The library (mac3.lib) shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions).

#include "MassiveBenchmark.h"
#include "MassivePlatform.h"

namespace MassiveAdClient3 {

/**
 \brief Adds one completed download to the totals.
 \param uSize  Data length of the download in bytes.
 \param uTime  Download time.
*/
// 0x834B0E68
void CMassiveBenchmark::AddData(unsigned int uSize, unsigned int uTime)
{
    m_uTotalSize += uSize;
    m_uTotalTime += uTime;
    m_uCount++;
}

/**
 \brief Clears the totals.
*/
// 0x834B0E90
void CMassiveBenchmark::Reset()
{
    m_uCount = 0;
    m_uTotalTime = 0;
    m_uTotalSize = 0;
}

/**
 \brief Creates the benchmark with empty totals.
*/
// 0x834B0EA8
CMassiveBenchmark::CMassiveBenchmark()
    : CMassiveBaseObject("CMassiveBenchMark")
{
    Reset();
}

} // namespace MassiveAdClient3
