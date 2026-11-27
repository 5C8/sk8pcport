// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::SessionMarker: the session marker, a position the player can set and teleport back to.

#ifndef UI_SESSIONMARKER_H
#define UI_SESSIONMARKER_H

#if defined _MSC_VER
    #pragma once
#endif

#include "eventsys/runtime/hermes.h"
#include "interfaces/isessionmarker.h"

namespace ChallengeRuntime {

class cActivity;

} // namespace ChallengeRuntime

namespace Sk8 {

class Actor;

} // namespace Sk8

class cMsgWorldPainter_KeyChange;

namespace Sk8 {

/// The session marker: a transform and stance the player sets and teleports back to (PlayerUI).
/// Update decides each frame whether it may be set (the skater on the ground on all wheels, not on
/// stairs, outside no-skate zones unless online, the challenge allowing it) and used (the skater
/// grounded or able to leave a wipeout, no chase going on, the challenge allowing it).
class SessionMarker : public ISessionMarker
{
    bool mValid;
    bool mCanSet;
    bool mCanUse;
    bool mInNoSkateZone;
    rw::math::vpu::Matrix44Affine mSessionMarker;
    Hermes::SmartHandle mWorldPainterHandle;
    Skater::FootForward mFootForward;

public:
    SessionMarker();

protected:
    virtual void Update();

    // 0x8309C720
#line 75
    virtual bool IsSetAllowed() const
    {
        return mCanSet;
    }

    // 0x8309C730
#line 82
    virtual bool IsUseAllowed() const
    {
        return mCanUse;
    }

    // 0x8309C740
#line 89
    virtual bool IsSessionMarkerValid() const
    {
        return mValid;
    }

    virtual bool SetSessionMarker(const rw::math::vpu::Matrix44Affine &marker, Skater::FootForward footForward, bool force);

    /**
      \brief The marker's transform and stance.
      \param marker              Receives the transform.
      \param footForward_outArg  Receives the stance (not NULL).
      \return                    Whether a marker is set (nothing is written otherwise).
    */
    // 0x8309C750
#line 96
    virtual bool GetSessionMarker(rw::math::vpu::Matrix44Affine &marker, Skater::FootForward *footForward_outArg) const
    {
        if (mValid)
        {
            XCORE_ASSERT(footForward_outArg);
            marker = mSessionMarker;
            *footForward_outArg = mFootForward;
            return true;
        }

        return false;
    }

    // 0x8309C810
#line 110
    virtual void ClearSessionMarker()
    {
        mValid = false;
    }

private:
    bool VerifyPosition(const rw::math::vpu::Matrix44Affine &marker) const;

    bool VerifyLocalPlayerOkToSet() const;

    bool VerifyLocalPlayerOkToUse() const;

    bool VerifyChallengeOkToSet() const;

    bool VerifyChallengeOkToUse() const;

    void WorldPainterKeyChangeMessageHandler(const cMsgWorldPainter_KeyChange &msg);

    bool VerifySkatingSessionMarkerRules(const Actor *local) const;

    bool VerifySkatingSessionMarkerRulesToUse(const Actor *local) const;
};

const Actor *GetLocal();

ChallengeRuntime::cActivity *GetMainActivity();

} // namespace Sk8

#endif // UI_SESSIONMARKER_H
