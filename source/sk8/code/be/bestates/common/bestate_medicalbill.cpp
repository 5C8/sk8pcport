// (c) Electronic Arts. All Rights Reserved.

/// \file
/// Sk8::BackEndState_MedicalBill: injury report and medical bill shown after a bail.

#include "bestate_medicalbill.h"

#include "audio/audiosystem.h"
#include "be/be_stats.h"
#include "be/bestates/bestate_manager.h"
#include "challenge/sk8challengesystem.h"
#include "entity/actor.h"
#include "generated/attribsys/classes/medical_bill.h"
#include "generated/eventsys/messages/cmsghudyes.h"
#include "physics/output/data/physout.h"
#include "physics/output/data/physout_collision.h"
#include "recipes/marqueeskaterloader.h"

#include <string.h>

// Attrib collection key of the medical_bill instance that holds the injury costs.
#define MEDICAL_BILL_COLLECTION_KEY 0xd7edbd362d7d2152ull

namespace Sk8 {

const int BackEndState_MedicalBill::kBreaksToUnlockDemBonez = 3;

enum
{
    // Camera man speech lines played with the injury report.
    kSpeech_MedicalBill = 816,
    kSpeech_MedicalBillFacePlant = 817,
    kSpeech_MedicalBillOuch = 820
};

// 0x838A5BF0
BackEndState_MedicalBill::BackEndState_MedicalBill()
: mIsHallofMeatChallenge(false)
{
}

// 0x838A5C38
/**
  \brief Clears the damage of every skeleton part, builds the injury report and opens the medical bill screen.
*/
void BackEndState_MedicalBill::OnEnter()
{
    for (Physics::SkeletonData::PartIndex index = Physics::SkeletonData::FIRST_PART_INDEX;
         index < Physics::SkeletonData::NUM_PART_INDEX;
         ++index)
    {
        mSkeletonDamage[index] = Physics::eDAMAGELEVEL_FINE;
    }

    mIsFacePlant = false;
    mIsOuch = false;
    mTotalCost = 0;
    InjuryReport();
    OpenScreen(FE::eSk8FEScreenState_MedicalBill, NULL);
}

// 0x838A5CE0
void BackEndState_MedicalBill::OnLeave()
{
    mIsHallofMeatChallenge = false;
    CloseScreen(false);
}

// 0x838A5D28
/**
  \brief Accept closes the bill: in the Hall of Meat challenge it tells the challenge system and pops
         the state, otherwise it shows the unlock overlay when Dem Bones has just been unlocked.
  \param ScreenId    Screen that received the input (unused).
  \param keycode     The Apt input (FE::eAptInput).
  \param controller  Controller port (unused).
  \return            false: the input is never consumed.
*/
bool BackEndState_MedicalBill::ReceiveInput(int ScreenId, int keycode, int controller)
{
    if (keycode == FE::eAptInput_AptNext)
    {
        if (mIsHallofMeatChallenge)
        {
            cMsgHUDYes msg;
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
                .GetChallengeSys().GetBroadcaster().SendMsg(msg);
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        }
        else if (UpdateDemBonezNewUnlocked())
        {
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance()
                .SetState(FE::eSk8HUDState_UnlockOverlay, -1);
        }
        else
        {
            SingletonHolder<StateManagerBackEnd, DynamicMemorySingletonTypeTraits<StateManagerBackEnd> >::Instance().PopState();
        }
    }

    return false;
}

// 0x838A5DE8
void BackEndState_MedicalBill::OnMenuSelect(int menuId, int index, const char *pItemText)
{
}

// 0x838A5E00
/**
  \brief Reads the local skater's skeleton damage from the last bail, records it in the stats back
         end (injuries, bones broken, head and groin hits, personal best), plays the camera man's
         line and works out the total cost.
*/
void BackEndState_MedicalBill::InjuryReport()
{
    Actor *actor = SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
        .GetSkaterManager().FindByIndex(
            SingletonHolder<Simulation, ThreadProtectedSingletonTraits<DynamicMemorySingletonTypeTraits<Simulation> > >::Get()
                .GetSkaterManager().GetLocalIndex());
    Physics::SkeletonCollisionInfo info = actor->GetPhysOut()->GetCollision()->GetSkeletonCollisionInfo();
    BE::StatsBackEnd *statsBE = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));

    for (Physics::SkeletonData::PartIndex index = Physics::SkeletonData::FIRST_PART_INDEX;
         index < Physics::SkeletonData::NUM_PART_INDEX;
         ++index)
    {
        if (mSkeletonDamage[index] == Physics::eDAMAGELEVEL_FINE)
        {
            mSkeletonDamage[index] = info.GetPartDamageLevel(index);

            // A broken spine bone breaks the whole spine.
            if (mSkeletonDamage[index] == Physics::eDAMAGELEVEL_BROKEN
                && (index == Physics::SkeletonData::PART_SPINE3 || index == Physics::SkeletonData::PART_SPINE2
                    || index == Physics::SkeletonData::PART_SPINE1 || index == Physics::SkeletonData::PART_SPINE))
            {
                mSkeletonDamage[Physics::SkeletonData::PART_SPINE3] = Physics::eDAMAGELEVEL_BROKEN;
                mSkeletonDamage[Physics::SkeletonData::PART_SPINE2] = Physics::eDAMAGELEVEL_BROKEN;
                mSkeletonDamage[Physics::SkeletonData::PART_SPINE1] = Physics::eDAMAGELEVEL_BROKEN;
                mSkeletonDamage[Physics::SkeletonData::PART_SPINE] = Physics::eDAMAGELEVEL_BROKEN;
            }
        }

        if (index == Physics::SkeletonData::PART_NECK1 && mSkeletonDamage[index] == Physics::eDAMAGELEVEL_BROKEN)
            mIsFacePlant = info.HasFaceContacted();
        if (index == Physics::SkeletonData::PART_HIPS && mSkeletonDamage[index] == Physics::eDAMAGELEVEL_BROKEN)
            mIsOuch = info.HasGroinContacted();
#line 125
        XCORE_PRINT("FE", "Head damage = %d, info.HasFaceContacted() = %d, mIsFacePlant = %d\n", mSkeletonDamage[Physics::SkeletonData::PART_NECK1], info.HasFaceContacted(), mIsFacePlant);
        XCORE_PRINT("FE", "HIP damage = %d, info.HasGroinContacted() = %d, mOuch = %d\n", mSkeletonDamage[Physics::SkeletonData::PART_HIPS], info.HasGroinContacted(), mIsOuch);
    }

    for (Physics::SkeletonData::PartIndex index = Physics::SkeletonData::FIRST_PART_INDEX;
         index < Physics::SkeletonData::NUM_PART_INDEX;
         ++index)
    {
        statsBE->UpdateInjury(static_cast<BE::StatsBackEnd::eSkeletonParts>(index), mSkeletonDamage[index], 1.0f);
    }

    BE::StatsBackEnd *pStatsBE = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));
    pStatsBE->UpdateStats(BE::StatsBackEnd::eStatistic_Injury_Total_Bones_Broken, GetInjuryCount(Physics::eDAMAGELEVEL_BROKEN), false);
    if (mSkeletonDamage[Physics::SkeletonData::PART_NECK1] != Physics::eDAMAGELEVEL_FINE)
        pStatsBE->UpdateStats(BE::StatsBackEnd::eStatistic_Head_Hit, 1.0f, false);
    if (mSkeletonDamage[Physics::SkeletonData::PART_HIPS] != Physics::eDAMAGELEVEL_FINE)
        pStatsBE->UpdateStats(BE::StatsBackEnd::eStatistic_Groin_Hit, 1.0f, false);
    pStatsBE->UpdatePersonalBests(BE::StatsBackEnd::ePersonalBests_Most_Broken_Bones, GetInjuryCount(Physics::eDAMAGELEVEL_BROKEN));
    pStatsBE->RecordPersonalBests(BE::StatsBackEnd::ePersonalBests_Most_Broken_Bones);

    // The groin line wins over the face plant line.
    int eventid = kSpeech_MedicalBill;
    if (GetOuchCost() > 0)
        eventid = kSpeech_MedicalBillOuch;
    else if (GetFacePlantCost() > 0)
        eventid = kSpeech_MedicalBillFacePlant;
    SingletonHolder<Audio::AudioSystem, DynamicMemorySingletonTypeTraits<Audio::AudioSystem> >::Get()
        .PlayMissionSpeech(Audio::eSk8Character_CameraMan, eventid, 0);

    for (int i = 0; i < BE::StatsBackEnd::eSkeletonPart_Total; ++i)
    {
        int bruiseCount = statsBE->GetInjuryCount(static_cast<BE::StatsBackEnd::eSkeletonParts>(i), Physics::eDAMAGELEVEL_BRUISED);
        int sprainCount = statsBE->GetInjuryCount(static_cast<BE::StatsBackEnd::eSkeletonParts>(i), Physics::eDAMAGELEVEL_SPRAINED);
        int breakCount = statsBE->GetInjuryCount(static_cast<BE::StatsBackEnd::eSkeletonParts>(i), Physics::eDAMAGELEVEL_BROKEN);
#line 183
        XCORE_PRINT("FE", "PART %d - CURRENT DAMAGE LEVEL = %d, TOTAL BRUISE COUNT = %d, TOTAL SPRAIN COUNT = %d, TOTAL BREAK COUNT = %d\n", i, mSkeletonDamage[i], bruiseCount, sprainCount, breakCount);
    }

    mTotalCost = GetInjuryCost(Physics::eDAMAGELEVEL_SPRAINED) + GetInjuryCost(Physics::eDAMAGELEVEL_BRUISED)
        + GetInjuryCost(Physics::eDAMAGELEVEL_BROKEN) + GetFacePlantCost() + GetOuchCost();

    for (int i = 0; i <= Physics::eDAMAGELEVEL_BROKEN; ++i)
    {
        switch (i)
        {
        case Physics::eDAMAGELEVEL_SPRAINED:
#line 196
            XCORE_PRINT("FE", "SPRAINED INJURY COST = %d\n", GetInjuryCost(Physics::eDAMAGELEVEL_SPRAINED));
            break;
        case Physics::eDAMAGELEVEL_BRUISED:
            XCORE_PRINT("FE", "BRUISED INJURY COST = %d\n", GetInjuryCost(Physics::eDAMAGELEVEL_BRUISED));
            break;
        case Physics::eDAMAGELEVEL_BROKEN:
            XCORE_PRINT("FE", "BROKEN INJURY COST = %d\n", GetInjuryCost(Physics::eDAMAGELEVEL_BROKEN));
            break;
        }
    }
}

