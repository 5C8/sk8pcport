// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cParticleRenderMaterial: the singleton that registers particle materials' textures and meshes with the
/// renderer (iParticleRender).
/// The Lion library shipped without debug information: this header was rebuilt from the binary (no PDB
/// layout; the file name is a reconstruction from source/ParticleRender/ParticleRenderMaterial.cpp, UNPROVEN;
/// the one data member from the code, its name a reconstruction).

#ifndef PARTICLERENDER_PARTICLERENDERMATERIAL_H
#define PARTICLERENDER_PARTICLERENDERMATERIAL_H

#if defined _MSC_VER
    #pragma once
#endif

class iParticleRender;
class cParticleMaterial;

/// Registers materials (texture, normal map, meshes) with the renderer; set up by cParticleRender::AppInit.
class cParticleRenderMaterial
{
private:
    static cParticleRenderMaterial mSingleton;
    iParticleRender *mpRenderer;

public:
    // 0x831F38F0 (map: inline, emitted in ParticleRender.obj)
    void AppInit(iParticleRender *apRenderer)
    {
        mpRenderer = apRenderer;
    }

    void Register(cParticleMaterial *);

    void UnRegister(cParticleMaterial *);

    // 0x831E8178 (map: inline, emitted in ParticleMaterial.obj)
    static cParticleRenderMaterial *GetMe()
    {
        return &mSingleton;
    }
};

#endif // PARTICLERENDER_PARTICLERENDERMATERIAL_H
