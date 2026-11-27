// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::HUDCmdTranslator: the "HUD" Apt command translator, which gives the HUD the number of bones the
/// skater broke and the medical bill screen its amount, injury levels, counts and costs.

#include "hudcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_tricks.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/common/bestate_medicalbill.h"
#include "generated/attribsys/classes/medical_bill.h"

/// Key of the medical_bill attribute collection (the same collection BackEndState_MedicalBill reads).
#define MEDICAL_BILL_COLLECTION_KEY 0xd7edbd362d7d2152ull

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the medical bill state).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *HUDCmdTranslator::psMethod_GetNumBonesBroken;
AptNativeFunction *HUDCmdTranslator::psMethod_GetMedicalBillAmount;
AptNativeFunction *HUDCmdTranslator::psMethod_GetMedicalBillInjuryLevel;
AptNativeFunction *HUDCmdTranslator::psMethod_GetMedicalBillInjuryCount;
AptNativeFunction *HUDCmdTranslator::psMethod_GetMedicalBillInjuryCost;
AptNativeFunction *HUDCmdTranslator::psMethod_GetMedicalBillFacePlantCost;
AptNativeFunction *HUDCmdTranslator::psMethod_GetMedicalBillOuchCost;
namespace {

cVarIntRef kiPBestStackYDifference("FE", "kiPBestStackYDifference", "Personal Best Stack Vertical Difference", 55, 0, 400, NULL);
cVarIntRef kiPBestYMoveStep("FE", "kiPBestYMoveStep", "Stack move step value", 55, 0, 400, NULL);

}

// 0x838067F0
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void HUDCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(GetNumBonesBroken);
    APT_REGISTER_METHOD(GetMedicalBillAmount);

    APT_REGISTER_METHOD(GetMedicalBillInjuryLevel);
    APT_REGISTER_METHOD(GetMedicalBillInjuryCount);
    APT_REGISTER_METHOD(GetMedicalBillInjuryCost);
    APT_REGISTER_METHOD(GetMedicalBillFacePlantCost);
    APT_REGISTER_METHOD(GetMedicalBillOuchCost);
}

// 0x83806980
/**
  \brief The number of bones the skater has broken.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The count as an integer.
*/
AptValue *HUDCmdTranslator::sMethod_GetNumBonesBroken(AptValue *pThis, int nParams)
{
    Sk8::BE::TricksBackEnd *tricksBackEnd = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
    return AptValueFactory::CreateInteger(tricksBackEnd->GetNumBonesBroken());
}

// 0x838069C0
/**
  \brief The medical bill amount: the medical_bill cost per bone times the number of bones broken.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The amount as an integer.
*/
AptValue *HUDCmdTranslator::sMethod_GetMedicalBillAmount(AptValue *pThis, int nParams)
{
    Attrib::Gen::medical_bill medBill(MEDICAL_BILL_COLLECTION_KEY, 0);
    Sk8::BE::TricksBackEnd *tricksBackEnd = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));
    int amount = medBill.cost_per_bone() * tricksBackEnd->GetNumBonesBroken();
    return AptValueFactory::CreateInteger(amount);
}

// 0x83806A50
/**
  \brief The injury level of one skeleton part on the medical bill.
  \param pThis    Unused.
  \param nParams  Unused; parameter 0 is the part index.
  \return         The part's eSkeletonDamageLevel as an integer.
*/
AptValue *HUDCmdTranslator::sMethod_GetMedicalBillInjuryLevel(AptValue *pThis, int nParams)
{
    Sk8::Physics::SkeletonData::PartIndex partIndex = static_cast<Sk8::Physics::SkeletonData::PartIndex>(GetIntParam(0));
    Sk8::BackEndState_MedicalBill *medicalBillBE = static_cast<Sk8::BackEndState_MedicalBill *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MedicalBill));
    int injury = medicalBillBE->GetPartInjuryLevel(partIndex);
    return AptValueFactory::CreateInteger(injury);
}

// 0x83806AA8
/**
  \brief The number of injuries of one damage level on the medical bill.
  \param pThis    Unused.
  \param nParams  Unused; parameter 0 is the eSkeletonDamageLevel.
  \return         The count as an integer.
*/
AptValue *HUDCmdTranslator::sMethod_GetMedicalBillInjuryCount(AptValue *pThis, int nParams)
{
    Sk8::Physics::eSkeletonDamageLevel injuryLevel = static_cast<Sk8::Physics::eSkeletonDamageLevel>(GetIntParam(0));
    Sk8::BackEndState_MedicalBill *medicalBillBE = static_cast<Sk8::BackEndState_MedicalBill *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MedicalBill));
    int count = medicalBillBE->GetInjuryCount(injuryLevel);
    return AptValueFactory::CreateInteger(count);
}

// 0x83806B00
/**
  \brief The cost of the injuries of one damage level on the medical bill.
  \param pThis    Unused.
  \param nParams  Unused; parameter 0 is the eSkeletonDamageLevel.
  \return         The cost as an integer.
*/
AptValue *HUDCmdTranslator::sMethod_GetMedicalBillInjuryCost(AptValue *pThis, int nParams)
{
    Sk8::Physics::eSkeletonDamageLevel injuryLevel = static_cast<Sk8::Physics::eSkeletonDamageLevel>(GetIntParam(0));
    Sk8::BackEndState_MedicalBill *medicalBillBE = static_cast<Sk8::BackEndState_MedicalBill *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MedicalBill));
    int cost = medicalBillBE->GetInjuryCost(injuryLevel);
    return AptValueFactory::CreateInteger(cost);
}

// 0x83806B58
/**
  \brief The face plant cost on the medical bill.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cost as an integer.
*/
AptValue *HUDCmdTranslator::sMethod_GetMedicalBillFacePlantCost(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_MedicalBill *medicalBillBE = static_cast<Sk8::BackEndState_MedicalBill *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MedicalBill));
    int cost = medicalBillBE->GetFacePlantCost();
    return AptValueFactory::CreateInteger(cost);
}

// 0x83806BA0
/**
  \brief The "ouch" (minor injury) cost on the medical bill.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The cost as an integer.
*/
AptValue *HUDCmdTranslator::sMethod_GetMedicalBillOuchCost(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_MedicalBill *medicalBillBE = static_cast<Sk8::BackEndState_MedicalBill *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_MedicalBill));
    int cost = medicalBillBE->GetOuchCost();
    return AptValueFactory::CreateInteger(cost);
}

} // namespace FE
} // namespace Sk8
