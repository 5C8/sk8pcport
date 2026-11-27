// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::Camera::ShotDefinition: a named camera shot of the shot database, the values of all its shot parameters.

#ifndef CAMERA_CONTROLLERS_GAME_SHOTDEFINITION_H
#define CAMERA_CONTROLLERS_GAME_SHOTDEFINITION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "ShotParameterCollection.h"
#include "anim/skateranim.h"
#include "singletons/theshotparameterfactory.h"
#include "util/metacontainer.h"
namespace Sk8 {
namespace Camera {

class ShotDatabase;

/// A named camera shot of the shot database: a collection of shot parameter values (shot type,
/// arm length, smoothing, framing, blend shots, ...). GetDependsOn follows its blend shot choices;
/// mIsSnapshotProxy marks the database's "**SNAPSHOT**" proxy shot.
class ShotDefinition : public ShotParameterCollection
{
    char mName[50];
    bool mIsSnapshotProxy;

public:
    ShotDefinition(ShotDatabase *shotDatabase, bool isSnapshotProxy);

    // 0x829A5378
    virtual const char *GetName() const
    {
        return mName;
    }

    void SetName(const char *name);

    bool GetDependsOn(ShotDefinition *shot);
};

} // namespace Camera
} // namespace Sk8

#endif // CAMERA_CONTROLLERS_GAME_SHOTDEFINITION_H
