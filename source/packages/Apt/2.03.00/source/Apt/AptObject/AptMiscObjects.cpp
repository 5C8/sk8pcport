// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptMiscObjects: the small built-in ActionScript objects: Math (the math functions), Key (key
/// codes, the last key input, analog sticks and triggers, key listeners), Error, the String
/// object wrapper, and the compiled-out LoadVars.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptObject/AptMiscObjects.cpp is the model and gives the definition
/// order (the .bss order of the psMethod_* pointers agrees). The binary's asserts name this file
/// "AptObject\AptMiscObjects.cpp" (a relative path); the #line directives give that name and the
/// binary's lines. Version 2.03 differences from 3.02.02: no Mouse, Stage, gesture or alternate
/// input objects, Key.objectMemberLookup has no wrong-case check, getAnalogStickInfo reads the stick
/// without a NULL test, and the String object falls back to AptObject's lookup only.

#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#include "_Apt.h"
#include "_AptValue.h"
#include "_aptactions.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptValue/AptCIH.h"
#include "AptValue/aptboolean.h"
#include "AptValue/aptfloat.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptstring.h"
#include "AptObject/AptNativeFunction.h"
#include "AptObject/AptKey.h"
#include "AptObject/AptKeyMembers.h"
#include "AptObject/AptMathObj.h"
#include "AptObject/AptMathMembers.h"
#include "AptObject/AptLoadVars.h"
#include "AptObject/AptError.h"
#include "AptObject/AptStringObject.h"
#include "string/StringPool.h"

// KeyMembers indexes of the properties (AptKeyMembers.h): key codes, then methods.
static const int AptKey_BACKSPACE = 1;
static const int AptKey_CAPSLOCK = 2;
static const int AptKey_CONTROL = 3;
static const int AptKey_DELETEKEY = 4;
static const int AptKey_DOWN = 5;
static const int AptKey_END = 6;
static const int AptKey_ENTER = 7;
static const int AptKey_ESCAPE = 8;
static const int AptKey_HOME = 9;
static const int AptKey_INSERT = 10;
static const int AptKey_LEFT = 11;
static const int AptKey_PGDN = 12;
static const int AptKey_PGUP = 13;
static const int AptKey_RIGHT = 14;
static const int AptKey_SHIFT = 15;
static const int AptKey_SPACE = 16;
static const int AptKey_TAB = 17;
static const int AptKey_UP = 18;
static const int AptKey_isDown = 100;
static const int AptKey_isToggled = 101;
static const int AptKey_getCode = 102;
static const int AptKey_getController = 103;
static const int AptKey_addListener = 104;
static const int AptKey_removeListener = 105;
static const int AptKey_getAnalogStickInfo = 106;
static const int AptKey_getAscii = 107;
static const int AptKey_getAnalogTriggerInfo = 108;

// MathMembers indexes of the methods (AptMathMembers.h).
static const int AptMathObj_sin = 1;
static const int AptMathObj_cos = 2;
static const int AptMathObj_atan2 = 3;
static const int AptMathObj_round = 4;
static const int AptMathObj_min = 5;
static const int AptMathObj_max = 6;
static const int AptMathObj_abs = 7;
static const int AptMathObj_acos = 8;
static const int AptMathObj_asin = 9;
static const int AptMathObj_atan = 10;
static const int AptMathObj_ceil = 11;
static const int AptMathObj_exp = 12;
static const int AptMathObj_floor = 13;
static const int AptMathObj_log = 14;
static const int AptMathObj_pow = 15;
static const int AptMathObj_random = 16;
static const int AptMathObj_sqrt = 17;
static const int AptMathObj_tan = 18;

