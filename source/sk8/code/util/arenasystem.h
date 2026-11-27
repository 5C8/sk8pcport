// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ArenaSystem: the singleton that opens the RenderWare arena system and registers the arena types.

#ifndef UTIL_ARENASYSTEM_H
#define UTIL_ARENASYSTEM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "util/asserthandler.h"
/// Singleton that sets up the RenderWare arena system: Init allocates a 16 KB buffer (memory category System, name "ArenaBuffer"),
/// opens the arenas on it with the default arena map (rw::core::arena::rwArenaOpen) and registers the fixup callbacks of the
/// procedural triangle KD tree and clustered mesh arena types plus the arena read callbacks of the collision volumes, the render
/// engine, the mesh helper and pegasus. Purge (and the destructor) close the arenas and free the buffer.
class ArenaSystem
{
    char *m_pArenaBuffer;
    static ArenaSystem *m_pInstance;

public:
    static void InitInstance();

    static void PurgeInstance();

private:
    ArenaSystem();

    ~ArenaSystem();

    void Init();

    void Purge();

    void RegisterArenaTypes();
};

#endif // UTIL_ARENASYSTEM_H
