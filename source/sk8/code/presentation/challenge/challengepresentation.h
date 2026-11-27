// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::ChallengePresentation: the presentation side of the challenges (the challenge replay data).

#ifndef PRESENTATION_CHALLENGE_CHALLENGEPRESENTATION_H
#define PRESENTATION_CHALLENGE_CHALLENGEPRESENTATION_H

#if defined _MSC_VER
    #pragma once
#endif

#include "challenge/replay/challengereplaymanager.h"
#include "challenge/sk8challengesystem.h"
#include "dataman/irestoreable.h"
#include "interfaces/irenderobject.h"

namespace DataSystem {

class DataProvider;

} // namespace DataSystem

namespace Sk8 {

/// Presentation of the challenge system: records and restores the challenge replay data
/// (ChallengeReplayManager) and draws it as a render object.
class ChallengePresentation : private Render::IRenderObject
{
    typedef Challenge::Sk8ChallengeSystem SourceObject;
    Challenge::ChallengeReplayManager mReplayManager;

    unsigned int GetMaxBufferSize() const;

    void DoSubmit(DataSystem::DataProvider *provider, const Challenge::Sk8ChallengeSystem *obj_) const;

    void DoRestore(const DataSystem::IRestoreable::RestoreData &restoredata, float percent);

public:
    ChallengePresentation();

    virtual ~ChallengePresentation();

    // 0x82E47C80
    Challenge::ChallengeReplayManager &GetChallengeReplayManager()
    {
        return mReplayManager;
    }

private:
    virtual void Draw();
};

} // namespace Sk8

#endif // PRESENTATION_CHALLENGE_CHALLENGEPRESENTATION_H