/**
  \brief Releases Math's native method objects (shutdown).
*/
// 0x839E5618
void AptMathObj::CleanNativeFunctions()
{
    NATIVE_MEMBER_FUNCTION_DESTROY(sin);
    NATIVE_MEMBER_FUNCTION_DESTROY(cos);
    NATIVE_MEMBER_FUNCTION_DESTROY(atan2);
    NATIVE_MEMBER_FUNCTION_DESTROY(round);
    NATIVE_MEMBER_FUNCTION_DESTROY(min);
    NATIVE_MEMBER_FUNCTION_DESTROY(max);
    NATIVE_MEMBER_FUNCTION_DESTROY(abs);
    NATIVE_MEMBER_FUNCTION_DESTROY(acos);
    NATIVE_MEMBER_FUNCTION_DESTROY(asin);
    NATIVE_MEMBER_FUNCTION_DESTROY(atan);
    NATIVE_MEMBER_FUNCTION_DESTROY(ceil);
    NATIVE_MEMBER_FUNCTION_DESTROY(exp);
    NATIVE_MEMBER_FUNCTION_DESTROY(floor);
    NATIVE_MEMBER_FUNCTION_DESTROY(log);
    NATIVE_MEMBER_FUNCTION_DESTROY(pow);
    NATIVE_MEMBER_FUNCTION_DESTROY(random);
    NATIVE_MEMBER_FUNCTION_DESTROY(sqrt);
    NATIVE_MEMBER_FUNCTION_DESTROY(tan);
}

/**
  \brief Looks up a Math method (exact case).
  \param pContext  The object the lookup is made on (NULL: nothing is found).
  \param pName     The member name.
  \return          The method's function object, or NULL.
*/
// 0x83A16490
AptValue *AptMathObj::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    MathMembers *pProp = pContext ? MathMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case AptMathObj_sin:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(sin);
            }
            break;
            case AptMathObj_cos:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(cos);
            }
            break;
            case AptMathObj_atan2:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(atan2);
            }
            break;
            case AptMathObj_round:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(round);
            }
            break;
            case AptMathObj_min:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(min);
            }
            break;
            case AptMathObj_max:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(max);
            }
            break;
            case AptMathObj_abs:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(abs);
            }
            break;
            case AptMathObj_acos:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(acos);
            }
            break;
            case AptMathObj_asin:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(asin);
            }
            break;
            case AptMathObj_atan:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(atan);
            }
            break;
            case AptMathObj_ceil:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(ceil);
            }
            break;
            case AptMathObj_exp:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(exp);
            }
            break;
            case AptMathObj_floor:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(floor);
            }
            break;
            case AptMathObj_log:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(log);
            }
            break;
            case AptMathObj_pow:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(pow);
            }
            break;
            case AptMathObj_random:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(random);
            }
            break;
            case AptMathObj_sqrt:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(sqrt);
            }
            break;
            case AptMathObj_tan:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(tan);
            }
        }
    }

#if defined(EA_DEBUG)
    // A method name in the wrong case is a script bug
    if ((pName->EqualNoCase("sin")) ||
        (pName->EqualNoCase("cos")) ||
        (pName->EqualNoCase("atan2")) ||
        (pName->EqualNoCase("round")) ||
        (pName->EqualNoCase("min")) ||
        (pName->EqualNoCase("max")) ||
        (pName->EqualNoCase("abs")) ||
        (pName->EqualNoCase("acos")) ||
        (pName->EqualNoCase("asin")) ||
        (pName->EqualNoCase("atan")) ||
        (pName->EqualNoCase("ceil")) ||
        (pName->EqualNoCase("exp")) ||
        (pName->EqualNoCase("floor")) ||
        (pName->EqualNoCase("log")) ||
        (pName->EqualNoCase("pow")) ||
        (pName->EqualNoCase("random")) ||
        (pName->EqualNoCase("sqrt")) ||
        (pName->EqualNoCase("tan")))
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "AptMathObj: Incorrect case for '%s'.\n", pName->c_str());
#line 307 "AptObject\\AptMiscObjects.cpp"
        APT_ASSERT(0);
    }
#endif

    return 0;
}

/// Math.sin(x).
// 0x83A08BA8
NATIVE_MEMBER_FUNCTION(AptMathObj, sin)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(sinf(pParam->toFloat()));
}

/// Math.cos(x).
// 0x83A08C08
NATIVE_MEMBER_FUNCTION(AptMathObj, cos)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(cosf(pParam->toFloat()));
}

