// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::TrickTutorialCmdTranslator: Apt command translator of the trick tutorial (trick lists with their inputs
/// and stats, perform-all-tricks demo, new trick name, visible list offset).

#include "tricktutorialcmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_tricks.h"
#include "be/bestates/bestate_manager.h"
#include "be/bestates/howtoplay/bestate_howtoplay_subscreen.h"
#include "be/bestates/tricktutorial/bestate_tricktutorial.h"
#include "xcore/impl/assert.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the HUD back-end states).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *TrickTutorialCmdTranslator::psMethod_GotoPrevious;
AptNativeFunction *TrickTutorialCmdTranslator::psMethod_GetTricks;
AptNativeFunction *TrickTutorialCmdTranslator::psMethod_PerformAllTricks;
AptNativeFunction *TrickTutorialCmdTranslator::psMethod_GetSubscreenIndex;
AptNativeFunction *TrickTutorialCmdTranslator::psMethod_SendNewTrickName;
AptNativeFunction *TrickTutorialCmdTranslator::psMethod_SetVisibleTricksOffset;
AptNativeFunction *TrickTutorialCmdTranslator::psMethod_IsInputEnabled;
AptNativeFunction *TrickTutorialCmdTranslator::psMethod_IsDifficultyLocked;

// 0x837EEA58
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void TrickTutorialCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GotoPrevious);
    APT_REGISTER_METHOD(GetTricks);
    APT_REGISTER_METHOD(PerformAllTricks);
    APT_REGISTER_METHOD(GetSubscreenIndex);
    APT_REGISTER_METHOD(SendNewTrickName);
    APT_REGISTER_METHOD(SetVisibleTricksOffset);
    APT_REGISTER_METHOD(IsInputEnabled);
    APT_REGISTER_METHOD(IsDifficultyLocked);
}

// 0x837EEC18
/**
  \brief Closes the trick tutorial.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *TrickTutorialCmdTranslator::sMethod_GotoPrevious(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_TrickTutorial *pTT = static_cast<Sk8::BackEndState_TrickTutorial *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TrickTutorial));
    pTT->PopSelf();
    return AptValueFactory::CreateUndefined();
}

// 0x837EEC58
/**
  \brief The tricks of a category and difficulty, each an object with its names, type, difficulty, description, attempt/success/wipeout counts, locked flag and the 7 button inputs (regular and goofy).
  \param pThis    Unused.
  \param nParams  Two: the category and the difficulty (parameters 0, 1).
  \return         An array of the trick objects.
*/
#line 56
AptValue *TrickTutorialCmdTranslator::sMethod_GetTricks(AptValue *pThis, int nParams)
{



































    int category = GetIntParam(0);
    int difficutly = GetIntParam(1);
    AptValue **aptValArray = NULL;
    AptValue *retval = NULL;

    eastl::vector<Sk8::BackEndState_TrickTutorial::sTrickDetail,eastl::allocator> trickList;
    trickList.clear();
    Sk8::BackEndState_TrickTutorial *pTT = static_cast<Sk8::BackEndState_TrickTutorial *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TrickTutorial));
    pTT->GetTrickDetails(category, difficutly, trickList);

    int count = trickList.size();

    aptValArray = new (kMemCategory_FE, "Returned-tricks", EA::Allocator::MEM_PERM) AptValue *[count];
    XCORE_ASSERT(aptValArray);

    for (int i = 0; i < count; ++i)
    {
        Sk8::BackEndState_TrickTutorial::sTrickDetail &trickDetail = trickList[i];
        aptValArray[i] = AptExtObject::CreateNewAptObject(16);
        // Counts and the locked flag go through the int overload.

        AddReturnParam(aptValArray[i], "trickName", trickDetail.name);
        AddReturnParam(aptValArray[i], "trickNameHAL", trickDetail.nameHal);
        AddReturnParam(aptValArray[i], "trickType", trickDetail.type);
        AddReturnParam(aptValArray[i], "trickDifficulty", trickDetail.difficulty);
        AddReturnParam(aptValArray[i], "trickDescription", trickDetail.descHal);
        AddReturnParam(aptValArray[i], "trickAttemptCount", static_cast<int>(trickDetail.attemptCount));
        AddReturnParam(aptValArray[i], "trickSuccessCount", static_cast<int>(trickDetail.successCount));
        AddReturnParam(aptValArray[i], "trickWipeoutCount", static_cast<int>(trickDetail.wipeoutCount));
        AddReturnParam(aptValArray[i], "trickLocked", static_cast<int>(trickDetail.locked));

        const Sk8::Score::ETrickInput *buttonInputs = trickDetail.inputs;

        AddReturnParam(aptValArray[i], "trickInput0", buttonInputs[0]);
        AddReturnParam(aptValArray[i], "trickInput1", buttonInputs[1]);
        AddReturnParam(aptValArray[i], "trickInput2", buttonInputs[2]);
        AddReturnParam(aptValArray[i], "trickInput3", buttonInputs[3]);
        AddReturnParam(aptValArray[i], "trickInput4", buttonInputs[4]);
        AddReturnParam(aptValArray[i], "trickInput5", buttonInputs[5]);
        AddReturnParam(aptValArray[i], "trickInput6", buttonInputs[6]);

        const Sk8::Score::ETrickInput *buttonInputsGoofy = trickDetail.inputsGoofy;

        AddReturnParam(aptValArray[i], "trickInputGoofy0", buttonInputsGoofy[0]);
        AddReturnParam(aptValArray[i], "trickInputGoofy1", buttonInputsGoofy[1]);
        AddReturnParam(aptValArray[i], "trickInputGoofy2", buttonInputsGoofy[2]);
        AddReturnParam(aptValArray[i], "trickInputGoofy3", buttonInputsGoofy[3]);
        AddReturnParam(aptValArray[i], "trickInputGoofy4", buttonInputsGoofy[4]);
        AddReturnParam(aptValArray[i], "trickInputGoofy5", buttonInputsGoofy[5]);
        AddReturnParam(aptValArray[i], "trickInputGoofy6", buttonInputsGoofy[6]);
    }

    trickList.clear();


















































































    if (aptValArray == NULL)
    {
        retval = AptValueFactory::CreateUndefined();
    }
    else
    {
        retval = AptValueFactory::CreateArray(count, aptValArray);
        delete[] aptValArray;
    }

    return retval;
}

