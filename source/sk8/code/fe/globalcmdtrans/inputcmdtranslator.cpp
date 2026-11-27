// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::InputCmdTranslator: the "Input" Apt command translator. Only EnableInput does anything in this build
/// (it locks or unlocks the back end's input); the controller functions are empty stubs or assert as not
/// implemented.

#include "inputcmdtranslator.h"

#include "be/bestates/bestate_manager.h"

namespace Sk8 {
namespace FE {

/// The back-end state manager singleton (owner of the input lock).
typedef SingletonHolder<Sk8::StateManagerBackEnd, DynamicMemorySingletonTypeTraits<Sk8::StateManagerBackEnd> > TheStateManagerBackEnd;

AptNativeFunction *InputCmdTranslator::psMethod_SetControllerEnable;
AptNativeFunction *InputCmdTranslator::psMethod_SetLockedController;
AptNativeFunction *InputCmdTranslator::psMethod_GetLockedController;
AptNativeFunction *InputCmdTranslator::psMethod_GetUnPluggedControllerID;
AptNativeFunction *InputCmdTranslator::psMethod_MapPlayerToController;
AptNativeFunction *InputCmdTranslator::psMethod_PushInputState;
AptNativeFunction *InputCmdTranslator::psMethod_PopInputState;
AptNativeFunction *InputCmdTranslator::psMethod_enableUnplugged;
AptNativeFunction *InputCmdTranslator::psMethod_EnableInput;

// 0x837BF748
/**
  \brief Creates the translator's native functions and registers each one under its ActionScript name.
*/
void InputCmdTranslator::Initialize()
{
    APT_REGISTER_METHOD(SetControllerEnable);
    APT_REGISTER_METHOD(SetLockedController);
    APT_REGISTER_METHOD(GetLockedController);
    APT_REGISTER_METHOD(GetUnPluggedControllerID);
    APT_REGISTER_METHOD(MapPlayerToController);
    APT_REGISTER_METHOD(PushInputState);
    APT_REGISTER_METHOD(PopInputState);
    APT_REGISTER_METHOD(enableUnplugged);

    APT_REGISTER_METHOD(EnableInput);
}

// 0x837BF940
/**
  \brief Enables or disables a controller; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *InputCmdTranslator::sMethod_SetControllerEnable(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BF968
/**
  \brief Locks the front end to one controller; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *InputCmdTranslator::sMethod_SetLockedController(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BF990
/**
  \brief The controller the front end is locked to; not implemented (asserts).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         NULL.
*/
#line 77
AptValue *InputCmdTranslator::sMethod_GetLockedController(AptValue *pThis, int nParams)
{
    XCORE_ASSERT_MSG(false, "InputCmdTranslator::GetLockedContoller not yet implemented");

    // Returns NULL, not an Apt undefined value.
    return NULL;
}

// 0x837BF9E8
/**
  \brief The id of the controller that was unplugged; not implemented (asserts).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         NULL.
*/
#line 93
AptValue *InputCmdTranslator::sMethod_GetUnPluggedControllerID(AptValue *pThis, int nParams)
{
    XCORE_ASSERT_MSG(false, "InputCmdTranslator::GetUnPluggedContollerID not yet implemented");

    // Returns NULL, not an Apt undefined value.
    return NULL;
}

// 0x837BFA40
/**
  \brief Maps a player to a controller; not implemented (asserts).
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
#line 108
AptValue *InputCmdTranslator::sMethod_MapPlayerToController(AptValue *pThis, int nParams)
{
    XCORE_ASSERT_MSG(false, "InputCmdTranslator::MapPlayerToController not yet implemented");

    return GetUndefinedValue();
}

// 0x837BFA98
/**
  \brief Saves the current input state; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *InputCmdTranslator::sMethod_PushInputState(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BFAC0
/**
  \brief Restores the saved input state; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *InputCmdTranslator::sMethod_PopInputState(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BFAE8
/**
  \brief Enables the unplugged-controller handling; compiled out in this build.
  \param pThis    Unused.
  \param nParams  Unused.
  \return         Undefined.
*/
AptValue *InputCmdTranslator::sMethod_enableUnplugged(AptValue *pThis, int nParams)
{
    return GetUndefinedValue();
}

// 0x837BFB10
/**
  \brief Unlocks or locks the back end's input.
  \param pThis    Unused.
  \param nParams  Unused; param 0 is true to enable input.
  \return         Undefined.
*/
AptValue *InputCmdTranslator::sMethod_EnableInput(AptValue *pThis, int nParams)
{
    StateManagerBackEnd &be = TheStateManagerBackEnd::Instance();
    bool bEnabled = GetBoolParam(0);

    if (bEnabled)
    {
        be.UnlockInput();
    }
    else
    {
        be.LockInput();
    }

    return GetUndefinedValue();
}

} // namespace FE
} // namespace Sk8