/// Math.atan2(y, x).
// 0x83A08C68
NATIVE_MEMBER_FUNCTION(AptMathObj, atan2)
{
    if (nParams < 2) return gpUndefinedValue;
    AptValue *pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue *pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(atan2f(pParam0->toFloat(), pParam1->toFloat()));
}

/// Math.round(x): to the nearest integer, halves away from zero.
// 0x83A08CF8
NATIVE_MEMBER_FUNCTION(AptMathObj, round)
{
    if (nParams <= 0) return gpUndefinedValue;
    AptValue *pParam0 = gAptActionInterpreter.stackAt(0);
    float fVal = pParam0->toFloat();
    int nVal = fVal > 0 ? (int)(fVal + 0.5f) : (int)(fVal - 0.5f);
    return AptInteger::Create(nVal);
}

/// Math.min(a, b).
// 0x83A08D80
NATIVE_MEMBER_FUNCTION(AptMathObj, min)
{
    if (nParams < 2) return gpUndefinedValue;
    AptValue *pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue *pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(pParam0->toFloat() < pParam1->toFloat() ? pParam0->toFloat() : pParam1->toFloat());
}

/// Math.max(a, b).
// 0x83A08E20
NATIVE_MEMBER_FUNCTION(AptMathObj, max)
{
    if (nParams < 2) return gpUndefinedValue;
    AptValue *pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue *pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(pParam0->toFloat() > pParam1->toFloat() ? pParam0->toFloat() : pParam1->toFloat());
}

/// Math.abs(x): an integer stays an integer.
// 0x83A08EC0
NATIVE_MEMBER_FUNCTION(AptMathObj, abs)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam0 = gAptActionInterpreter.stackAt(0);
    if (pParam0->isInteger())
    {
        return AptInteger::Create(abs(pParam0->toInteger()));
    }
    else
    {
        return AptFloat::Create(fabsf((pParam0->toFloat())));
    }
}

/// Math.acos(x).
// 0x83A08F68
NATIVE_MEMBER_FUNCTION(AptMathObj, acos)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(acosf(pParam->toFloat()));
}

/// Math.asin(x).
// 0x83A08FC8
NATIVE_MEMBER_FUNCTION(AptMathObj, asin)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(asinf(pParam->toFloat()));
}

/// Math.atan(x).
// 0x83A09028
NATIVE_MEMBER_FUNCTION(AptMathObj, atan)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(atanf(pParam->toFloat()));
}

/// Math.ceil(x).
// 0x83A09088
NATIVE_MEMBER_FUNCTION(AptMathObj, ceil)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(ceilf(pParam->toFloat()));
}

/// Math.exp(x).
// 0x83A090E8
NATIVE_MEMBER_FUNCTION(AptMathObj, exp)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(expf(pParam->toFloat()));
}

/// Math.floor(x).
// 0x83A09148
NATIVE_MEMBER_FUNCTION(AptMathObj, floor)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(floorf(pParam->toFloat()));
}

/// Math.log(x).
// 0x83A091A8
NATIVE_MEMBER_FUNCTION(AptMathObj, log)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(logf(pParam->toFloat()));
}

/// Math.pow(x, y).
// 0x83A09208
NATIVE_MEMBER_FUNCTION(AptMathObj, pow)
{
    if (nParams < 2) return gpUndefinedValue;
    AptValue *pParam0 = gAptActionInterpreter.stackAt(0);
    AptValue *pParam1 = gAptActionInterpreter.stackAt(1);
    return AptFloat::Create(powf(pParam0->toFloat(), pParam1->toFloat()));
}

/// Math.random(): a number in [0, 1].
// 0x83A09298
NATIVE_MEMBER_FUNCTION(AptMathObj, random)
{
    return AptFloat::Create((float)AptRand() / 0xffffffff);
}

/// Math.sqrt(x).
// 0x83A09340
NATIVE_MEMBER_FUNCTION(AptMathObj, sqrt)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(sqrtf(pParam->toFloat()));
}

/// Math.tan(x).
// 0x83A09398
NATIVE_MEMBER_FUNCTION(AptMathObj, tan)
{
    if (nParams < 1) return gpUndefinedValue;
    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    return AptFloat::Create(tanf(pParam->toFloat()));
}

