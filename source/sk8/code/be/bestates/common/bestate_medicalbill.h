// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MedicalBill: back-end state of the post-bail medical bill (injury report) screen.

#ifndef BE_BESTATES_COMMON_BESTATE_MEDICALBILL_H
#define BE_BESTATES_COMMON_BESTATE_MEDICALBILL_H

#if defined _MSC_VER
    #pragma once
#endif

#include "be/bestates/bestate.h"
#include "physics/physdata.h"
#include "physics/skeleton/physicsskeletondata.h"

namespace Sk8 {

/// Back-end state for the medical bill screen shown after a bail: lists the skater's injuries per
/// skeleton part with their costs (face plant and "ouch" extras), also used by the Hall of Meat challenge.
class BackEndState_MedicalBill : public BackEndState
{
    Physics::eSkeletonDamageLevel mSkeletonDamage[24];
    int mTotalCost;
    bool mIsHallofMeatChallenge;
    bool mIsFacePlant;
    bool mIsOuch;
    static const int kBreaksToUnlockDemBonez;

public:
    BackEndState_MedicalBill();

    virtual void OnEnter();

    virtual void OnLeave();

    virtual bool ReceiveInput(int ScreenId, int keycode, int controller);

    virtual void OnMenuSelect(int menuId, int index, const char *pItemText);

    void InjuryReport();

    Physics::eSkeletonDamageLevel GetPartInjuryLevel(Physics::SkeletonData::PartIndex index);

    int GetInjuryCount(Physics::eSkeletonDamageLevel damageLevel);

    int GetInjuryCost(Physics::eSkeletonDamageLevel damageLevel);

    int GetFacePlantCost();

    int GetOuchCost();

    bool IsPartIgnored(Physics::SkeletonData::PartIndex index);

    void SetIsHallOfMeatChallenge(bool flag)
    {
        mIsHallofMeatChallenge = flag;
    }

private:
    int GetCostMultiplier(Physics::SkeletonData::PartIndex index);

    int GetInjuryBaseCost(Physics::eSkeletonDamageLevel damageLevel);

    bool UpdateDemBonezNewUnlocked();
};

} // namespace Sk8

#endif // BE_BESTATES_COMMON_BESTATE_MEDICALBILL_H