// 0x838A6420
Physics::eSkeletonDamageLevel BackEndState_MedicalBill::GetPartInjuryLevel(Physics::SkeletonData::PartIndex index)
{
#line 214
    XCORE_ASSERT(index < Physics::SkeletonData::NUM_PART_INDEX);
    return mSkeletonDamage[index];
}

// 0x838A6480
/**
  \brief Counts the skeleton parts at the given damage level, ignored parts left out.
*/
int BackEndState_MedicalBill::GetInjuryCount(Physics::eSkeletonDamageLevel damageLevel)
{
#line 221
    XCORE_ASSERT(damageLevel <= Physics::eDAMAGELEVEL_BROKEN);
    int count = 0;
    for (int i = 0; i < Physics::SkeletonData::NUM_PART_INDEX; ++i)
    {
        Physics::SkeletonData::PartIndex pi = static_cast<Physics::SkeletonData::PartIndex>(i);
        if (mSkeletonDamage[i] == damageLevel && !IsPartIgnored(pi))
            ++count;
    }

    return count;
}

// 0x838A6550
/**
  \brief Cost of the parts at the given damage level: the level's base cost times each part's multiplier.
*/
int BackEndState_MedicalBill::GetInjuryCost(Physics::eSkeletonDamageLevel damageLevel)
{
#line 241
    XCORE_ASSERT(damageLevel <= Physics::eDAMAGELEVEL_BROKEN);
    int cost = 0;
    Attrib::Gen::medical_bill medBill(MEDICAL_BILL_COLLECTION_KEY, 0);
    int baseCost = GetInjuryBaseCost(damageLevel);
    for (int i = 0; i < Physics::SkeletonData::NUM_PART_INDEX; ++i)
    {
        Physics::SkeletonData::PartIndex pi = static_cast<Physics::SkeletonData::PartIndex>(i);
        if (mSkeletonDamage[i] == damageLevel && !IsPartIgnored(pi))
            cost += baseCost * GetCostMultiplier(pi);
    }

    return cost;
}

