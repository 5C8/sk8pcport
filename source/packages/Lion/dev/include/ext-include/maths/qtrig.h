// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Lion quick trigonometry: qcosf, qsinf, qsqrtf (the C implementation is c/qtrig_c.inl).
/// The Lion library shipped without debug information: this header was rebuilt from the binary.

// the former global PDB type header first, outside the guard: its cMatrix (c/matrix_c.inl) includes this header and
// needs the functions defined, and the functions need its cVector (see c/qtrig_c.inl).
#include "ext-include/maths/vector.h"  // cVector

#ifndef EXT_INCLUDE_MATHS_QTRIG_H
#define EXT_INCLUDE_MATHS_QTRIG_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ext-include/maths/c/qtrig_c.inl"

#endif // EXT_INCLUDE_MATHS_QTRIG_H
