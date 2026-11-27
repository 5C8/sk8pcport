// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::TrickDisplayCmdTranslator: the "Tricks" Apt command translator, which gives the HUD trick display the
/// current trick (name, stance, wipeout), the sequence, momentum and line scores, the line timer and the trick gesture.

#include "trickdisplaycmdtranslator.h"

#include "aptvaluefactory.h"
#include "be/be_tricks.h"
#include "be/missions/be_tutorialmission.h"
#include "fe/fe.h"
#include "score/trickscoringsettings.h"

// The #line directives put each function on its PDB lines, so the assert passes the binary's __LINE__.

namespace Sk8 {
namespace FE {

/// The front-end manager singleton (owner of the trick display manager).
typedef SingletonHolder<FrontEndManager, DynamicMemorySingletonTypeTraits<FrontEndManager> > TheFrontEndManager;

AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetCurrentTrickStance;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetCurrentTrickMetrics;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetCurrentSequenceScore;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetFormattedCurrentSequenceScore;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetMomentumScore;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetLineScore;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetLineTimeRemaining;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetSequenceMultiplier;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetGestureString;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetLineTimerFirstThreshold;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetLineTimerSecondThreshold;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetLineTimerThirdThreshold;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetMomentumMaxPoints;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetLineTimerMaxPoints;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetLineTimerPoints;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_GetFormatLineScore;
AptNativeFunction *TrickDisplayCmdTranslator::psMethod_IsSketchyLanding;

// 0x837CBB68
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
#line 12
void TrickDisplayCmdTranslator::Initialize()
{

    APT_REGISTER_METHOD(GetCurrentTrickMetrics);
    APT_REGISTER_METHOD(GetCurrentTrickStance);
    APT_REGISTER_METHOD(GetCurrentSequenceScore);
    APT_REGISTER_METHOD(GetFormattedCurrentSequenceScore);
    APT_REGISTER_METHOD(GetMomentumScore);
    APT_REGISTER_METHOD(GetLineScore);
    APT_REGISTER_METHOD(GetGestureString);
    APT_REGISTER_METHOD(GetLineTimeRemaining);
    APT_REGISTER_METHOD(GetSequenceMultiplier);
    APT_REGISTER_METHOD(GetLineTimerFirstThreshold);
    APT_REGISTER_METHOD(GetLineTimerSecondThreshold);
    APT_REGISTER_METHOD(GetLineTimerThirdThreshold);
    APT_REGISTER_METHOD(GetMomentumMaxPoints);
    APT_REGISTER_METHOD(GetLineTimerMaxPoints);
    APT_REGISTER_METHOD(GetLineTimerPoints);
    APT_REGISTER_METHOD(GetFormatLineScore);
    APT_REGISTER_METHOD(IsSketchyLanding);

}

// 0x837CBF00
/**
  \brief The current trick's stance flags.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array: switch stance (not regular), fakie, and whether the stance display may update.
*/
#line 36
AptValue *TrickDisplayCmdTranslator::sMethod_GetCurrentTrickStance(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Get();
    TrickDisplayManager &tdm = fe.GetTrickDisplayManager();

    AptValue *retval = NULL;
    const int numArrayItems = 3;
    AptValue **metricsArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numArrayItems];

    metricsArray[0] = AptValueFactory::CreateBoolean(tdm.GetCurrentStance() != BE::eTrickStance_Regular);


    metricsArray[1] = AptValueFactory::CreateBoolean(tdm.GetIsFakie());


    metricsArray[2] = AptValueFactory::CreateBoolean(tdm.CanUpdateStance());

    retval = AptValueFactory::CreateArray(numArrayItems, metricsArray);
    delete[] metricsArray;
    return retval;
}

// 0x837CBFE8
/**
  \brief The current trick's display metrics.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         An array: trick name, switch stance (not regular), fakie, wipeout, and whether it is a new trick.
*/
#line 59
AptValue *TrickDisplayCmdTranslator::sMethod_GetCurrentTrickMetrics(AptValue *pThis, int nParams)
{
    FrontEndManager &fe = TheFrontEndManager::Get();
    TrickDisplayManager &tdm = fe.GetTrickDisplayManager();

    AptValue *retval = NULL;
    const int numArrayItems = 5;
    AptValue **metricsArray = new (kMemCategory_FE, "Apt-Param", EA::Allocator::MEM_PERM) AptValue *[numArrayItems];

    metricsArray[0] = AptValueFactory::CreateString(tdm.GetCurrentTrickName());
    metricsArray[1] = AptValueFactory::CreateBoolean(tdm.GetCurrentStance() != BE::eTrickStance_Regular);
    metricsArray[2] = AptValueFactory::CreateBoolean(tdm.GetIsFakie());
    metricsArray[3] = AptValueFactory::CreateBoolean(tdm.GetWipeout());
    metricsArray[4] = AptValueFactory::CreateBoolean(tdm.GetIsNewTrick());

    // The PDB lines skip from 87 to 156 here: the original had about 70 lines in between that emitted no code.
    retval = AptValueFactory::CreateArray(numArrayItems, metricsArray);
    delete[] metricsArray;
    return retval;
}

// 0x837CC0F8
/**
  \brief The current trick sequence's score.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The score as an integer.
*/
#line 162
AptValue *TrickDisplayCmdTranslator::sMethod_GetCurrentSequenceScore(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger(pTrickBE->GetSequenceScore());
}

// 0x837CC138
/**
  \brief The current trick sequence's score, formatted for the locale.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The formatted score as a string.
*/
#line 169
AptValue *TrickDisplayCmdTranslator::sMethod_GetFormattedCurrentSequenceScore(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    char buf[16];
    EA::Localizer::LocalizerManager::FormatNumber(buf, pTrickBE->GetSequenceScore(), true);
    return AptValueFactory::CreateString(buf);
}

// 0x837CC188
/**
  \brief The current momentum score.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The score as an integer.
*/
#line 179
AptValue *TrickDisplayCmdTranslator::sMethod_GetMomentumScore(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger(pTrickBE->GetMomentumScore());
}

// 0x837CC1C8
/**
  \brief The current line score.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The score as an integer.
*/
#line 186
AptValue *TrickDisplayCmdTranslator::sMethod_GetLineScore(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger(pTrickBE->GetLineScore());
}

// 0x837CC208
/**
  \brief The time left on the line timer.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The time, truncated to an integer.
*/
#line 193
AptValue *TrickDisplayCmdTranslator::sMethod_GetLineTimeRemaining(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger((int)pTrickBE->GetLineTimeLeft());
}

// 0x837CC258
/**
  \brief The current sequence score multiplier as display text.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         "x1.5", "x2" or "x3" for those multipliers, else "x1".
*/
#line 201
AptValue *TrickDisplayCmdTranslator::sMethod_GetSequenceMultiplier(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);