// 0x837EF180
/**
  \brief Has the demo skater perform every trick of a type (0 flip, 1 grind, 2 grab) up to a difficulty.
  \param pThis    Unused.
  \param nParams  Two: the type index and the difficulty (parameters 0, 1).
  \return         Undefined.
*/
AptValue *TrickTutorialCmdTranslator::sMethod_PerformAllTricks(AptValue *pThis, int nParams)
{
    Sk8::Score::ETrickType selectedType = Sk8::Score::eTrickTypeNone;

    switch (GetIntParam(0))
    {
    case 0:
        selectedType = Sk8::Score::eTrickTypeFlip;
        break;

    case 1:
        selectedType = Sk8::Score::eTrickTypeGrind;
        break;

    case 2:
        selectedType = Sk8::Score::eTrickTypeGrab;
        break;
    }





    int parm1 = GetIntParam(1);
    Sk8::Score::ETrickDifficulty selectedDifficulty = static_cast<Sk8::Score::ETrickDifficulty>(parm1);
    if (selectedDifficulty > Sk8::Score::eTrickDifficultyNone)
        selectedDifficulty = Sk8::Score::eTrickDifficultyNone;

    Sk8::BE::TricksBackEnd *tricksBackend = static_cast<Sk8::BE::TricksBackEnd *>(Sk8::BE::BackEndManager::GetInterface(Sk8::BE::BE_MODULE_TRICKS));

    tricksBackend->PerformAllTricks(selectedType, selectedDifficulty);

    return AptValueFactory::CreateUndefined();
}

// 0x837EF250
/**
  \brief The how-to-play subscreen shown.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The index as an integer.
*/
AptValue *TrickTutorialCmdTranslator::sMethod_GetSubscreenIndex(AptValue *pThis, int nParams)
{
    Sk8::StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    const Sk8::BackEndState_HowToPlaySubscreen *beSubscreen = static_cast<const Sk8::BackEndState_HowToPlaySubscreen *>(be.GetBackEndState(eSk8HUDState_HowToPlaySubscreen));

    return AptValueFactory::CreateInteger(beSubscreen->GetSubscreenIndex());
}

// 0x837EF298
/**
  \brief Passes the name of the trick just learned to the tutorial state.
  \param pThis    Unused.
  \param nParams  One: the trick name (parameter 0).
  \return         Undefined.
*/
AptValue *TrickTutorialCmdTranslator::sMethod_SendNewTrickName(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_TrickTutorial *pTT = static_cast<Sk8::BackEndState_TrickTutorial *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TrickTutorial));
    eastl::basic_string<char,eastl::allocator> trickName(GetStringParam(0));

    pTT->SetNewTrickName(trickName.c_str());

    return AptValueFactory::CreateUndefined();
}

// 0x837EF308
/**
  \brief Sets the first trick the list shows.
  \param pThis    Unused.
  \param nParams  One: the offset (parameter 0).
  \return         Undefined.
*/
AptValue *TrickTutorialCmdTranslator::sMethod_SetVisibleTricksOffset(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_TrickTutorial *pTT = static_cast<Sk8::BackEndState_TrickTutorial *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TrickTutorial));

    int offset = GetIntParam(0);

    pTT->SetVisibleTricksOffset(offset);

    return AptValueFactory::CreateUndefined();
}

// 0x837EF358
/**
  \brief Whether the tutorial takes input.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         A boolean.
*/
AptValue *TrickTutorialCmdTranslator::sMethod_IsInputEnabled(AptValue *pThis, int nParams)
{
    Sk8::BackEndState_TrickTutorial *pTT = static_cast<Sk8::BackEndState_TrickTutorial *>(TheStateManagerBackEnd::Instance().GetBackEndState(eSk8HUDState_TrickTutorial));

    return AptValueFactory::CreateBoolean(pTT->IsInputEnabled());
}

// 0x837EF398
/**
  \brief Whether a difficulty is locked: never in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         false.
*/
AptValue *TrickTutorialCmdTranslator::sMethod_IsDifficultyLocked(AptValue *pThis, int nParams)
{























    return AptValueFactory::CreateBoolean(false);
}

} // namespace FE
} // namespace Sk8
