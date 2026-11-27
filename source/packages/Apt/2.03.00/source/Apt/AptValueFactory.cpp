// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValueFactory: makes Apt values (strings, integers, floats, booleans, arrays, undefined) for
/// code outside the interpreter (the game's Apt command translators and callbacks).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// AptValueFactory.cpp is the model; that version also takes an AptUpdateAutoLock in each
/// function, which this one does not). The asserts sit on the lines the binary passes.

#include <stdarg.h>
#include "_Apt.h"
#include "aptvaluefactory.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
// Factory
////////////////////////////////////////////////////////////////////////////////////////////////////

// Each function forwards to the pooled Create of its type (or allocates the array), so callers
// outside Apt need no access to the value classes themselves. The #line directives put each
// assert on the line the original file had it on (the binary passes those lines).

/**
  \brief Makes a string value.

  The text is copied; it must not be NULL.

  Callers (266 functions, all in the game): the Apt command translators (sMethod_*
  natives returning strings to scripts) and AptVariableIntegration.

  \param szValue  The text (not NULL).
  \return         The string value.
*/
// 0x83A14BF0
AptValue *AptValueFactory::CreateString(const char *szValue)
{
#line 52
    APT_ASSERT(szValue != NULL);
    return AptString::Create(szValue);
}

/**
  \brief Makes an integer value.

  The integer comes from AptInteger's free list when one is there (see AptInteger::Create).

  \param nValue  The value.
  \return        The integer value.
*/
// 0x83A07538
AptValue *AptValueFactory::CreateInteger(int nValue)
{
    return AptInteger::Create(nValue);
}

/**
  \brief Makes a float value.

  The float comes from AptFloat's free list when one is there (see AptFloat::Create).

  \param fValue  The value.
  \return        The float value.
*/
// 0x83A07540
AptValue *AptValueFactory::CreateFloat(float fValue)
{
    return AptFloat::Create(fValue);
}

/**
  \brief Gets a boolean value.

  There are only two boolean values (AptBoolean's shared true and false instances), so nothing is
  allocated.

  \param bValue  The value.
  \return        The shared true or false value.
*/
// 0x839F0890
AptValue *AptValueFactory::CreateBoolean(bool bValue)
{
    return AptBoolean::Create(bValue);
}

/**
  \brief Makes an array value holding the given values.

  The array is garbage collected: it is allocated from the GC pool (AptArray's operator new,
  inlined here).

  \param nElements  Number of values.
  \param pAptValue  The values (may be NULL only when nElements is 0).
  \return           The array value.
*/
// 0x83A1CFF8
AptValue *AptValueFactory::CreateArray(int nElements, AptValue **pAptValue)
{
    if (nElements)
    {
#line 174
        APT_ASSERT(pAptValue != NULL);
    }
    return new AptArray(nElements, pAptValue);
}

/**
  \brief Makes a string value from a printf-style format.

  The string starts empty and is formatted in place (EAStringC::vsFormat).

  \param szFormat  The format (not NULL).
  \param ...       The values the format names.
  \return          The string value.
*/
// 0x83A14C50
AptValue *AptValueFactory::CreateStringFormatted(const char *szFormat, ...)
{
#line 206
    APT_ASSERT(szFormat != NULL);
    AptString *pValue = AptString::Create("");

    va_list args;
    va_start(args, szFormat);
    pValue->GetInternalString()->vsFormat(szFormat, args);
    va_end(args);

    return pValue;
}

/**
  \brief Gets the undefined value.

  Game code may need to hand an undefined value back to Apt; this is the shared gpUndefinedValue,
  not a new value.

  \return  gpUndefinedValue.
*/
// 0x839F0898
AptValue *AptValueFactory::CreateUndefined()
{
    return gpUndefinedValue;
}
