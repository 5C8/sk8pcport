// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProEffect: the post-processing part of a Lion effect definition.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the class
/// and member function names come from the mangled names, the layout from the code (24 bytes:
/// cLionPostProEffectManager::EffectCreate's allocation), the member names follow cLionGeomEffect; the
/// header name is a reconstruction (UNPROVEN).

#ifndef LIONPOSTPROEFFECT_H
#define LIONPOSTPROEFFECT_H

#if defined _MSC_VER
    #pragma once
#endif

class cLionPostProDescriptor;

/// A named list of post-processing descriptors (cLionEffectDefinition::mpPostPro); a node of
/// cLionPostProEffectManager's list of effects.
class cLionPostProEffect
{
public:
    unsigned int mHash;                         ///< ELFHASH of the name.
    unsigned int mFlags;                        ///< Cleared by Init, read nowhere.
    unsigned int mDescriptorCount;
    unsigned int mRenderGroup;                  ///< RENDER_GROUP token (cLionPostProParser); read nowhere.
    cLionPostProDescriptor *mpDescriptors;      ///< Linked through cLionPostProDescriptor::mpNext.
    cLionPostProEffect *mpNext;

    void Init(const char *);

    void DeInit();

    cLionPostProDescriptor *DescriptorAdd(const char *);

    cLionPostProDescriptor *DescriptorClone(const cLionPostProDescriptor *);

    void DescriptorRemove(cLionPostProDescriptor *);

    float GetDurationMax() const;
};

#endif // LIONPOSTPROEFFECT_H
