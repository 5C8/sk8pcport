// (c) Electronic Arts. All Rights Reserved.

/// \file
/// IPedestrian, the UCOM interface of a living world pedestrian, and INavEntity, the interface of a navigating entity.

#ifndef INTERFACES_IPEDESTRIAN_H
#define INTERFACES_IPEDESTRIAN_H

#if defined _MSC_VER
    #pragma once
#endif

#include "scaffold/util/FastString.h"
#include "scaffold/util/UCOM.h"

#include <xobjbase.h>

namespace rw {
namespace math {
namespace vpu {

class Vector3;

} // namespace vpu
} // namespace math
} // namespace rw

namespace Pathogen {

class NavRig;

} // namespace Pathogen

namespace Sk8 {
namespace AI {

class Perception;

} // namespace AI

namespace LivingWorld {

class INavModifier;
struct INavigation;
class cIntentGenPacket;
class cIntentGenPacketStage;

} // namespace LivingWorld

/// Interface of an entity moved by the living world navigation: its navigation modifiers, its
/// navigation object and whether its nav rig override is on.
struct INavEntity
{
    // 0x82B20748
    virtual ~INavEntity()
    {
    }

    virtual void EvaluateNavModifiers() = 0;

    virtual unsigned int GetNumNavModifiers() const = 0;

    virtual LivingWorld::INavModifier &GetNavModifier(unsigned int index) = 0;

    virtual const LivingWorld::INavModifier &GetNavModifier(unsigned int index) const = 0;

    virtual bool IsNavRigOverrideEnabled() const = 0;

    virtual LivingWorld::INavigation *GetNavObject() const = 0;
};

/// UCOM interface of a living world pedestrian (Sk8::Pedestrian): its perception, intent suggestions
/// (by name, by intent packet), nav rig, position, active intent packet and turning limits.
struct IPedestrian : public INavEntity, public UCOM::IUnknown
{
    // 0x829B2DD8
    static const char *_IName()
    {
        return "IPedestrian";
    }

    // 0x829B2DE8
    static const char *(*_IHandle())()
    {
        return _IName;
    }

    // 0x82B27140
    // UCOM::IUnknown's destructor removes the interface from its object.
    virtual ~IPedestrian()
    {
    }

private:
    IPedestrian(const IPedestrian &);

protected:
    // 0x82B271D0
    // Registers the interface with owner under _IName.
    IPedestrian(UCOM::Object *owner)
        : UCOM::IUnknown(owner, _IName)
    {
    }

private:
    const IPedestrian &operator=(const IPedestrian &);

public:
    virtual AI::Perception *GetPerception() = 0;

    virtual const AI::Perception *GetPerception() const = 0;

    virtual void SuggestNextIntent(LivingWorld::cIntentGenPacket *packet) = 0;

    virtual void SuggestNextIntent(const char *intentName) = 0;

    virtual void SuggestNextIntent(Util::FastString<30> intentName) = 0;

    virtual const Pathogen::NavRig *GetNavRig() const = 0;

    virtual rw::math::vpu::Vector3 GetPosition() const = 0;

    virtual void ClearAllIntents() = 0;

    virtual const LivingWorld::cIntentGenPacketStage &GetActiveGenPacket() const = 0;

    virtual float GetMaxTurnRadius() const = 0;

    virtual void OnOverThresholdTurnRequired() = 0;

    virtual unsigned int GetTurnMask() const = 0;
};

} // namespace Sk8

#endif // INTERFACES_IPEDESTRIAN_H
