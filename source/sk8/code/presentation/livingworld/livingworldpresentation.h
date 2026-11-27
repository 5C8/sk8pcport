// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::LivingWorldPresentation: the presentation of the living world (pedestrians, vehicles):
/// the animation commands and blend poses recorded per frame, and the presentation entities.

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTATION_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif
#include "livingworldpresentationtypes.h"
#include "dataman/irestoreable.h"
#include "EASTL/array.h"
#include "presentation/livingworld/livingworldpresentitymanager.h"
namespace Anim { namespace AnimTree { class BlendPoseBuffer; } }
namespace DataSystem { class DataProvider; }
namespace Sk8 {
namespace LivingWorld { class Manager; }
class cLivingWorldPresEntityManager;
template <typename T> class PresentationObj;
/// Presentation of the living world: submits the animation command buffer and blend poses of its
/// entities to the data system, restores them in replays, owns the presentation entity manager.
class LivingWorldPresentation
{
    friend class PresentationObj<LivingWorldPresentation>;
    typedef LivingWorld::Manager SourceObject;
public:
    enum
    {
        kMaxLivingWorldReplayTokens = 300,
    };
    typedef eastl::array<unsigned int,300> tBlendPoseTokenArray;
private:
    unsigned int AnimCommandBufferSize;
    const char *AnimCommandBufferData;
    LivingWorld::tLivingWorldBlendPoseDataBlock BlendPoseData;
    cLivingWorldPresEntityManager *EntityManager;
    // 0x82E47C70
    unsigned int GetMaxBufferSize() const { return 54640; }
    void DoSubmit(DataSystem::DataProvider *provider, const LivingWorld::Manager *obj_) const;
    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);
public:
    LivingWorldPresentation();
    virtual ~LivingWorldPresentation();
    void Init();
    void DeInit();
    cLivingWorldPresEntityManager &GetEntityManager() { XCORE_ASSERT(this->EntityManager); return *EntityManager; }                // 0x83837D38
    const cLivingWorldPresEntityManager &GetEntityManager() const { XCORE_ASSERT(this->EntityManager); return *EntityManager; }    // 0x8290CD08

    void Flush();

    void DebugDraw_NavMesh();

    void DebugDraw_WorldPainter();

private:
    static unsigned int FillBlendPoseStream(const Anim::AnimTree::BlendPoseBuffer &blendPoseBuffer, const Util::FastString<36> &streamName, const unsigned int currentTokenCount, LivingWorld::tLivingWorldReplayBlendPoseTokenOffsets &blendPoseBufferOffsets, eastl::array<unsigned int,300> &tokenArray);

public:
    void Update(float dT);

    void SyncAnim();

    void DebugDraw();
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDPRESENTATION_H
