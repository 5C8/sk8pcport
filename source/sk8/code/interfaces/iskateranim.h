// (c) Electronic Arts. All Rights Reserved.

/// \file
/// ISkaterAnim, the UCOM interface of a skater's animation state (stance, pro skater, gesture set, opacity).

#ifndef INTERFACES_ISKATERANIM_H
#define INTERFACES_ISKATERANIM_H

#if defined _MSC_VER
    #pragma once
#endif

#include "entity/iskatermotiongraph.h"   // eGestureSet
#include "rw/math/vpu/matrix44affine.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace Sk8 {

class SyncLog;

namespace Skater {

/// UCOM interface of a skater's animation (implemented by the skater's animation component): fakie, nose weight,
/// switch and mirrored stance, the selected pro skater, the gesture set, the CAC settings, debug drawing, opacity
/// and the sync log.
struct ISkaterAnim : public UCOM::IUnknown
{
    // 0x827EC2A8
    static const char *_IName()
    {
        return "ISkaterAnim";
    }

    // 0x827EC2B8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82845D88
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~ISkaterAnim()
    {
    }

private:
    ISkaterAnim(const ISkaterAnim &);

protected:
    // 0x82845DA8
    // Registers the interface with owner under _IName.
    ISkaterAnim(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const ISkaterAnim &operator=(const ISkaterAnim &);

public:
    virtual void ResetSkaterAnim() = 0;

    virtual void SetIsRidingFakie(bool) = 0;

    virtual bool GetIsRidingFakie() const = 0;

    virtual bool GetIsWeightOnNose() const = 0;

    virtual void SetIsWeightOnNose(bool) = 0;

    virtual bool GetIsSwitch() const = 0;

    virtual bool GetIsMirrored() const = 0;

    virtual void ResetToSpawnStance() = 0;

    virtual const Util::FastString<30> &GetSelectedProSkater() const = 0;

    virtual void SetProSkater(const Util::FastString<30> &) = 0;

    virtual eGestureSet GetGestureSet() const = 0;

    virtual void SetGestureSet(eGestureSet) = 0;

    virtual void SetCACSettings() = 0;

    virtual void DebugDraw(int, int) const = 0;

    virtual void DrawDebugSkeleton(const rw::math::vpu::Matrix44Affine &) = 0;

    virtual void SetOpacity(float, bool) = 0;

    virtual bool GetOpacityMainCameraOnly() const = 0;

    virtual float GetOpacity() const = 0;

    virtual void GetSyncLog(Sk8::SyncLog &) const = 0;
};

} // namespace Skater
} // namespace Sk8

#endif // INTERFACES_ISKATERANIM_H