/**
  \brief Releases Key's native method objects (shutdown).
*/
// 0x839E5910
void AptKey::CleanNativeFunctions()
{
    NATIVE_MEMBER_FUNCTION_DESTROY(isDown);
    NATIVE_MEMBER_FUNCTION_DESTROY(isToggled);
    NATIVE_MEMBER_FUNCTION_DESTROY(getCode);
    NATIVE_MEMBER_FUNCTION_DESTROY(getController);
    NATIVE_MEMBER_FUNCTION_DESTROY(addListener);
    NATIVE_MEMBER_FUNCTION_DESTROY(removeListener);
    NATIVE_MEMBER_FUNCTION_DESTROY(getAnalogStickInfo);
    NATIVE_MEMBER_FUNCTION_DESTROY(getAnalogTriggerInfo);
    NATIVE_MEMBER_FUNCTION_DESTROY(getAscii);
}

/**
  \brief Looks up a Key constant (Flash key code) or method (exact case).
  \param pContext  The object the lookup is made on (must be the Key object).
  \param pName     The member name.
  \return          The key code, the method's function object, or NULL.
*/
// 0x83A23EC8
AptValue *AptKey::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    KeyMembers *pProp = pContext && pContext->isKey() ? KeyMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case AptKey_BACKSPACE:
                return AptInteger::Create(8);
            case AptKey_CAPSLOCK:
                return AptInteger::Create(20);
            case AptKey_CONTROL:
                return AptInteger::Create(17);
            case AptKey_DELETEKEY:
                return AptInteger::Create(46);
            case AptKey_DOWN:
                return AptInteger::Create(40);
            case AptKey_END:
                return AptInteger::Create(35);
            case AptKey_ENTER:
                return AptInteger::Create(13);
            case AptKey_ESCAPE:
                return AptInteger::Create(27);
            case AptKey_HOME:
                return AptInteger::Create(36);
            case AptKey_INSERT:
                return AptInteger::Create(45);
            case AptKey_LEFT:
                return AptInteger::Create(37);
            case AptKey_PGDN:
                return AptInteger::Create(34);
            case AptKey_PGUP:
                return AptInteger::Create(33);
            case AptKey_RIGHT:
                return AptInteger::Create(39);
            case AptKey_SHIFT:
                return AptInteger::Create(16);
            case AptKey_SPACE:
                return AptInteger::Create(32);
            case AptKey_TAB:
                return AptInteger::Create(9);
            case AptKey_UP:
                return AptInteger::Create(38);
            case AptKey_isDown:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(isDown);
            }
            break;
            case AptKey_isToggled:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(isToggled);
            }
            break;
            case AptKey_getCode:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(getCode);
            }
            break;
            case AptKey_getController:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(getController);
            }
            break;
            case AptKey_addListener:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(addListener);
            }
            break;
            case AptKey_removeListener:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(removeListener);
            }
            break;
            case AptKey_getAnalogStickInfo:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(getAnalogStickInfo);
            }
            break;
            case AptKey_getAnalogTriggerInfo:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(getAnalogTriggerInfo);
            }
            break;
            case AptKey_getAscii:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(getAscii);
            }
        }
    }

    return 0;
}

// Flash has two sets of key codes: the button action codes Apt uses (AptInputType, apt.h) and
// the ones Key.getCode returns. This maps the first to the second (-1: unused).
static const int BUTTONACTIONCODE_TO_KEYCODE[] =
{
    -1, // unused
    37, // LEFT = 1,
    39, // RIGHT = 2,
    36, // HOME = 3,
    35, // END = 4,
    45, // INSERT = 5,
    46, // DELETE = 6,
    -1, // unused
    8,  // BACKSPACE = 8,
    -1, // unused
    -1, // unused
    -1, // unused
    -1, // unused
    13, // ENTER = 13,
    38, // UP = 14,
    40, // DOWN = 15,
    33, // PGUP = 16,
    34, // PGDN = 17,
    9,  // TAB = 18,
    27, // ESCAPE = 19,
};

