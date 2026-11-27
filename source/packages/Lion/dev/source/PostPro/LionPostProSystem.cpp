// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProSystem: sets up the Lion post-processing effects and their eight plugins.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters are reconstructions). LionPostProSystem.obj also emitted the compiler-generated
/// constructors of cLionPostProPlugin and the eight plugins (0x83A45358..0x83A453D0, 0x83A455B0).

#include "lionpostprosystem.h"
#include "lionpostproeffectmanager.h"
#include "lionpostproparser.h"
#include "lionpostproplugin.h"
#include "lionpostpropluginmanager.h"

// The map puts the singleton and the eight plugin instances in LionPostProSystem.obj.
cLionPostProSystem cLionPostProSystem::mSingleton;
cLionPostProPluginBloom gLionPostProPluginBloom;
cLionPostProPluginWarp gLionPostProPluginWarp;
cLionPostProPluginPalette gLionPostProPluginPalette;
cLionPostProPluginDoF gLionPostProPluginDoF;
cLionPostProPluginGloom gLionPostProPluginGloom;
cLionPostProPluginMotionBlur gLionPostProPluginMotionBlur;
cLionPostProPluginFog gLionPostProPluginFog;
cLionPostProPluginBlur gLionPostProPluginBlur;

/**
  \brief Starts the post-processing managers and registers the plugins.
  \param apAllocator  Allocator of the effects, render stacks, descriptors and behaviours.
  \param aViewCount   Number of views (render stacks).
*/
// 0x83A453E0
void cLionPostProSystem::AppInit(EA::Allocator::ITaggedAllocator *apAllocator, unsigned int aViewCount)
{
    mpAllocator = apAllocator;
    cLionPostProEffectManager::GetMe()->AppInit(apAllocator, aViewCount);
    cLionPostProParser::GetMe()->AppInit(apAllocator);
    cLionPostProPluginManager::GetMe()->AppInit(apAllocator);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginBloom);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginPalette);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginWarp);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginDoF);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginGloom);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginMotionBlur);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginFog);
    cLionPostProPluginManager::GetMe()->PluginRegister(&gLionPostProPluginBlur);
}

/**
  \brief Unregisters the plugins and stops the post-processing managers.
*/
// 0x83A454C8
void cLionPostProSystem::AppDeInit()
{
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginBloom);
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginPalette);
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginWarp);
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginDoF);
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginGloom);
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginMotionBlur);
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginFog);
    cLionPostProPluginManager::GetMe()->PluginUnRegister(&gLionPostProPluginBlur);
    cLionPostProEffectManager::GetMe()->AppDeInit();
    cLionPostProParser::GetMe()->AppDeInit();
    cLionPostProPluginManager::GetMe()->AppDeInit();
}

/**
  \brief Per-frame update: nothing to do (the descriptors update when rendered).
*/
// 0x83A45598
void cLionPostProSystem::Update(const cTime &aTime, unsigned int aViewIndex)
{
}

/**
  \brief Renders the post-processing effects of a range of render groups for one view.
  \param aTime        Current time.
  \param aFirstGroup  First render group rendered.
  \param aLastGroup   Last render group rendered.
  \param aViewIndex   The view.
*/
// 0x83A455A0
void cLionPostProSystem::Render(const cTime &aTime, unsigned int aFirstGroup, unsigned int aLastGroup, unsigned int aViewIndex)
{
    cLionPostProEffectManager::GetMe()->Render(aTime, aFirstGroup, aLastGroup, aViewIndex);
}
