// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The job manager's version.
///
/// The library shipped without debug info and has no version data or functions, so nothing of this
/// header reaches the binary: it is named by the Skate 1 PDB file lists (included next to wait_on.h);
/// the macros follow the EA package convention (EAThread, PPMalloc version.h) with the numbers of the
/// package directory, 2.00.04 (unverified).

#ifndef JOB_MANAGER_VERSION_H
#define JOB_MANAGER_VERSION_H

#if defined _MSC_VER
    #pragma once
#endif

#define JOB_MANAGER_VERSION_MAJOR 2
#define JOB_MANAGER_VERSION_MINOR 0
#define JOB_MANAGER_VERSION_PATCH 4

#endif // JOB_MANAGER_VERSION_H