// 0x838A6670
/**
  \brief Parts left out of the bill: the board root, neck, shoulders and toes.
*/
bool BackEndState_MedicalBill::IsPartIgnored(Physics::SkeletonData::PartIndex index)
{
    return index == Physics::SkeletonData::PART_SKATEBOARD_ROOT
        || index == Physics::SkeletonData::PART_NECK
        || index == Physics::SkeletonData::PART_LEFTSHOULDER
        || index == Physics::SkeletonData::PART_RIGHTSHOULDER
        || index == Physics::SkeletonData::PART_LEFTTOEBASE
        || index == Physics::SkeletonData::PART_RIGHTTOEBASE;
}

// 0x838A66E0
/**
  \brief Cost multiplier of a part: head and hips 3, spine 2, arms and legs 1, the rest 0.
*/
int BackEndState_MedicalBill::GetCostMultiplier(Physics::SkeletonData::PartIndex index)
{
#line 274
    XCORE_ASSERT(index < Physics::SkeletonData::NUM_PART_INDEX);
    switch (index)
    {
    case Physics::SkeletonData::PART_NECK1:
    case Physics::SkeletonData::PART_HIPS:
        return 3;
    case Physics::SkeletonData::PART_SPINE3:
    case Physics::SkeletonData::PART_SPINE2:
    case Physics::SkeletonData::PART_SPINE1:
    case Physics::SkeletonData::PART_SPINE:
        return 2;
    case Physics::SkeletonData::PART_LEFTHAND:
    case Physics::SkeletonData::PART_LEFTFOREARM:
    case Physics::SkeletonData::PART_LEFTARM:
    case Physics::SkeletonData::PART_RIGHTHAND:
    case Physics::SkeletonData::PART_RIGHTFOREARM:
    case Physics::SkeletonData::PART_RIGHTARM:
    case Physics::SkeletonData::PART_LEFTFOOT:
    case Physics::SkeletonData::PART_LEFTLEG:
    case Physics::SkeletonData::PART_LEFTUPLEG:
    case Physics::SkeletonData::PART_RIGHTFOOT:
    case Physics::SkeletonData::PART_RIGHTLEG:
    case Physics::SkeletonData::PART_RIGHTUPLEG:
        return 1;
    default:
        return 0;
    }
}

