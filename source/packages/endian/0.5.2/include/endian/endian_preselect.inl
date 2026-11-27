// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Endian header preselection: clears the selection state and the include file names before endian_select.inl
/// picks a header.
///
/// Recreated (files1): the PDB names it in the file lists of 2 modules
/// (BB_runtime.rwbigfile.cpp.1NV0Cg8icJiU6e3WJ+1dJw==.obj,
/// BB_runtime.rwcodec.cpp.89RV0Z6evIXxygKi9Ft8uQ==.obj), but no function or line record of the binary comes
/// from it. Its body follows the newer version in the references: Extra AE
/// Stuff\Code\fifa\systems\extern\Endian\0.5.3-eac.01\include\Endian\endian_preselect.inl.

// No include guard: the file is used once per selection (endian.h defines EA_BIG_ENDIAN_INC and
// EA_LITTLE_ENDIAN_INC between this file and endian_select.inl).

#undef EA_ENDIAN_SELECTED

// Reset the include file definitions for this use.
#undef EA_BIG_ENDIAN_INC
#undef EA_LITTLE_ENDIAN_INC
