// (c) Electronic Arts. All Rights Reserved.

/// \file
/// cLionPostProRenderStack: the active post-processing descriptors of one render group, mixed per plugin.
/// The Lion library shipped without debug information and the Skate 1 PDB has no PostPro type: the names
/// come from the mangled names, the layout from the code (964 bytes: cLionPostProEffectManager::AppInit
/// allocates one per view, Init, Add); the header and data member names are reconstructions (UNPROVEN).

#ifndef LIONPOSTPRORENDERSTACK_H
#define LIONPOSTPRORENDERSTACK_H

#if defined _MSC_VER
    #pragma once
#endif

class cLionBindings;
class cLionPostProDescriptor;

/// One active descriptor of a render stack (28 bytes).
struct sLionPostProRenderStackEntry
{
    cLionPostProDescriptor *mpDescriptor;
    cLionBindings *mpBindings;
    float mScale;                               ///< The bindings' scale.
    float mFade;                                ///< Fade in/out weight (cLionPostProDescriptor::Update).
    float mBlend;                               ///< Key frame position (cLionPostProDescriptor::Update).
    float mDistance;                            ///< From the camera to the bindings' locator.
    sLionPostProRenderStackEntry *mpNext;       ///< Next entry of the same plugin.
};

/// The descriptors to render in one render group this frame (at most kMAX_ENTRIES), with a list per
/// plugin (by cLionPostProPlugin::mID) for mixing.
class cLionPostProRenderStack
{
public:
    enum
    {
        kMAX_ENTRIES = 32,
        kMAX_PLUGINS = 16
    };

    unsigned int mEntryCount;
    sLionPostProRenderStackEntry mEntries[kMAX_ENTRIES];
    sLionPostProRenderStackEntry *mpPluginEntries[kMAX_PLUGINS];

    void Init();

    void Add(cLionPostProDescriptor *, cLionBindings *, float, float, float, float);

    void Render();

private:
    int WeightingsAssign(sLionPostProRenderStackEntry *, int);

    void Mix();
};

#endif // LIONPOSTPRORENDERSTACK_H
