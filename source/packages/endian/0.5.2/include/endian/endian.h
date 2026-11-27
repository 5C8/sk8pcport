// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Endian library entry header: includes the endian conversion header for the host's byte order.
///
/// Recreated (files1): the PDB names it in the file lists of 2 modules
/// (BB_runtime.rwbigfile.cpp.1NV0Cg8icJiU6e3WJ+1dJw==.obj,
/// BB_runtime.rwcodec.cpp.89RV0Z6evIXxygKi9Ft8uQ==.obj, which also list endian_preselect.inl,
/// endian_select.inl and big/endian.h), but no function or line record of the binary comes from it. Its
/// body follows the newer version in the references: Extra AE
/// Stuff\Code\fifa\systems\extern\Endian\0.5.3-eac.01\include\Endian\endian.h.

#ifndef ENDIAN_ENDIAN_H
#define ENDIAN_ENDIAN_H

#if defined _MSC_VER
    #pragma once
#endif

#ifndef INCLUDED_eabase_H
    #include "eabase/eabase.h"
#endif

// Endian header selection (Endian 0.5.3 form): endian_select.inl includes the header named for the
// host's byte order, big/endian.h on the Xbox 360.
#include "endian_preselect.inl"
#define EA_BIG_ENDIAN_INC "big/endian.h"
#define EA_LITTLE_ENDIAN_INC "little/endian.h"
#include "endian_select.inl"

#endif // ENDIAN_ENDIAN_H
