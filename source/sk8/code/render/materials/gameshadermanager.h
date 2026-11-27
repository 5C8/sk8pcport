// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cGameShaderMan: the shader manager of the game.

#ifndef RENDER_MATERIALS_GAMESHADERMANAGER_H
#define RENDER_MATERIALS_GAMESHADERMANAGER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "receffects/shaderman.h"

/// The game's shader manager (12 bytes, no members of its own): the constructor builds the receffects ShaderMan on the
/// asset registry and the game asset manager and registers its callbacks for the pixel shader and vertex shader asset types
/// with the game asset manager; the destructor unregisters them again.
class cGameShaderMan : public ShaderMan
{
public:
    cGameShaderMan();

    ~cGameShaderMan();
};

#endif // RENDER_MATERIALS_GAMESHADERMANAGER_H
