// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightEffect: the light part of a Lion effect definition.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Lights type: the class
/// and member function names come from the mangled names, the layout from the code (24 bytes:
/// cLionLightEffectManager::EffectCreate's allocation), the member names follow cLionGeomEffect; the header
/// name is a reconstruction (UNPROVEN).

#ifndef LIONLIGHTEFFECT_H
#define LIONLIGHTEFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

class cLionEffectDefinition;
class cLionLightDescriptor;

/// A named list of lights (cLionEffectDefinition::mpLights); a node of cLionLightEffectManager's list of
/// effects.
class cLionLightEffect
{
public:
    unsigned int mHash;                         ///< ELFHASH of the name.
    unsigned int mFlags;                        ///< Cleared by Init, read nowhere.
    unsigned int mDescriptorCount;
    cLionLightDescriptor *mpDescriptors;        ///< Linked through cLionLightDescriptor::mpNext.
    cLionEffectDefinition *mpDefinition;        ///< The definition EffectCreate was given.
    cLionLightEffect *mpNext;

    void Init(const char *);

    void DeInit();

    cLionLightDescriptor *DescriptorAdd();

    cLionLightDescriptor *DescriptorClone(const cLionLightDescriptor *);

    void DescriptorRemove(cLionLightDescriptor *);

    float GetDurationMax() const;
};

#endif // LIONLIGHTEFFECT_H
