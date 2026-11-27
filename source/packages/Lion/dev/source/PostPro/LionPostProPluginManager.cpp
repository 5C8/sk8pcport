// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProPluginManager: the list of registered Lion post-processing plugins.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters and locals are reconstructions).

#include "lionpostpropluginmanager.h"
#include "lionpostprobehaviour.h"
#include "lionpostproplugin.h"
#include "xcore/impl/util.h"

#include <stddef.h>

// The map puts the singleton in LionPostProPluginManager.obj.
cLionPostProPluginManager cLionPostProPluginManager::mSingleton;

/**
  \brief Starts with no plugins.
  \param apAllocator  Allocator handed to each plugin registered.
*/
// 0x831D6DF8
void cLionPostProPluginManager::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    mPluginCount = 0;
    mpPlugins = NULL;
}

/**
  \brief Forgets the plugins (without unregistering them).
*/
// 0x831D6E10
void cLionPostProPluginManager::AppDeInit()
{
    mPluginCount = 0;
    mpPlugins = NULL;
}

/**
  \brief Numbers the plugins by their position in the list (cLionPostProPlugin::mID).
*/
// 0x831D6E20
void cLionPostProPluginManager::IDsAssign()
{
    unsigned int id = 0;

    for (cLionPostProPlugin *pPlugin = mpPlugins; pPlugin != NULL; pPlugin = pPlugin->mpNext)
    {
        pPlugin->mID = id++;
    }
}

/**
  \brief Finds a plugin by name.
  \param apName  The name (compared ignoring case with each plugin's GetpName).
  \return        The plugin, or NULL when none has that name.
*/
// 0x831D6E50
cLionPostProPlugin *cLionPostProPluginManager::GetpPlugin(const char *apName)
{
    cLionPostProPlugin *pPlugin;

    for (pPlugin = mpPlugins; pPlugin != NULL; pPlugin = pPlugin->mpNext)
    {
        if (xcore::stricmp(apName, pPlugin->GetpName()) == 0)
        {
            break;
        }
    }

    return pPlugin;
}

// 0x831D6EC8
cLionPostProPlugin *cLionPostProPluginManager::GetpPluginFirst()
{
    return mpPlugins;
}

/**
  \brief Iterates the plugins.
  \param apPlugin  The current plugin.
  \return          The next one, or NULL at the end (or when apPlugin is NULL).
*/
// 0x831D6ED0
cLionPostProPlugin *cLionPostProPluginManager::GetpPluginNext(const cLionPostProPlugin *apPlugin)
{
    cLionPostProPlugin *pNext = NULL;

    if (apPlugin != NULL)
    {
        pNext = apPlugin->mpNext;
    }

    return pNext;
}

/**
  \brief Starts a plugin, puts it at the head of the list, renumbers the plugins and makes the plugin's
         default behaviour (initialised) and its three blend behaviours.
  \param apPlugin  The plugin (NULL does nothing).
*/
// 0x831D6EE8
void cLionPostProPluginManager::PluginRegister(cLionPostProPlugin *apPlugin)
{
    if (apPlugin != NULL)
    {
        apPlugin->AppInit(mpAllocator);
        apPlugin->mpNext = mpPlugins;
        mpPlugins = apPlugin;
        ++mPluginCount;
        IDsAssign();

        apPlugin->mpBehaviourDefault = apPlugin->BehaviourCreate();
        apPlugin->mpBehaviourDefault->Init();
        apPlugin->mpBehaviourBlend[0] = apPlugin->BehaviourCreate();
        apPlugin->mpBehaviourBlend[1] = apPlugin->BehaviourCreate();
        apPlugin->mpBehaviourBlend[2] = apPlugin->BehaviourCreate();
    }
}

/**
  \brief Releases a plugin's behaviours, stops it and removes it from the list, then renumbers the
         plugins.
  \param apPlugin  The plugin (must not be NULL; it is stopped even when it is not listed).
*/
// 0x831D6FF0
void cLionPostProPluginManager::PluginUnRegister(cLionPostProPlugin *apPlugin)
{
    apPlugin->BehaviourDestroy(apPlugin->mpBehaviourDefault);
    apPlugin->BehaviourDestroy(apPlugin->mpBehaviourBlend[0]);
    apPlugin->BehaviourDestroy(apPlugin->mpBehaviourBlend[1]);
    apPlugin->BehaviourDestroy(apPlugin->mpBehaviourBlend[2]);
    apPlugin->mpBehaviourBlend[0] = NULL;
    apPlugin->mpBehaviourBlend[1] = NULL;
    apPlugin->mpBehaviourBlend[2] = NULL;
    apPlugin->mpBehaviourDefault = NULL;
    apPlugin->AppDeInit();

    cLionPostProPlugin **ppLink = &mpPlugins;
    cLionPostProPlugin *pPlugin = *ppLink;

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

    IDsAssign();
}