    float mult = pTrickBE->GetSequenceScoreMultiplier();


    if (mult == 1.5f)
    {
        return AptValueFactory::CreateString("x1.5");
    }
    else if (mult == 2.0f)
    {
        return AptValueFactory::CreateString("x2");
    }
    else if (mult == 3.0f)
    {
        return AptValueFactory::CreateString("x3");
    }

    return AptValueFactory::CreateString("x1");
}

// 0x837CC320
/**
  \brief The controller gesture text of a trick, from the tutorial gesture table.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is the trick index.
  \return         The gesture's Xenon text as a string.
*/
#line 226
AptValue *TrickDisplayCmdTranslator::sMethod_GetGestureString(AptValue *pThis, int nParams)
{
    int trickindex = GetIntParam(0);

    Score::TrickScoringSettings scoreItem(trickindex);
    BE::eSk8ControllerGesture gesture = scoreItem.GetTrickGesture();

    // The binary's assert text names the BE enumerator unqualified, so the original saw it through a using.
    using BE::eSk8ControllerGesture_Max;

    XCORE_ASSERT(gesture>= 0 && gesture < eSk8ControllerGesture_Max);

    return AptValueFactory::CreateString(BE::gTutorialControllerGestureInfo[gesture].mpXenon);
}

// 0x837CC3C8
/**
  \brief The line timer's first threshold.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The threshold, truncated to an integer.
*/
#line 245
AptValue *TrickDisplayCmdTranslator::sMethod_GetLineTimerFirstThreshold(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger((int)pTrickBE->GetLineTimerFirstThreshold());
}

// 0x837CC418
/**
  \brief The line timer's second threshold.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The threshold, truncated to an integer.
*/
#line 253
AptValue *TrickDisplayCmdTranslator::sMethod_GetLineTimerSecondThreshold(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger((int)pTrickBE->GetLineTimerSecondThreshold());
}

// 0x837CC468
/**
  \brief The line timer's third threshold.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The threshold, truncated to an integer.
*/
#line 261
AptValue *TrickDisplayCmdTranslator::sMethod_GetLineTimerThirdThreshold(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger((int)pTrickBE->GetLineTimerThirdThreshold());
}

// 0x837CC4B8
/**
  \brief The most points momentum can give.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The points as an integer.
*/
#line 269
AptValue *TrickDisplayCmdTranslator::sMethod_GetMomentumMaxPoints(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger(pTrickBE->GetMomentumMaxPoints());
}

// 0x837CC4F8
/**
  \brief The most points the line timer can give.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The points as an integer.
*/
#line 276
AptValue *TrickDisplayCmdTranslator::sMethod_GetLineTimerMaxPoints(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger(pTrickBE->GetLineTimerMaxPoints());
}

// 0x837CC538
/**
  \brief The line timer's current points.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The points as an integer.
*/
#line 283
AptValue *TrickDisplayCmdTranslator::sMethod_GetLineTimerPoints(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateInteger(pTrickBE->GetLineTimerPoints());
}

// 0x837CC578
/**
  \brief The current line score, formatted for the locale.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The formatted score as a string.
*/
#line 290
AptValue *TrickDisplayCmdTranslator::sMethod_GetFormatLineScore(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    char buf[16];
    EA::Localizer::LocalizerManager::FormatNumber(buf, pTrickBE->GetLineScore(), true);
    return AptValueFactory::CreateString(buf);
}

// 0x837CC5C8
/**
  \brief Whether the current sequence's landing was sketchy.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         The sketchy flag as a boolean.
*/
#line 298
AptValue *TrickDisplayCmdTranslator::sMethod_IsSketchyLanding(AptValue *pThis, int nParams)
{
    BE::TricksBackEnd *pTrickBE = (BE::TricksBackEnd *)BE::BackEndManager::GetInterface(BE::BE_MODULE_TRICKS);
    return AptValueFactory::CreateBoolean(pTrickBE->GetSequenceSketchy());
}

} // namespace FE
} // namespace Sk8
