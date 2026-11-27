// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The current simulation and render targets (Apt instances). APT_INLINE is empty in the library
/// build, so these are ordinary functions; Apt.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02 Apt.inl.

#ifndef APT_APT_INL
#define APT_APT_INL

#if defined _MSC_VER
    #pragma once
#endif

/**
  \brief The target the simulation thread is working on.
  \return gpCurrentTargetSim.
*/
// 0x839EBAC0
AptTarget *GetTargetSim()
{
    return gpCurrentTargetSim;
}

/**
  \brief The target the render thread is working on.
  \return gpCurrentTargetRender.
*/
// 0x839EBAD0
AptTarget *GetTargetRender()
{
    return gpCurrentTargetRender;
}

#endif // APT_APT_INL