/**
  \brief Key.isDown(code): whether the last key input is that key (getCode's codes).
  \param pThis    Not used.
  \param nParams  The number of arguments on the stack (the key code).
  \return         A boolean.
*/
// 0x839FCC18
NATIVE_MEMBER_FUNCTION(AptKey, isDown)
{
    int nInt = 0;
    AptValue *pValue = gAptActionInterpreter.stackAt(0);

    if (INPUT_IS_KEY(&gAptActionInterpreter.input))
    {
        GET_ACTION_TYPE(gAptActionInterpreter.input, nInt);

        // getCode always uses uppercase
        if (nInt >= AptInputType_ASCII32 && nInt <= AptInputType_ASCII126)
        {
            nInt = toupper(nInt);
        }
        else if (nInt < APT_ARRAYSIZE(BUTTONACTIONCODE_TO_KEYCODE))
        {
            nInt = BUTTONACTIONCODE_TO_KEYCODE[nInt];
        }

        int lookingForValue = pValue->toInteger();
        return AptBoolean::Create((nInt) == lookingForValue);
    }

    return AptBoolean::Create(false);
}

/// Key.isToggled: not implemented (asserts, returns false).
// 0x839F30E0
NATIVE_MEMBER_FUNCTION(AptKey, isToggled)
{
#line 755 "AptObject\\AptMiscObjects.cpp"
    APT_ASSERT(false); // Not Implemented
    return AptBoolean::Create(false);
}

/**
  \brief Key.getCode(): the key code of the last key input (letters in uppercase).
  \return  An integer.
*/
// 0x83A093F8
NATIVE_MEMBER_FUNCTION(AptKey, getCode)
{
    int nInt;
    GET_ACTION_TYPE(gAptActionInterpreter.input, nInt);

    // getCode always uses uppercase
    if (nInt >= AptInputType_ASCII32 && nInt <= AptInputType_ASCII126)
    {
        nInt = toupper(nInt);
    }
    else if (nInt < APT_ARRAYSIZE(BUTTONACTIONCODE_TO_KEYCODE))
    {
        nInt = BUTTONACTIONCODE_TO_KEYCODE[nInt];
    }

    return AptInteger::Create(nInt);
}

/**
  \brief Key.getAscii(): the character of the last key input (a keyboard's as it is, a pad's
         translated like getCode).
  \return  An integer.
*/
// 0x83A09468
NATIVE_MEMBER_FUNCTION(AptKey, getAscii)
{
    int nInt;
    int eController;
    GET_ACTION_TYPE(gAptActionInterpreter.input, nInt);
    GET_ACTION_CONTROLLER(gAptActionInterpreter.input, eController);

    if (eController == AptInputController_Keyboard)
    {
        return AptInteger::Create(nInt);
    }
    else if (nInt < APT_ARRAYSIZE(BUTTONACTIONCODE_TO_KEYCODE))
    {
        nInt = BUTTONACTIONCODE_TO_KEYCODE[nInt];
    }

    return AptInteger::Create(nInt);
}

/**
  \brief Key.getController(): the pad of the last key input, 0-based.
  \return  An integer.
*/
// 0x83A094A8
NATIVE_MEMBER_FUNCTION(AptKey, getController)
{
    int eController; // an AptInputController
    GET_ACTION_CONTROLLER(gAptActionInterpreter.input, eController);
    eController -= AptInputController_Gamepad0; // 0-based (the gamepad values are contiguous)
    return AptInteger::Create(eController);
}

/**
  \brief Key.addListener(object): adds an object to the animation target's listener set (not a
         zombie movie clip). The set references it until removeListener.
  \param pThis    Not used.
  \param nParams  The number of arguments on the stack (the listener).
  \return         Undefined.
*/
// 0x839FCCC8
NATIVE_MEMBER_FUNCTION(AptKey, addListener)
{
    if (nParams == 1)
    {
        AptValue *pParam = gAptActionInterpreter.stackAt(0);
        if (pParam->getIsDefined())
        {
            // A zombie movie clip is not added
            if (!pParam->isCIH() || ((AptCIH *)pParam)->GetCIHState() == AptCIH::AptCIHState_Normal)
            {
                if (!GetTargetSim()->GetAnimationTarget()->GetListenerSet()->has(pParam))
                {
                    GetTargetSim()->GetAnimationTarget()->GetListenerSet()->add(pParam);
                }
            }
        }
    }

    return gpUndefinedValue;
}

