// (c) Electronic Arts. All Rights Reserved.
// PC port: Windows twin of the xbox2 file of the same name (the tree shipped with the Xenon
// configuration only). Function address comments are those of the Xbox 360 binary.

/// \file
/// Defines Win32 target-specific types and macros.

#ifndef RW_TARGTYPE_H
#define RW_TARGTYPE_H

// The values are those of the binary: char is signed (rwstring.cpp's upperchar sign-extends it),
// pointers are 4 bytes with 4-byte alignment (LinearResourceAllocator::GetResourceDescriptor
// returns (sizeof(LinearResourceAllocator), 4)), matrices are rows of 16-byte VMX vectors.
// rwBIENDIAN comes from rw/core/base/ostypes.h, which defines the byte orders before including
// this header; RWALIGN is the reference's (not in this tree's ostypes.h). Both are only used
// inside macro bodies here.

#define rwSIZEOF_CHAR 8

#define rwCHAR_IS_SIGNED 1

#define rwTARGET_ENDIAN rwLIENDIAN

#ifndef rwTARGET_WIN32
#define rwTARGET_WIN32 1
#endif

#define rwMATRIXALIGNMENT 16

#define RWGXBOX2_ALIGN16(_O) RWALIGN(_O, 16)

#if defined(_WIN64)
#define rwTARGET_POINTERSIZE 8
#else
#define rwTARGET_POINTERSIZE 4
#endif

#define rwTARGET_GLOBALPOINTERSIZE rwTARGET_POINTERSIZE

#define rwTARGET_POINTERALIGNMENT rwTARGET_POINTERSIZE

#endif /* !RW_TARGTYPE_H */
