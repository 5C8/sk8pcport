// (c) Electronic Arts. All Rights Reserved.
/// \file
/// Sk8::FE::AptBaseCmdTranslator: naming of the command translators and the parameter and return
/// value helpers their ActionScript methods use.

#include "aptbasecmdtranslator.h"

#include "AptValue/aptboolean.h"
#include "AptValue/aptfloat.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptstring.h"
#include "util/hashname.h"

#include <exception>
#include <string.h>

// The #line directives put each assert on the line the binary passes as __LINE__.

namespace Sk8 {
namespace FE {

/// Size of the native member hash every translator's AptExtObject is created with.
enum { kTranslatorNumMembers = 32 };

// 0x841FD978: dynamic initializer
/// The text of the last string parameter GetStringParam read (it returns a reference to it).
eastl::basic_string<char,eastl::allocator> AptBaseCmdTranslator::mString;

/**
  \brief Names the translator and stores the name's hash.
  \param translatorName  The name (shorter than kMaxTranslatorName).
*/
// 0x837BCC60
AptBaseCmdTranslator::AptBaseCmdTranslator(const char *translatorName)
    : AptExtObject(kTranslatorNumMembers)
{
#line 24
    XCORE_ASSERT(strlen( translatorName ) < kMaxTranslatorName);

    mTranslatorHash = GetHashValue32(translatorName);
    strcpy(mTranslatorName, translatorName);
}

// 0x837BCCF0
AptBaseCmdTranslator::~AptBaseCmdTranslator()
{
}

/**
  \brief Reads an integer parameter of the current Apt call.
  \param paramIndex  The parameter's index.
  \return            Its value.
*/
// 0x837BCD28
int AptBaseCmdTranslator::GetIntParam(int paramIndex)
{
    AptValue *pParam = AptExtObject::GetParam(paramIndex);
#line 43
    XCORE_ASSERT_MSG(pParam != NULL, "No %d Parameter attached", paramIndex);


    XCORE_ASSERT_MSG(pParam->isInteger(), "Parameter %d is not an Integer", paramIndex);

    return pParam->toInteger();
}

/**
  \brief Reads a string parameter of the current Apt call.
  \param paramIndex  The parameter's index.
  \return            Its text, in mString (valid until the next call).
*/
// 0x837BCDD8
const eastl::basic_string<char,eastl::allocator> &AptBaseCmdTranslator::GetStringParam(int paramIndex)
{
    AptValue *pParam = AptExtObject::GetParam(paramIndex);
#line 61
    XCORE_ASSERT_MSG(pParam != NULL, "No %d Parameter attached", paramIndex);

    XCORE_ASSERT_MSG(pParam->isString(), "Parameter %d is not an String", paramIndex);

    EAStringC tempString;
    pParam->toString(tempString);

    mString = tempString.c_str();
    return mString;
}

/**
  \brief Reads a float parameter of the current Apt call.
  \param paramIndex  The parameter's index.
  \return            Its value.
*/
// 0x837BCEC0
float AptBaseCmdTranslator::GetFloatParam(int paramIndex)
{
    AptValue *pParam = AptExtObject::GetParam(paramIndex);
#line 80
    XCORE_ASSERT_MSG(pParam != NULL, "No %d Parameter attached", paramIndex);

    XCORE_ASSERT_MSG(pParam->isFloat(), "Parameter %d is not an Float", paramIndex);

    return pParam->toFloat();
}

/**
  \brief Reads a bool parameter of the current Apt call.
  \param paramIndex  The parameter's index.
  \return            Its value.
*/
// 0x837BCF70
bool AptBaseCmdTranslator::GetBoolParam(int paramIndex)
{
    AptValue *pParam = AptExtObject::GetParam(paramIndex);
#line 95
    XCORE_ASSERT_MSG(pParam != NULL, "No %d Parameter attached", paramIndex);

    XCORE_ASSERT_MSG(pParam->isBoolean(), "Parameter %d is not an Bool", paramIndex);

    return pParam->toBool();
}

/**
  \brief Gives the type of a parameter of the current Apt call.
  \param paramIndex  The parameter's index.
  \return            AptTypeBool, AptTypeInt, AptTypeFloat or AptTypeString; AptTypeUndefined for
                     any other value.
*/
// 0x837BD020
AptValueType AptBaseCmdTranslator::GetParamType(int paramIndex)
{
    AptValue *pParam = AptExtObject::GetParam(paramIndex);
#line 105
    XCORE_ASSERT_MSG(pParam != NULL, "No %d Parameter attached", paramIndex);

    if (pParam->isBoolean())
        return AptTypeBool;
    else if (pParam->isInteger())
        return AptTypeInt;
    else if (pParam->isFloat())
        return AptTypeFloat;
    else if (pParam->isString())
        return AptTypeString;
    else
        return AptTypeUndefined;
}

/**
  \brief Adds a string field to the object returned to ActionScript.
  \param pReturn  The returned object.
  \param field    The field's name.
  \param value    Its text.
*/
// 0x837BD110
void AptBaseCmdTranslator::AddReturnParam(AptValue *pReturn, const char *field, const char *value)
{
    EAStringC fieldEntry(field);
    AptString *pValueString = AptString::Create();
    pValueString->cpy(value);

    AptExtObject::SetVariable(pReturn, &fieldEntry, pValueString);
}

/**
  \brief Adds a string field to the object returned to ActionScript.
  \param pReturn  The returned object.
  \param field    The field's name.
  \param value    Its text; NULL adds an empty string.
*/
// 0x837BD170
void AptBaseCmdTranslator::AddReturnParam(AptValue *pReturn, const char *field, const eastl::basic_string<char,eastl::allocator> *value)
{
    if (value == NULL)
    {
        AddReturnParam(pReturn, field, "");
        return;
    }

    EAStringC fieldEntry(field);
    AptString *pValueString = AptString::Create(value->c_str());
    AptExtObject::SetVariable(pReturn, &fieldEntry, pValueString);
}

/**
  \brief Adds an integer field to the object returned to ActionScript.
*/
// 0x837BD1F0
void AptBaseCmdTranslator::AddReturnParam(AptValue *pReturn, const char *field, int value)
{
    EAStringC fieldEntry(field);

    AptExtObject::SetVariable(pReturn, &fieldEntry, AptInteger::Create(value));
}

/**
  \brief Adds a bool field to the object returned to ActionScript.
*/
// 0x837BD248
void AptBaseCmdTranslator::AddReturnParam(AptValue *pReturn, const char *field, bool value)
{
    EAStringC fieldEntry(field);

    AptExtObject::SetVariable(pReturn, &fieldEntry, AptBoolean::Create(value));
}

/**
  \brief Adds a float field to the object returned to ActionScript.
*/
// 0x837BD2A0
void AptBaseCmdTranslator::AddReturnParam(AptValue *pReturn, const char *field, float value)
{
    EAStringC fieldEntry(field);

    AptExtObject::SetVariable(pReturn, &fieldEntry, AptFloat::Create(value));
}

} // namespace FE
} // namespace Sk8