/**
  \brief Key.removeListener(object): removes an object from the animation target's listener set
         (it then hears no other events either: there is one set for all).
  \param pThis    Not used.
  \param nParams  The number of arguments on the stack (the listener).
  \return         true if it was in the set.
*/
// 0x839FCDA8
NATIVE_MEMBER_FUNCTION(AptKey, removeListener)
{
    if (nParams != 1)
    {
        return AptBoolean::Create(false);
    }

    AptValue *pParam = gAptActionInterpreter.stackAt(0);
    if (pParam->getIsDefined())
    {
        if (GetTargetSim()->GetAnimationTarget()->GetListenerSet()->has(pParam))
        {
            GetTargetSim()->GetAnimationTarget()->GetListenerSet()->remove(pParam);
            return AptBoolean::Create(true);
        }
    }

    return AptBoolean::Create(false);
}

/**
  \brief Key.getAnalogStickInfo(): an object with the controller (0-based) and the axes of the
         stick of the last analog input (the left stick of pad 0 without input).
  \return  A new object.
*/
// 0x83A21178
NATIVE_MEMBER_FUNCTION(AptKey, getAnalogStickInfo)
{
    int nController = 0;
    AptInputType eType = AptInputType_LeftAnalogStick;
    if (gAptActionInterpreter.input != 0)
    {
#line 938 "AptObject\\AptMiscObjects.cpp"
        GET_ANALOG_INPUT(gAptActionInterpreter.input, eType, nController);
    }
    int nController0Based = nController - AptInputController_Gamepad0;

    AptObject *pObject = new AptObject(AptVFT_Object);

    AptInteger *pController = AptInteger::Create(nController0Based);
    pObject->Set(StringPool::GetString(SC_controller), pController);

    // The object does not say which stick the values come from
    AptAnalogStickInfo *pAnalogInfo = NULL;
    if (eType == AptInputType_LeftAnalogStick)
    {
        pAnalogInfo = GetTargetSim()->GetAnimationTarget()->GetAStickLeft(nController);
    }
    else if (eType == AptInputType_RightAnalogStick)
    {
        pAnalogInfo = GetTargetSim()->GetAnimationTarget()->GetAStickRight(nController);
    }
#line 960 "AptObject\\AptMiscObjects.cpp"
    APT_ASSERT(pAnalogInfo!=NULL && "invalid stick id extracted out of input");

    // No NULL test after the assert in this version
    AptFloat *pfXAxis = AptFloat::Create(pAnalogInfo->fXAxisValue);
    AptFloat *pfYAxis = AptFloat::Create(pAnalogInfo->fYAxisValue);
    EAStringC pTmpStr = "fXAxisValue";
    pObject->Set(&pTmpStr, pfXAxis);
    pTmpStr = "fYAxisValue";
    pObject->Set(&pTmpStr, pfYAxis);

    return pObject;
}

/**
  \brief Key.getAnalogTriggerInfo(): an object with the controller (0-based) and the last
         values of its two triggers (pad 0 without input).
  \return  A new object.
*/
// 0x83A21330
NATIVE_MEMBER_FUNCTION(AptKey, getAnalogTriggerInfo)
{
    int nController = AptInputController_Gamepad0;

    // The last controller that had input
    if (gAptActionInterpreter.input != 0)
    {
        GET_ACTION_CONTROLLER(gAptActionInterpreter.input, nController);
    }

    AptObject *pObject = new AptObject(AptVFT_Object);
    pObject->Set(StringPool::GetString(SC_controller), AptInteger::Create(nController - AptInputController_Gamepad0));

    // The triggers are kept as the two axes of an AptAnalogStickInfo
    AptAnalogStickInfo *pAnalogInfo = GetTargetSim()->GetAnimationTarget()->GetATriggers(nController);
    EAStringC tempStr = "fLeftTrigger";
    pObject->Set(&tempStr, AptFloat::Create(pAnalogInfo->fXAxisValue));
    tempStr = "fRightTrigger";
    pObject->Set(&tempStr, AptFloat::Create(pAnalogInfo->fYAxisValue));

    return pObject;
}

