// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Factory of application modules: creators registered by module name.

#ifndef SCAFFOLD_CORE_APPMAN_APPMODULEFACTORY_H
#define SCAFFOLD_CORE_APPMAN_APPMODULEFACTORY_H

#if defined _MSC_VER
    #pragma once
#endif

#include "EASTL/allocator.h"
#include "EASTL/vector.h"

class AppModule;

/// Creates one kind of application module; AppModuleFactory keeps one per module name. The binary
/// has no creator class derived from it, so neither its constructor nor its destructor was emitted.
class AppModuleCreator
{
public:
    virtual AppModule *CreateModule(const char *) = 0;

    virtual ~AppModuleCreator();

    AppModuleCreator();
};

/// Registry of the application modules: RegisterModule adds a named AppModuleCreator (owned by the
/// factory when takeOwnership is set), CreateModule creates the module of a name with its arguments.
class AppModuleFactory
{
public:
    /// One registered module: its name, its creator and whether the factory owns the creator.
    struct ModuleData
    {
        const char *mName;
        AppModuleCreator *mModuleCreator;
        bool mManaged;

        // 0x837342D0
        ModuleData(AppModuleCreator *moduleCreator, const char *name, bool managed)
            : mName(name)
            , mModuleCreator(moduleCreator)
            , mManaged(managed)
        {
        }

        // 0x837342E0
        ~ModuleData()
        {
        }
    };

    typedef eastl::vector<AppModuleFactory::ModuleData,eastl::allocator> ModuleDataList;
private:
    eastl::vector<AppModuleFactory::ModuleData,eastl::allocator> mModuleDataList;

public:
    AppModuleFactory();

    virtual ~AppModuleFactory();

    AppModule *CreateModule(const char *name, const char *args);

    void RegisterModule(const char *name, AppModuleCreator *creator, bool takeOwnership);

    void UnregisterModule(const char *name);

    // 0x8373AC30
    int GetNumModules() const
    {
        return (int)mModuleDataList.size();
    }

    // 0x8373AC58
    const char *GetModuleName(int iModule) const
    {
        return mModuleDataList.at(iModule).mName;
    }

private:
    AppModuleFactory::ModuleData *FindModule(const char *name);
};

#endif // SCAFFOLD_CORE_APPMAN_APPMODULEFACTORY_H
