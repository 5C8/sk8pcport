// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomPluginManager: the list of registered Lion geometry shape plugins.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Geom type: the class
/// and member function names come from the mangled names, the layout from the code (AppInit,
/// PluginRegister; 12 bytes to the next singleton in the map); the header and data member names are
/// reconstructions (UNPROVEN).

#ifndef LIONGEOMPLUGINMANAGER_H
#define LIONGEOMPLUGINMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionGeomPlugin;

/// Singleton list of the geometry plugins (cube, cylinder, quad, sphere), found by name.
class cLionGeomPluginManager
{
    static cLionGeomPluginManager mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Handed to each plugin's AppInit.
    unsigned int mPluginCount;
    cLionGeomPlugin *mpPlugins;                     ///< Linked through cLionGeomPlugin::mpNext.

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    void PluginRegister(cLionGeomPlugin *);

    void PluginUnRegister(cLionGeomPlugin *);

    cLionGeomPlugin *GetpPlugin(const char *);

    cLionGeomPlugin *GetpPluginFirst();

    cLionGeomPlugin *GetpPluginNext(const cLionGeomPlugin *);

    // 0x831CA560 (emitted in LionChunkManager.obj)
    static cLionGeomPluginManager *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONGEOMPLUGINMANAGER_H
