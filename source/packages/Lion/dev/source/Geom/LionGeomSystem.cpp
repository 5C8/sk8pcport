// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomSystem: sets up the Lion geometry effects and their four shape plugins.
/// The Lion library shipped without debug information: this file was rebuilt from the binary (names of
/// parameters are reconstructions). LionGeomSystem.obj also emitted the compiler-generated constructors
/// of cLionGeomPlugin and the four shape plugins (0x83A45118..0x83A45148, 0x83A452A8).

#include "liongeomsystem.h"
#include "liongeomeffectmanager.h"
#include "liongeomparser.h"
#include "liongeomplugin.h"
#include "liongeompluginmanager.h"

// The map puts the singleton and the four plugin instances in LionGeomSystem.obj.
cLionGeomSystem cLionGeomSystem::mSingleton;

cLionGeomPluginCube gLionGeomPluginCube;
cLionGeomPluginCylinder gLionGeomPluginCylinder;
cLionGeomPluginQuad gLionGeomPluginQuad;
cLionGeomPluginSphere gLionGeomPluginSphere;

/**
  \brief Starts the geometry managers and registers the shape plugins.
  \param apAllocator  Allocator of the effects, descriptors and behaviours.
*/
// 0x83A45158
void cLionGeomSystem::AppInit(EA::Allocator::ITaggedAllocator *apAllocator)
{
    mpAllocator = apAllocator;

    cLionGeomEffectManager::GetMe()->AppInit(apAllocator);
    cLionGeomParser::GetMe()->AppInit(apAllocator);
    cLionGeomPluginManager::GetMe()->AppInit(apAllocator);

    cLionGeomPluginManager::GetMe()->PluginRegister(&gLionGeomPluginCube);
    cLionGeomPluginManager::GetMe()->PluginRegister(&gLionGeomPluginCylinder);
    cLionGeomPluginManager::GetMe()->PluginRegister(&gLionGeomPluginQuad);
    cLionGeomPluginManager::GetMe()->PluginRegister(&gLionGeomPluginSphere);
}

/**
  \brief Unregisters the shape plugins and stops the geometry managers.
*/
// 0x83A45200
void cLionGeomSystem::AppDeInit()
{
    cLionGeomPluginManager::GetMe()->PluginUnRegister(&gLionGeomPluginCube);
    cLionGeomPluginManager::GetMe()->PluginUnRegister(&gLionGeomPluginCylinder);
    cLionGeomPluginManager::GetMe()->PluginUnRegister(&gLionGeomPluginQuad);
    cLionGeomPluginManager::GetMe()->PluginUnRegister(&gLionGeomPluginSphere);

    cLionGeomEffectManager::GetMe()->AppDeInit();
    cLionGeomParser::GetMe()->AppDeInit();
    cLionGeomPluginManager::GetMe()->AppDeInit();
}

/**
  \brief Per-frame update: nothing to do (the descriptors update when rendered).
*/
// 0x83A45290
void cLionGeomSystem::Update(const cTime &aTime, unsigned int aWorldIndex)
{
}

/**
  \brief Draws the geometry effects of a range of render groups.
  \param aTime        Current time.
  \param aFirstGroup  First render group drawn.
  \param aLastGroup   Last render group drawn.
  \param aWorldIndex  World whose effect instances are drawn.
*/
// 0x83A45298
void cLionGeomSystem::Render(const cTime &aTime, unsigned int aFirstGroup, unsigned int aLastGroup, unsigned int aWorldIndex)
{
    cLionGeomEffectManager::GetMe()->Render(aTime, aFirstGroup, aLastGroup, aWorldIndex);
}
