// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightSystem: sets up and renders the Lion light effects.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters are reconstructions).

#include "lionlightsystem.h"
#include "lionlighteffectmanager.h"
#include "lionlightparser.h"

// The map puts the singleton in LionLightSystem.obj.
cLionLightSystem cLionLightSystem::mSingleton;

/**
  \brief Starts the light parser and effect manager.
  \param apAllocator  Allocator of the effects, descriptors and behaviours.
*/
// 0x83A452B8
void cLionLightSystem::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;
    cLionLightParser::GetMe()->AppInit(apAllocator);
    cLionLightEffectManager::GetMe()->AppInit(apAllocator);
}

// 0x83A45308
void cLionLightSystem::AppDeInit()
{
    cLionLightParser::GetMe()->AppDeInit();
    cLionLightEffectManager::GetMe()->AppDeInit();
}

/**
  \brief Per-frame update: nothing to do (the lights update when rendered).
*/
// 0x83A45340
void cLionLightSystem::Update(const cTime &aTime, unsigned int aWorldIndex)
{
}

/**
  \brief Renders the light effects of a range of render groups.
  \param aTime        Current time.
  \param aFirstGroup  First render group.
  \param aLastGroup   Last render group.
  \param aWorldIndex  World whose effect instances are rendered.
*/
// 0x83A45348
void cLionLightSystem::Render(const cTime &aTime, unsigned int aFirstGroup, unsigned int aLastGroup, unsigned int aWorldIndex)
{
    cLionLightEffectManager::GetMe()->Render(aTime, aFirstGroup, aLastGroup, aWorldIndex);
}
