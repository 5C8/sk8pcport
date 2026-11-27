// (c) Electronic Arts. All Rights Reserved.

/// \file
/// FESL stats impl header of PlasmaSDK (3.5.0.0\source\include\fesl\internal).
///
/// Recreated (files1): the PDB names it in the file lists of 1 module
/// (BB_runtime.PlasmaSDK_main.cpp.aNsoF0oIXrQH91dHT9TdDg.obj), but no function or line record of the binary
/// comes from it, so no code from it survives. Its declarations and includes are unknown (the PDB keeps no
/// type source lines). The ServerStatPeriodType enum below is a type the PDB has without a source line.

#ifndef PLASMASDK_INTERNAL_FESLSTATSIMPL_H
#define PLASMASDK_INTERNAL_FESLSTATSIMPL_H

#if defined _MSC_VER
    #pragma once
#endif

namespace Fesl {
namespace FeslStatsImpl {

/// Period of a server-side stat: indefinite, daily, weekly, biweekly, monthly, quarterly or yearly.
enum ServerStatPeriodType
{
    SERVER_PERIOD_INDEFINITE = 0,
    SERVER_PERIOD_DAILY = 1,
    SERVER_PERIOD_WEEKLY = 2,
    SERVER_PERIOD_BIWEEKLY = 3,
    SERVER_PERIOD_MONTHLY = 4,
    SERVER_PERIOD_QUARTERLY = 5,
    SERVER_PERIOD_YEARLY = 6,
    SERVER_PERIOD_COUNT = 7,
};

} // namespace FeslStatsImpl
} // namespace Fesl

#endif // PLASMASDK_INTERNAL_FESLSTATSIMPL_H
