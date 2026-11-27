// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AppModuleFactory: the registry of application module creators by name, which creates a module
/// from its name.

#include "appmodulefactory.h"

#include <string.h>

/// An empty registry.
// 0x83740348
AppModuleFactory::AppModuleFactory()
{
}

/// Deletes the creators the factory owns.
// 0x83740378
AppModuleFactory::~AppModuleFactory()
{
    for (ModuleDataList::iterator it = mModuleDataList.begin(); it != mModuleDataList.end(); ++it)
    {
        if (it->mManaged)
        {
            delete it->mModuleCreator;
        }
    }
    mModuleDataList.clear();
}

/**
  \brief The registered module of a name.
  \param name  The module's name.
  \return      Its entry, or the end of the list when no module has that name.
*/
// 0x8373AC80
AppModuleFactory::ModuleData *AppModuleFactory::FindModule(const char *name)
{
    for (ModuleDataList::iterator it = mModuleDataList.begin(); it != mModuleDataList.end(); ++it)
    {
        if (strcmp(it->mName, name) == 0)
        {
            return it;
        }
    }
    return mModuleDataList.end();
}

/**
  \brief Creates the module of a name with its creator.
  \param name  The module's name.
  \param args  The module's arguments (passed to the creator).
  \return      The new module, or NULL when no module of that name is registered.
*/
// 0x8373ACE0
AppModule *AppModuleFactory::CreateModule(const char *name, const char *args)
{
    ModuleData *moduleData = FindModule(name);
    if (moduleData != mModuleDataList.end())
    {
        return moduleData->mModuleCreator->CreateModule(args);
    }
    return NULL;
}

/**
  \brief Registers a module creator under a name.
  \param name           The module's name (the string is kept, not copied).
  \param creator        Creates the module.
  \param takeOwnership  Whether the factory deletes the creator (when it is unregistered or the
                        factory is destroyed).
*/
// 0x83747E38
void AppModuleFactory::RegisterModule(const char *name, AppModuleCreator *creator, bool takeOwnership)
{
    mModuleDataList.push_back(ModuleData(creator, name, takeOwnership));
}

/// Removes the module of a name, deleting its creator when the factory owns it.
// 0x837447F0
void AppModuleFactory::UnregisterModule(const char *name)
{
    ModuleData *moduleData = FindModule(name);
    if (moduleData != mModuleDataList.end())
    {
        if (moduleData->mManaged)
        {
            delete moduleData->mModuleCreator;
        }
        mModuleDataList.erase(moduleData);
    }
}