// 0x838A67E0
/**
  \brief Base cost of one injury at the given damage level, from the medical_bill attributes.
*/
int BackEndState_MedicalBill::GetInjuryBaseCost(Physics::eSkeletonDamageLevel damageLevel)
{
#line 310
    XCORE_ASSERT(damageLevel <= Physics::eDAMAGELEVEL_BROKEN);
    Attrib::Gen::medical_bill medBill(MEDICAL_BILL_COLLECTION_KEY, 0);
    switch (damageLevel)
    {
    case Physics::eDAMAGELEVEL_BRUISED:
        return medBill.cost_per_bruise();
    case Physics::eDAMAGELEVEL_SPRAINED:
        return medBill.cost_per_sprain();
    case Physics::eDAMAGELEVEL_BROKEN:
        return medBill.cost_per_broken_bone();
    default:
        return 0;
    }
}

// 0x838A6900
int BackEndState_MedicalBill::GetFacePlantCost()
{
    if (!mIsFacePlant)
        return 0;
    Attrib::Gen::medical_bill medBill(MEDICAL_BILL_COLLECTION_KEY, 0);
    return medBill.cost_faceplant();
}

// 0x838A6978
int BackEndState_MedicalBill::GetOuchCost()
{
    if (!mIsOuch)
        return 0;
    Attrib::Gen::medical_bill medBill(MEDICAL_BILL_COLLECTION_KEY, 0);
    return medBill.cost_ouch();
}

// 0x838A69F0
/**
  \brief Unlocks Dem Bones once every part that counts has been broken kBreaksToUnlockDemBonez times.
  \return  true when he was unlocked by this call.
*/
bool BackEndState_MedicalBill::UpdateDemBonezNewUnlocked()
{
    BE::UnlockablesBackEnd *unlockBackEnd = static_cast<BE::UnlockablesBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_UNLOCKABLES));
    char name[64];
    Schema::MarqueeSkaterLoader::GetSkaterName(name, sizeof(name), Schema::eMarqueeRecipe_dem_bones);
    if (unlockBackEnd->IsUnlocked(BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, BE::UnlockablesBackEnd::GetStringHash(name)))
        return false;

    bool newUnlocked = true;
    BE::StatsBackEnd *statsBE = static_cast<BE::StatsBackEnd *>(BE::BackEndManager::GetInterface(BE::BE_MODULE_STATS));
    for (int i = 0; i < Physics::SkeletonData::NUM_PART_INDEX; ++i)
    {
        if (!IsPartIgnored(static_cast<Physics::SkeletonData::PartIndex>(i))
            && statsBE->GetInjuryCount(static_cast<BE::StatsBackEnd::eSkeletonParts>(i), Physics::eDAMAGELEVEL_BROKEN) < kBreaksToUnlockDemBonez)
        {
            newUnlocked = false;
            break;
        }
    }

    if (newUnlocked)
        unlockBackEnd->Unlock(BE::UnlockablesBackEnd::eUNLOCK_CHARACTERS, BE::UnlockablesBackEnd::GetStringHash(name));

    return newUnlocked;
}

} // namespace Sk8
