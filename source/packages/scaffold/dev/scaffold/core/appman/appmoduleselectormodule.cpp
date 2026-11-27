// (c) Electronic Arts. All Rights Reserved.
/// \file
/// AppModuleSelectorModule: the debug menu module that lists the factory's modules on the Debug
/// print channel and starts the one the user selects.
///
/// The print macros pass __LINE__ and the binary has those numbers: the #line directive puts
/// RenderList on its lines of the original file.

#include "appmoduleselectormodule.h"

#include "appmodulefactory.h"
#include "xcore/impl/print.h"

/**
  \brief An inactive selector with no factory, the list marked for printing, no item selected.
*/
// 0x837342E8
AppModuleSelectorModule::AppModuleSelectorModule()
{
    // Assigned in the body in this order: an initializer list gives the binary's stores in a
    // different order.
    mCurrentItemIndex = -1;
    mFactory = NULL;
    mManaged = false;
    mIsActive = false;
    mChanged = true;
}

/**
  \brief Deletes the factory when the selector owns it.
*/
// 0x83734318
AppModuleSelectorModule::~AppModuleSelectorModule()
{
    if (mManaged)
    {
        delete mFactory;
    }
}

/**
  \brief Sets the factory whose modules are listed.
  \param factory        The module factory.
  \param takeOwnership  Whether the selector deletes the factory when it is destroyed.
*/
// 0x83734388
void AppModuleSelectorModule::SetModuleFactory(AppModuleFactory *factory, bool takeOwnership)
{
    mFactory = factory;
    mManaged = takeOwnership;
}

/**
  \brief While active: reads the input through updateImpl, moves the selection and, when an item
         is selected, creates its module, makes it AppMan's next module and deactivates.
*/
// 0x83740418
void AppModuleSelectorModule::Update()
{
    if (mIsActive && mFactory != NULL)
    {
        // The derived class sets mDelta and mSelect from its input.
        mSelect = false;
        mDelta = 0;
        updateImpl();

        if (mDelta != 0 || mSelect)
        {
            mChanged = true;
        }
        UpdateItemIndex(mDelta);

        const char *moduleName = NULL;
        if (mSelect)
        {
            if (mCurrentItemIndex >= 0)
            {
                moduleName = mFactory->GetModuleName(mCurrentItemIndex);
            }
            AppModule *module = mFactory->CreateModule(moduleName, NULL);
            AppMan::GetAppMan()->SetNextModule(module);
            mIsActive = false;
        }
    }
}

/**
  \brief Prints the module list while the selector is active.
  \param dT  Frame time (not used).
  \return    Always true.
*/
// 0x837404E0
bool AppModuleSelectorModule::Render(float dT)
{
    if (mIsActive && mFactory != NULL)
    {
        RenderList();
    }
    return true;
}

/**
  \brief Activates the selector.
*/
// 0x83734398
void AppModuleSelectorModule::GainFocus()
{
    mIsActive = true;
}

/**
  \brief Lets the selector lose the focus.
  \return  Always true.
*/
// 0x837343A8
bool AppModuleSelectorModule::LoseFocus()
{
    return true;
}

/**
  \brief Moves the selection by delta, wrapping around the module list in both directions.
  \param delta  Number of items to move (negative: up).
*/
// 0x8373ADD0
void AppModuleSelectorModule::UpdateItemIndex(int delta)
{
    const int numModules = mFactory->GetNumModules();
    mCurrentItemIndex += delta;
    if (mCurrentItemIndex < 0 && numModules > 0)
    {
        mCurrentItemIndex = numModules - 1;
    }
    if (mCurrentItemIndex >= numModules)
    {
        mCurrentItemIndex = 0;
    }
}

/**
  \brief Prints the module names on the Debug channel when the list changed, the selected one
         marked "==> ".
*/
#line 109
// 0x8373AE30
void AppModuleSelectorModule::RenderList()
{
    if (mChanged)
    {
        XCORE_PRINT("Debug", "\n");
        const int numModules = mFactory->GetNumModules();
        // One line per module, the selected one marked.
        for (int i = 0; i < numModules; ++i)
        {
            XCORE_PRINT("Debug", "%s%s\n", (i == mCurrentItemIndex) ? "==> " : "    ", mFactory->GetModuleName(i));
        }

        mChanged = false;
    }
}
