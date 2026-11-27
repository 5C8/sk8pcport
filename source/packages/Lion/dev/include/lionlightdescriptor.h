// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionLightDescriptor: one light of a Lion effect.
/// The Lion library shipped without debug information and the Skate 1 PDB has no Lights type: the class
/// and member function names come from the mangled names, the layout from the code (172 bytes:
/// cLionLightEffect::DescriptorAdd's allocation), most member names from cLionLightParser's descriptor
/// token table (0x8448B8C0: "DURATION", "FADE_IN_TIME", ...); the header name and the other member names
/// are reconstructions (UNPROVEN).

#ifndef LIONLIGHTDESCRIPTOR_H
#define LIONLIGHTDESCRIPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

#include "lionlightbehaviour.h"

class cLionBindings;
class cTime;

/// One light of an effect: its timing, type and key frames, and the blended behaviour Update renders; a
/// node of its cLionLightEffect's list. Its operator= is compiler-generated (0x831EA5C8).
class cLionLightDescriptor
{
public:
    /// mFlags bits (names from the "DO_..." tokens).
    enum
    {
        eFLAG_INFINITE = 0x1,
        eFLAG_REPEAT = 0x2
    };

    /// mType values ("TYPE" token).
    enum
    {
        eTYPE_NONE = 0,
        eTYPE_AMBIENT = 1,
        eTYPE_DIRECTIONAL = 2,
        eTYPE_POINT = 3,
        eTYPE_SPOTLIGHT = 4
    };

    float mDuration;
    float mFadeInTime;
    float mFadeOutTime;
    unsigned int mFlags;                        ///< eFLAG_* bits.
    unsigned int mType;                         ///< eTYPE_*.
    int mPriority;
    cLionLightBehaviour *mpBehaviour;           ///< Behaviour to render: the first key frame or mBlend.
    cLionLightBehaviour *mpBehaviours;          ///< Key frames (through cLionLightBehaviour::mpNext).
    cLionLightBehaviour mBlend;                 ///< Faded behaviour (Update).
    unsigned int mUnused;                       ///< Cleared by Init, read nowhere.
    cLionLightDescriptor *mpNext;

    void Init();

    void DeInit();

    void CloneInit(const cLionLightDescriptor *);

    unsigned int IsActive(const cTime &, cLionBindings *, float &);

    unsigned int Update(const cTime &, cLionBindings *);

    cLionLightBehaviour *BehaviourAdd();

    void BehaviourRemove(cLionLightBehaviour *);
};

#endif // LIONLIGHTDESCRIPTOR_H
