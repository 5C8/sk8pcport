// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionGeomEffect: the geometry part of a Lion effect definition.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Geom type: the class
/// and member function names come from the mangled names, the layout from the code (24 bytes:
/// cLionGeomEffectManager::EffectCreate's allocation), the member names follow cLionParticleEffect;
/// the header name is a reconstruction (UNPROVEN).

#ifndef LIONGEOMEFFECT_H
#define LIONGEOMEFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

class cLionGeomDescriptor;

/// A named list of geometry descriptors (cLionEffectDefinition::mpGeom); a node of
/// cLionGeomEffectManager's list of effects.
class cLionGeomEffect
{
public:
    unsigned int mHash;                     ///< ELFHASH of the name.
    unsigned int mFlags;                    ///< Cleared by Init, read nowhere.
    unsigned int mDescriptorCount;
    unsigned int mRenderGroup;              ///< "RENDER_GROUP" token (cLionGeomParser).
    cLionGeomDescriptor *mpDescriptors;     ///< Linked through cLionGeomDescriptor::mpNext.
    cLionGeomEffect *mpNext;

    void Init(const char *);

    void DeInit();

    cLionGeomDescriptor *DescriptorAdd(const char *);

    cLionGeomDescriptor *DescriptorClone(const cLionGeomDescriptor *);

    void DescriptorRemove(cLionGeomDescriptor *);

    float GetDurationMax() const;
};

#endif // LIONGEOMEFFECT_H
