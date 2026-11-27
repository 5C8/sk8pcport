// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProDescriptor: one post-processing part of a Lion effect.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the class
/// and member function names come from the mangled names, the layout from the code (72 bytes:
/// cLionPostProEffect::DescriptorAdd's allocation), most member names from cLionPostProParser's
/// descriptor token table (0x8448B6F0: "DURATION", "FADE_IN_TIME", ...); the header name and the other
/// member names are reconstructions (UNPROVEN).

#ifndef LIONPOSTPRODESCRIPTOR_H
#define LIONPOSTPRODESCRIPTOR_H

#if defined _MSC_VER
    #pragma once
#endif

class cLionBindings;
class cLionEffectDefinition;
class cLionPostProBehaviour;
class cLionPostProPlugin;
class cTime;

/// One post-processing part of an effect: its timing, its plugin and the behaviours (key frames) the
/// plugin made; a node of its cLionPostProEffect's list and, while the effect is attached, of
/// cLionPostProEffectManager's per-render-group lists.
class cLionPostProDescriptor
{
public:
    /// mFlags bits (names from the "DO_..." tokens).
    enum
    {
        eFLAG_DISABLED = 0x1,
        eFLAG_INFINITE = 0x2,
        eFLAG_LOOPING = 0x4
    };

    float mDuration;
    float mUnused0;                             ///< Cleared by Init, read nowhere.
    float mFadeInTime;
    float mFadeOutTime;
    unsigned int mFlags;                        ///< eFLAG_* bits.
    float mLoopTime;
    float mPauseTime;
    int mPriority;
    unsigned int mRenderGroup;                  ///< Clamped to 63 by cLionPostProEffectManager::DefinitionAttach.
    char *mpLayerGroupName;                     ///< From cLionPostProParser's allocator.
    unsigned int mUnused1;                      ///< Cleared by Init, read nowhere.
    cLionPostProBehaviour *mpBehaviour;         ///< Behaviour to render (Update: the first or the default).
    cLionPostProBehaviour *mpBehaviours;        ///< Key frames (through cLionPostProBehaviour::mpNext).
    cLionPostProBehaviour *mpBehaviourDefault;  ///< The plugin's settings at Init (BehaviourCreate).
    cLionEffectDefinition *mpDefinition;        ///< Set by DefinitionAttach.
    cLionPostProPlugin *mpPlugin;
    cLionPostProDescriptor *mpNext;             ///< Next descriptor of the effect.
    cLionPostProDescriptor *mpRenderNext;       ///< Next descriptor of the render group.

    void Init(cLionPostProPlugin *);

    void DeInit();

    void CloneInit(const cLionPostProDescriptor *);

    unsigned int IsActive(const cTime &, cLionBindings *, float &, float &);

    unsigned int Update(const cTime &, cLionBindings *, float &, float &);

    cLionPostProBehaviour *BehaviourAdd();

    void BehaviourRemove(cLionPostProBehaviour *);

    void BlendFadeBuild(cLionPostProBehaviour *, float, float);
};

#endif // LIONPOSTPRODESCRIPTOR_H
