// (c) Electronic Arts. All Rights Reserved.
/// \file
/// AppModuleSelectorModule, a debug module that lists the modules of an AppModuleFactory and
/// starts the one selected.

#ifndef SCAFFOLD_CORE_APPMAN_APPMODULESELECTORMODULE_H
#define SCAFFOLD_CORE_APPMAN_APPMODULESELECTORMODULE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "appman.h"

class AppModuleFactory;

/// Debug menu module: prints the modules of its AppModuleFactory as a list (RenderList, the
/// selected one marked "==> "). Each Update, the derived class's updateImpl sets mDelta (selection
/// move) and mSelect from the input; on select the chosen module is created and handed to
/// AppMan::SetNextModule.
class AppModuleSelectorModule : public AppModule
{
protected:
    bool mSelect;
    int mDelta;
    AppModuleFactory *mFactory;
    bool mManaged;
    bool mIsActive;
    bool mChanged;
    int mCurrentItemIndex;

public:
    AppModuleSelectorModule();

    virtual ~AppModuleSelectorModule();

    void SetModuleFactory(AppModuleFactory *factory, bool takeOwnership);

    virtual bool LoseFocus();

    virtual void GainFocus();

    virtual void Update();

    virtual bool Render(float dT);

protected:
    virtual void updateImpl() = 0;

    void UpdateItemIndex(int delta);

    void RenderList();
};

#endif // SCAFFOLD_CORE_APPMAN_APPMODULESELECTORMODULE_H
