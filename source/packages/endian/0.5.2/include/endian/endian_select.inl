// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Endian header selection: includes EA_BIG_ENDIAN_INC or EA_LITTLE_ENDIAN_INC for the host's byte order.
///
/// Recreated (files1): the PDB names it in the file lists of 2 modules
/// (BB_runtime.rwbigfile.cpp.1NV0Cg8icJiU6e3WJ+1dJw==.obj,
/// BB_runtime.rwcodec.cpp.89RV0Z6evIXxygKi9Ft8uQ==.obj), but no function or line record of the binary comes
/// from it. Its body follows the newer version in the references: Extra AE
/// Stuff\Code\fifa\systems\extern\Endian\0.5.3-eac.01\include\Endian\endian_select.inl.

// No include guard: the file is used once per selection (after endian_preselect.inl and the
// EA_*_ENDIAN_INC definitions).

#if defined(EA_SYSTEM_BIG_ENDIAN)

    #if defined(EA_BIG_ENDIAN_INC)

        #include EA_BIG_ENDIAN_INC
        #define EA_ENDIAN_SELECTED

    #endif

#elif defined(EA_SYSTEM_LITTLE_ENDIAN)

    #if defined(EA_LITTLE_ENDIAN_INC)

        #include EA_LITTLE_ENDIAN_INC
        #define EA_ENDIAN_SELECTED

    #endif

#endif
