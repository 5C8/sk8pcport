// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomPluginManager: the list of registered Lion geometry shape plugins.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "liongeompluginmanager.h"
#include "liongeomplugin.h"
#include "xcore/impl/util.h"

#include <stddef.h>

// The map puts the singleton in LionGeomPluginManager.obj.
cLionGeomPluginManager cLionGeomPluginManager::mSingleton;

/**
  \brief Starts with no plugins.
  \param apAllocator  Allocator handed to each plugin registered.
*/
// 0x831D6088
void cLionGeomPluginManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mpPlugins = NULL;
    mPluginCount = 0;
}

/**
  \brief Forgets the plugins (without calling their AppDeInit).
*/
// 0x831D60A0
void cLionGeomPluginManager::AppDeInit()
{
    mpPlugins = NULL;
    mPluginCount = 0;
}

/**
  \brief Starts a plugin and puts it at the head of the list.
  \param apPlugin  The plugin (NULL does nothing).
*/
// 0x831D60B0
void cLionGeomPluginManager::PluginRegister(cLionGeomPlugin *apPlugin)
{
    if (apPlugin != NULL)
    {
        apPlugin->AppInit(mpAllocator);
        apPlugin->mpNext = mpPlugins;
        mpPlugins = apPlugin;
        ++mPluginCount;
    }
}

/**
  \brief Stops a plugin and removes it from the list.
  \param apPlugin  The plugin (must not be NULL: its AppDeInit is called even when it is not listed).
*/
// 0x831D6120
void cLionGeomPluginManager::PluginUnRegister(cLionGeomPlugin *apPlugin)
{
    apPlugin->AppDeInit();

    cLionGeomPlugin **ppLink = &mpPlugins;
    cLionGeomPlugin *pPlugin = *ppLink;

    while (pPlugin != NULL && pPlugin != apPlugin)
    {
        ppLink = &pPlugin->mpNext;
        pPlugin = *ppLink;
    }

    if (pPlugin == apPlugin)
    {
        *ppLink = apPlugin->mpNext;
        --mPluginCount;
    }
}

/**
  \brief Finds a plugin by name.
  \param apName  The name (compared ignoring case with each plugin's GetpName).
  \return        The plugin, or NULL when none has that name.
*/
// 0x831D61B0
cLionGeomPlugin *cLionGeomPluginManager::GetpPlugin(const char *apName)
{
    cLionGeomPlugin *pPlugin;

    for (pPlugin = mpPlugins; pPlugin != NULL; pPlugin = pPlugin->mpNext)
    {
        if (xcore::stricmp(apName, pPlugin->GetpName()) == 0)
        {
            break;
        }
    }

    return pPlugin;
}

// 0x831D6228
cLionGeomPlugin *cLionGeomPluginManager::GetpPluginFirst()
{
    return mpPlugins;
}

/**
  \brief Iterates the plugins.
  \param apPlugin  The current plugin.
  \return          The next one, or NULL at the end (or when apPlugin is NULL).
*/
// 0x831D6230
cLionGeomPlugin *cLionGeomPluginManager::GetpPluginNext(const cLionGeomPlugin *apPlugin)
{
    cLionGeomPlugin *pNext = NULL;

    if (apPlugin != NULL)
    {
        pNext = apPlugin->mpNext;
    }

    return pNext;
}
