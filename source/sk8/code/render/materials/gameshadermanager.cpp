// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cGameShaderMan: the receffects shader manager on the game's asset registry and asset manager,
/// loading pixel and vertex shader assets.

#include "gameshadermanager.h"

#include "assets/gameassetmanager.h"
#include "assman/asset.h"

/// The singleton's debug name (allocation name in DynamicMemorySingletonTypeTraits::Construct).
// 0x84471D48
template <>
const char *SingletonHolder<cGameShaderMan, DynamicMemorySingletonTypeTraits<cGameShaderMan> >::sName = "Sk8::TheShaderManager";

typedef SingletonHolder<cGameAssetManager, DynamicMemorySingletonTypeTraits<cGameAssetManager> > TheGameAssetManager;
typedef SingletonHolder<assman::cAssetRegistry, DynamicMemorySingletonTypeTraits<assman::cAssetRegistry> > TheAssetRegistry;





/**
  \brief Builds the shader manager on the asset registry and the game asset manager (as loader and
         manager) and registers the shader asset types' callbacks with the game asset manager.
*/
// 0x82F1F850
cGameShaderMan::cGameShaderMan()
    : ShaderMan(&TheAssetRegistry::Instance(), &TheGameAssetManager::Instance(), &TheGameAssetManager::Instance())
{
    TheGameAssetManager::Get().RegisterAssetCallbacks(kAssetType_PixelShader, ShaderMan::ProcessPixelShader, ShaderMan::UnprocessShader, this);
    TheGameAssetManager::Get().RegisterAssetCallbacks(kAssetType_VertexShader, ShaderMan::ProcessVertexShader, ShaderMan::UnprocessShader, this);
}

/**
  \brief Unregisters the shader asset types' callbacks.
*/
// 0x82F0F6E0
cGameShaderMan::~cGameShaderMan()
{
    TheGameAssetManager::Get().UnregisterAssetCallbacks(kAssetType_PixelShader);
    TheGameAssetManager::Get().UnregisterAssetCallbacks(kAssetType_VertexShader);
}
