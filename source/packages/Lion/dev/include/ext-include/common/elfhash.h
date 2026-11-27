// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ELFHASH: the case-insensitive ELF string hash Lion uses for its key tables and token names.
/// The Lion library shipped without debug information: this header was rebuilt from the binary (the
/// header name is a reconstruction; ElfHash.cpp is the source the function's object file names).

#ifndef EXT_INCLUDE_COMMON_ELFHASH_H
#define EXT_INCLUDE_COMMON_ELFHASH_H

#if defined _MSC_VER
    #pragma once
#endif

/// The ELF hash (as in the System V object file format), with 'A'..'Z' folded to lower case.
namespace ELFHASH
{
    unsigned int BuildHash(const char *apString, char aTerminator);
}

#endif // EXT_INCLUDE_COMMON_ELFHASH_H
