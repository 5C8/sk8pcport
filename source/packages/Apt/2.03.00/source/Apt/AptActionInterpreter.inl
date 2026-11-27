// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptActionInterpreter's value stack members: thin wrappers over its AptBasePtrStack that check
/// what is pushed. APT_INLINE is empty in the library build, so these are ordinary functions;
/// AptActionInterpreter.cpp includes this file.
/// Apt.lib shipped without debug info: rebuilt from the binary and the Apt 3.02.02
/// AptActionInterpreter.inl (this version has no capacity assert in the pushes). Asserts sit on
/// the binary's lines (#line).

#ifndef APT_APTACTIONINTERPRETER_INL
#define APT_APTACTIONINTERPRETER_INL

#if defined _MSC_VER
    #pragma once
#endif

#include "_aptactions.h"

/**
  \brief The value at a position of the stack.
  \param nPos  The position (0: the top).
  \return      The value.
*/
// 0x839F6870
AptValue *AptActionInterpreter::stackAt(const int nPos) const
{
    return (stack.At(nPos));
}

/**
  \brief Pops the top value, keeping its reference for the caller.
  \return  The value.
*/
// 0x839F6878
AptValue *AptActionInterpreter::stackGetPop()
{
    return (stack.GetPop());
}

/**
  \brief Pushes a value (taking a reference); lookups and registers must be resolved first.
  \param pValue  The value.
*/
// 0x839F6880
void AptActionInterpreter::stackPush(AptValue *const pValue)
{
#line 87
    APT_ASSERT(pValue);
    APT_ASSERT(pValue->isLookup() == false);
    APT_ASSERT(pValue->isRegister() == false);
    stack.Push(pValue);
}

/**
  \brief Pushes a value whose reference the caller hands over.
  \param pValue  The value.
*/
// 0x839F6930
void AptActionInterpreter::stackPushNoInc(AptValue *const pValue)
{
#line 110
    APT_ASSERT(pValue);
    APT_ASSERT(pValue->isLookup() == false);
    APT_ASSERT(pValue->isRegister() == false);
    stack.PushNoInc(pValue);
}

/// Pops the top value without releasing it.
// 0x839F69E0
void AptActionInterpreter::stackPopNoDec()
{
    stack.PopNoDec();
}

/**
  \brief Pops values and pushes one (taking a reference).
  \param nCountToPop  The number of values to pop.
  \param pValue       The value to push.
*/
// 0x839F6A20
void AptActionInterpreter::stackPopAndPush(const int nCountToPop, AptValue *const pValue)
{
#line 154
    APT_ASSERT(pValue);
    APT_ASSERT(pValue->isLookup() == false);
    APT_ASSERT(pValue->isRegister() == false);
    stack.PopAndPush(nCountToPop, pValue);
}

/// Pops (and releases) the top value.
// 0x839F6AD8
void AptActionInterpreter::stackPop()
{
    stack.Pop();
}

/**
  \brief Pops (and releases) values.
  \param nItems  The number of values.
*/
// 0x839F6AE0
void AptActionInterpreter::stackPop(const int nItems)
{
    return (stack.Pop(nItems));
}

/**
  \brief Pops (and releases) at most the values the stack holds.
  \param nItems  The number of values.
*/
// 0x839F6AE8
void AptActionInterpreter::stackSafePop(const int nItems)
{
    return (stack.SafePop(nItems));
}

#endif // APT_APTACTIONINTERPRETER_INL
