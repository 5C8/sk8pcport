// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ActorTracker, the prop that tracks which pedestrians recognize the local skater.

#ifndef LIVINGWORLD_AI_PROP_ACTORTRACKER_H
#define LIVINGWORLD_AI_PROP_ACTORTRACKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "livingworld/entity/prop/prop.h"
#include "livingworld_ai/prop/simside_particleemitter.h"
namespace Sk8 {

class ILivingEntity;
struct tPedestrianAnimConstructInfo;

/// Living world prop that keeps the list of entities currently recognizing the local skater
/// (RegisterRecognizer/UnRegisterRecognizer) and their count.
class ActorTracker : public Prop
{
    typedef eastl::fixed_vector<unsigned int,16,0,eastl::allocator> recognizerlist_t;
    eastl::fixed_vector<unsigned int,16,0,eastl::allocator> mRecognizerList;
    unsigned int mNumRecognizers;

public:
    ActorTracker(unsigned __int64 entityKey);

    virtual ~ActorTracker();

    static ILivingEntity *Create(char *pBlock, unsigned __int64 entityKey, unsigned __int64 modelKey, const tPedestrianAnimConstructInfo *info);

    virtual void PreStateGraphUpdate(const float dT);

    virtual void PostUpdateTransform();

    virtual void FullFPSDebugDraw();

    void RegisterRecognizer(ILivingEntity &entity);

    void UnRegisterRecognizer(ILivingEntity &entity);

    // 0x82B74AE8
    unsigned int GetNumRecognizers()
    {
        return mNumRecognizers;
    }
};

} // namespace Sk8

#endif // LIVINGWORLD_AI_PROP_ACTORTRACKER_H