// 0x83A16ED8
AptLoadVars::~AptLoadVars()
{
}

/// Frees the native functions of LoadVars (none in this build).
// 0x839E5AA0
void AptLoadVars::CleanNativeFunctions()
{
}

/**
  \brief Looks up a member of an Error: message, name (copies) or toString.
  \param pContext  Not used.
  \param pName     The member name.
  \return          The member, or NULL.
*/
// 0x83A27E48
AptValue *AptError::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    if (pName->Equal("message"))
    {
        AptString *t = AptString::Create();
        t->cpy(msMessage);
        return t;
    }
    else if (pName->Equal("name"))
    {
        AptString *t = AptString::Create();
        t->cpy(msName);
        return t;
    }
    else if (pName->Equal("toString"))
    {
        NATIVE_MEMBER_FUNCTION_DISPATCH(toString);
    }

#if defined(EA_DEBUG)
    if ((pName->EqualNoCase("message")) ||
        (pName->EqualNoCase("name")) ||
        (pName->EqualNoCase("toString")))
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "AptError: Incorrect case for '%s'.\n", pName->c_str());
#line 1439 "AptObject\\AptMiscObjects.cpp"
        APT_ASSERT(0);
    }
#endif

    return 0;
}

/**
  \brief Sets the message or name of an Error (as strings).
  \param pContext  Not used.
  \param pName     The member name.
  \param pValue    The value.
  \return          true if the member was set.
*/
// 0x83A24758
bool AptError::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
    if (pName->Equal("message"))
    {
        EAStringC t;
        pValue->toString(t);
        msMessage.Duplicate(t);
        return true;
    }
    else if (pName->Equal("name"))
    {
        EAStringC t;
        pValue->toString(t);
        msName.Duplicate(t);
        return true;
    }

#if defined(EA_DEBUG)
    if ((pName->EqualNoCase("message")) ||
        (pName->EqualNoCase("name")))
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "AptError: Incorrect case for '%s'.\n", pName->c_str());
#line 1469 "AptObject\\AptMiscObjects.cpp"
        APT_ASSERT(0);
    }
#endif

    return 0;
}

// 0x83A16EE8
AptError::~AptError()
{
}

/**
  \brief Error.toString(): the error as a string.
  \param pThis    The Error.
  \param nParams  Not used.
  \return         A new string.
*/
// 0x83A24888
NATIVE_MEMBER_FUNCTION(AptError, toString)
{
    AptString *pRet = AptString::Create();
    pRet->cpy(pThis->urlEncode().ConstRawPtr());
    return pRet;
}

/**
  \brief Releases Error's native method objects (shutdown).
*/
// 0x839E5AA8
void AptError::CleanNativeFunctions()
{
    NATIVE_MEMBER_FUNCTION_DESTROY(toString);
}

/// Releases the wrapped string.
// 0x83A16F40
AptStringObject::~AptStringObject()
{
    if (mpStringObject)
    {
        _APT_DEC(mpStringObject);
    }
    mpStringObject = NULL;
}

/**
  \brief Sets the wrapped string (referenced).
  \param pString  The string.
*/
// 0x839E5AF8
void AptStringObject::setString(AptString *pString)
{
    _APT_INC(pString);
    mpStringObject = pString;
}

/**
  \brief Looks up a member: the wrapped string's (length, methods) first, then the object's.
  \param pContext  The value the lookup is made on.
  \param pName     The member name.
  \return          The member, or NULL.
*/
// 0x839FCE70
AptValue *AptStringObject::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    AptValue *pValue = mpStringObject->objectMemberLookup(pContext, pName);
    if (pValue == NULL)
    {
        pValue = AptObject::objectMemberLookup(pContext, pName);
    }
    return pValue;
}
