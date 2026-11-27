// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::cLivingWorldPoseDatabase: the animation database of the living world pedestrians' hand and face poses.

#ifndef PRESENTATION_LIVINGWORLD_LIVINGWORLDPOSESDATABASE_H
#define PRESENTATION_LIVINGWORLD_LIVINGWORLDPOSESDATABASE_H

#if defined _MSC_VER
    #pragma once
#endif

#include "anim/animtree/animation.h"

namespace Anim {

class DataBase;
struct DataHeaderSt;
struct HierarchyData;

namespace AnimTree {

class Clip;

} // namespace AnimTree

} // namespace Anim

namespace Sk8 {

/// An animation database of poses (48 bytes), loaded from a file or a buffer: the database, its
/// hierarchy, and an animation tree holding the poses clip (the clip named on init), from which the
/// pedestrian hand and face systems take their poses.
class cLivingWorldPoseDatabase
{
    bool OwnsPosesDBBuffer;
    char *PosesDBBuffer;
    Anim::DataBase *PosesDB;
    const Anim::HierarchyData *PosesHierarchy;
    PoolStack<Anim::AnimTree::Animation> PosesTree;
    Anim::AnimTree::Clip *PosesClip;

public:
    cLivingWorldPoseDatabase();

    virtual ~cLivingWorldPoseDatabase();

    void InitPosesDatabaseFromFile(const char *fileName, const Util::FastString<36> &posesClipName);

    void InitPosesDatabaseFromBuffer(char *dbBuffer, const Util::FastString<36> &posesClipName);

    void DeinitPosesDatabase();

    // 0x82E8C920
    Anim::AnimTree::Clip *GetPosesClip()
    {
        return PosesClip;
    }

    const Anim::DataHeaderSt *GetDatabaseClipHeader(const Util::FastString<36> &clipName);

    // 0x82E8C930
    const Anim::HierarchyData *GetPosesHierarchy()
    {
        return PosesHierarchy;
    }
};

} // namespace Sk8

#endif // PRESENTATION_LIVINGWORLD_LIVINGWORLDPOSESDATABASE_H
