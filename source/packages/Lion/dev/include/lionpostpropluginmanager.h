// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProPluginManager: the list of registered Lion post-processing plugins.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the class
/// and member function names come from the mangled names, the layout from the code (AppInit,
/// PluginRegister; 12 bytes to the next singleton in the map); the header and data member names are
/// reconstructions (UNPROVEN).

#ifndef LIONPOSTPROPLUGINMANAGER_H
#define LIONPOSTPROPLUGINMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

namespace EA {
namespace Allocator {

class ITaggedAllocator;

} // namespace Allocator
} // namespace EA

class cLionPostProPlugin;

/// Singleton list of the post-processing plugins, found by name; each plugin's mID is its index.
class cLionPostProPluginManager
{
    static cLionPostProPluginManager mSingleton;

public:
    EA::Allocator::ITaggedAllocator *mpAllocator;   ///< Handed to each plugin's AppInit.
    unsigned int mPluginCount;
    cLionPostProPlugin *mpPlugins;                  ///< Linked through cLionPostProPlugin::mpNext.

    void AppInit(EA::Allocator::ITaggedAllocator *);

    void AppDeInit();

    cLionPostProPlugin *GetpPlugin(const char *);

    cLionPostProPlugin *GetpPluginFirst();

    cLionPostProPlugin *GetpPluginNext(const cLionPostProPlugin *);

    void PluginRegister(cLionPostProPlugin *);

    void PluginUnRegister(cLionPostProPlugin *);

private:
    void IDsAssign();

public:
    // 0x831CA590 (emitted in LionChunkManager.obj)
    static cLionPostProPluginManager *GetMe()
    {
        return &mSingleton;
    }
};

#endif // LIONPOSTPROPLUGINMANAGER_H
