// (c) Electronic Arts. All Rights Reserved.

/// \file
/// The file loader singleton's header (its users reach xcore::FileLoader through
/// SingletonHolder<xcore::FileLoader, DynamicMemorySingletonTypeTraits<xcore::FileLoader> >). The
/// debug information keeps only the Vsnprintf8 declaration of it.

#ifndef SCAFFOLD_SINGLETONS_THEFILELOADER_H
#define SCAFFOLD_SINGLETONS_THEFILELOADER_H

#if defined _MSC_VER
    #pragma once
#endif

/// The vsnprintf EASTL's string formatting calls (EASTL/string.h declares it too); defined in
/// scaffold/core/string/string.cpp.
int Vsnprintf8(char *pDestination, unsigned int n, const char *pFormat, char *arguments);

#endif // SCAFFOLD_SINGLETONS_THEFILELOADER_H
