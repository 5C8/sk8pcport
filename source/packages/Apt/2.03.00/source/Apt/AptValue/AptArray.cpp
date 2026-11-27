// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptArray: the ActionScript Array object: element storage (grown in powers of two), garbage
/// collection, and the native methods concat ... slice found by objectMemberLookup through the
/// gperf table of AptArrayMembers.h.
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptValue/AptArray.cpp is the model and gives the definition order
/// (the .bss order of the psMethod_* pointers and the sort statics agrees). The binary's asserts
/// name this file "AptValue\AptArray.cpp" (a relative path); the #line directives give that name
/// and the binary's lines. Version 2.03 differences from 3.02.02: fewer asserts, no reference
/// registration check, no find functions, splice stores the deleted values as they are (NULL
/// included), a numeric member lookup does not test the context.

#include <stdlib.h>
#include <string.h>

#include "_Apt.h"
#include "_AptValue.h"
#include "AptValue/aptarray.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptstring.h"
#include "AptValue/AptArrayMembers.h"
#include "AptObject/AptNativeFunction.h"
#include "AptObject/AptScriptFunction.h"
#include "AptValue/AptCIH.h"
#include "_aptactions.h"

// ArrayMembers indexes of the properties (AptArrayMembers.h).
static const int AptArray_length = 1;
static const int AptArray_concat = 2;
static const int AptArray_join = 3;
static const int AptArray_pop = 4;
static const int AptArray_push = 5;
static const int AptArray_shift = 6;
static const int AptArray_unshift = 7;
static const int AptArray_reverse = 8;
static const int AptArray_sort = 9;
static const int AptArray_splice = 10;
static const int AptArray_slice = 11;
static const int AptArray_sortOn = 12;
static const int AptArray_toString = 13;

/// The smallest capacity an array allocates.
#define APTARRAY_START_SIZE 8

/**
  \brief Makes an array of the given values.
  \param nElements  The number of values.
  \param pAptValue  The values (each referenced).
*/
// 0x83A17E20
AptArray::AptArray(int nElements, AptValue **pAptValue)
    : AptObject(AptVFT_Array, nElements)
{
    mnCapacity = 0;
    mpValues = NULL;
    mnLength = nElements;

    _reserve(nElements);
    for (int i = 0; i < mnLength; i++)
    {
        SetAt(i, pAptValue[i]);
    }
}

/// Makes an empty array.
// 0x83A17F90
AptArray::AptArray()
    : AptObject(AptVFT_Array)
{
    mnCapacity = 0;
    mpValues = NULL;
    mnLength = 0;
}

/// Destroys the array. GC'd values are never released here: DestroyGCPointers must have run.
// 0x83A18068
AptArray::~AptArray()
{
#line 73 "AptValue\\AptArray.cpp"
    APT_ASSERT(mpValues   == NULL && "DestroyGCPointers Was not called on this object before deletion!");
    APT_ASSERT(mnLength   == 0    && "DestroyGCPointers Was not called on this object before deletion!");
    APT_ASSERT(mnCapacity == 0    && "DestroyGCPointers Was not called on this object before deletion!");
}

/**
  \brief Releases the native method objects (shutdown).
*/
// 0x839E64D8
void AptArray::CleanNativeFunctions()
{
    NATIVE_MEMBER_FUNCTION_DESTROY(concat);
    NATIVE_MEMBER_FUNCTION_DESTROY(join);
    NATIVE_MEMBER_FUNCTION_DESTROY(pop);
    NATIVE_MEMBER_FUNCTION_DESTROY(push);
    NATIVE_MEMBER_FUNCTION_DESTROY(shift);
    NATIVE_MEMBER_FUNCTION_DESTROY(unshift);
    NATIVE_MEMBER_FUNCTION_DESTROY(reverse);
    NATIVE_MEMBER_FUNCTION_DESTROY(sort);
    NATIVE_MEMBER_FUNCTION_DESTROY(splice);
    NATIVE_MEMBER_FUNCTION_DESTROY(slice);
    NATIVE_MEMBER_FUNCTION_DESTROY(sortOn);
}

/**
  \brief Releases the members and the values, and frees the value storage.
*/
// 0x83A18120
void AptArray::DestroyGCPointers()
{
    AptObject::DestroyGCPointers();

#line 132 "AptValue\\AptArray.cpp"
    APT_ASSERT(mpValues != NULL || mnLength == 0);
    APT_ASSERT(mnLength <= mnCapacity);

    for (int i = 0; i < mnLength; i++)
    {
        AptValue *pValue = mpValues[i];
        if (pValue)
        {
            _APT_DEC(pValue);
            mpValues[i] = NULL;
        }
    }

    if (mpValues)
    {
        gpNonGCPoolManager->SizeVerifyDeallocate(mpValues, mnCapacity * sizeof(AptValue *));
    }

    mpValues = NULL;
    mnLength = 0;
    mnCapacity = 0;
    return;
}

/**
  \brief Reads a value.
  \param nIndex  The index (asserted below the length).
  \return        The value (may be NULL), or undefined past the end.
*/
// 0x839E66B8
AptValue *AptArray::GetAt(const int nIndex) const
{
#line 175 "AptValue\\AptArray.cpp"
    APT_ASSERT(nIndex < mnLength);
    if (nIndex >= mnLength)
    {
        return gpUndefinedValue;
    }

    return mpValues[nIndex];
}

/**
  \brief Replaces a value inside the array (the length does not change).
  \param nIndex     The index (asserted below the length).
  \param pNewValue  The new value (referenced; the old one is released).
*/
// 0x839E6740
void AptArray::SetAt(const int nIndex, AptValue *const pNewValue)
{
#line 203 "AptValue\\AptArray.cpp"
    APT_ASSERT(pNewValue != NULL);
    APT_ASSERT(nIndex < mnLength);

    AptValue *pOldValue = mpValues[nIndex];
    _APT_INC(pNewValue);
    if (pOldValue)
    {
        _APT_DEC(pOldValue);
    }
    mpValues[nIndex] = pNewValue;
}

/**
  \brief Registers the garbage-collected values the array holds: its members and its values.
*/
// 0x839FD038
void AptArray::RegisterReferences()
{
    AptObject::RegisterReferences();

    for (int i = 0; i < mnLength; i++)
    {
        APT_REGISTER_REFERENCE_SAFE(mpValues[i], "Element", APT_REFREG_IS_APTVALUE);
    }
    return;
}

/**
  \brief Grows the value storage to hold at least nSize values: the capacity becomes the next
         power of two (at least APTARRAY_START_SIZE), new slots are undefined.
  \param nSize  The number of values needed.
*/
// 0x83A030F8
void AptArray::_reserve(int nSize)
{
    int nCapSize = 0;

    if (mnCapacity >= nSize)
    {
        return;
    }

    // Round up to a power of two
    nSize--;
    while (nSize)
    {
        nCapSize++;
        nSize >>= 1;
    }
    nCapSize = 1 << nCapSize;
    nCapSize = nCapSize < APTARRAY_START_SIZE ? APTARRAY_START_SIZE : nCapSize;

    AptValue **_aArray = (AptValue **)gpNonGCPoolManager->SizeVerifyAllocate(nCapSize * sizeof(AptValue *));
#line 294 "AptValue\\AptArray.cpp"
    APT_ASSERT(_aArray != NULL);

    if (mpValues)
    {
        memcpy(_aArray, mpValues, sizeof(AptValue *) * mnCapacity);
        gpNonGCPoolManager->SizeVerifyDeallocate(mpValues, mnCapacity * sizeof(AptValue *));
    }

    // Only the slots the copy did not fill are set to undefined
    for (int i = mnCapacity; i < nCapSize; i++)
    {
        _aArray[i] = gpUndefinedValue;
    }

    mpValues = _aArray;
    mnCapacity = nCapSize;
}

/**
  \brief Sets a value, growing the array as needed (negative indexes are ignored).
  \param nIndex  The index.
  \param pValue  The value (referenced).
*/
// 0x83A03200
void AptArray::set(int nIndex, AptValue *pValue)
{
    if (nIndex < 0)
    {
        return;
    }

    _reserve(nIndex + 1);

#line 341 "AptValue\\AptArray.cpp"
    APT_ASSERT(nIndex < mnCapacity);

    mnLength = (nIndex + 1) > mnLength ? (nIndex + 1) : mnLength;
    SetAt(nIndex, pValue);
}

/**
  \brief Reads a value.
  \param nIndex  The index.
  \return        The value, or undefined outside the array or for an empty slot.
*/
// 0x839E67F8
AptValue *AptArray::get(int nIndex)
{
    if (nIndex < 0 || nIndex >= mnLength)
    {
        return gpUndefinedValue;
    }

    AptValue *pValue = GetAt(nIndex);
    if (pValue == NULL)
    {
        pValue = gpUndefinedValue;
    }
    return (pValue);
}

/**
  \brief Writes the values as strings, separated by szSeparator.
  \param szBuf        Receives the text (must be large enough).
  \param szSeparator  The separator.
*/
// 0x83A18270
void AptArray::toString(char *szBuf, const char *szSeparator)
{
#line 406 "AptValue\\AptArray.cpp"
    APT_ASSERT(szSeparator);

    EAStringC sBuf;
    toString(sBuf, szSeparator);
    strcpy(szBuf, sBuf.ConstRawPtr());
}

/**
  \brief Writes the values as strings, separated by szSeparator.
  \param sBuf         Receives the text.
  \param szSeparator  The separator.
*/
// 0x83A10CD8
void AptArray::toString(EAStringC &sBuf, const char *szSeparator)
{
#line 436 "AptValue\\AptArray.cpp"
    APT_ASSERT(szSeparator);

    sBuf = "";

    for (int i = 0; i < mnLength; i++)
    {
        AptValue *pValue = GetAt(i);
        if (pValue != NULL)
        {
            TO_STRING(pValue, psVal);
            sBuf += *psVal;
        }

        if (i < mnLength - 1)
        {
            sBuf += szSeparator;
        }
    }
}

/**
  \brief Looks up a member: length and the native methods (exact case), an index ("0", "1" ...)
         or a member of the object's hash.
  \param pContext  The array the lookup is made on (NULL: only the hash is searched).
  \param pName     The member name.
  \return          The member, or NULL.
*/
// 0x83A28020
AptValue *AptArray::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    ArrayMembers *pProp = pContext ? ArrayMembersIndex::in_word_set(pName->c_str(), pName->Size()) : NULL;
    if (pProp)
    {
        switch (pProp->nIndex)
        {
            case AptArray_length:
            {
                return AptInteger::Create(mnLength);
            }
            break;
            case AptArray_concat:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(concat);
            }
            break;
            case AptArray_join:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(join);
            }
            break;
            case AptArray_toString:
            {
                // toString() is the same as join()
                NATIVE_MEMBER_FUNCTION_DISPATCH(join);
            }
            break;
            case AptArray_pop:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(pop);
            }
            break;
            case AptArray_push:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(push);
            }
            break;
            case AptArray_shift:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(shift);
            }
            break;
            case AptArray_unshift:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(unshift);
            }
            break;
            case AptArray_reverse:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(reverse);
            }
            break;
            case AptArray_sort:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(sort);
            }
            break;
            case AptArray_splice:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(splice);
            }
            break;
            case AptArray_slice:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(slice);
            }
            break;
            case AptArray_sortOn:
            {
                NATIVE_MEMBER_FUNCTION_DISPATCH(sortOn);
            }
        }
    }

#if defined(EA_DEBUG)
    // A member name in the wrong case is a script bug
    if ((pName->EqualNoCase("length")) ||
        (pName->EqualNoCase("concat")) ||
        (pName->EqualNoCase("join")) ||
        (pName->EqualNoCase("pop")) ||
        (pName->EqualNoCase("push")) ||
        (pName->EqualNoCase("shift")) ||
        (pName->EqualNoCase("unshift")) ||
        (pName->EqualNoCase("reverse")) ||
        (pName->EqualNoCase("sort")) ||
        (pName->EqualNoCase("splice")) ||
        (pName->EqualNoCase("slice")) ||
        (pName->EqualNoCase("sortOn")) ||
        (pName->EqualNoCase("toString")))
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "AptArray: Incorrect case for '%s'.\n", pName->c_str());
#line 584 "AptValue\\AptArray.cpp"
        APT_ASSERT(0);
    }
#endif

    // A name that is a whole number (it ended at the terminator and was not empty) is an index
    char *pEnd = 0;
    int nRet = strtol(pName->c_str(), &pEnd, 10);
    int nLen = pName->Size();
    if (nLen > 0 && (pEnd == pName->c_str() + nLen))
    {
        return pContext->c_array()->get(nRet);
    }

    return Lookup(pName);
}

/**
  \brief Checks whether a member name is an index.
  \param szName  The name.
  \return        1 if it reads as a number other than 0, or starts with '0'.
*/
// 0x839E6840
static int _isIndex(const char *szName)
{
    int nNum = atoi(szName);
    if (nNum == 0)
    {
        if (szName[0] == '0')
        {
            return 1;
        }
        return 0;
    }
    return 1;
}

/**
  \brief Sets a member: an index sets that value (undefined for NULL); other names are not set
         here.
  \param pContext  The array (asserted).
  \param pName     The member name.
  \param pValue    The value.
  \return          true if the name was an index.
*/
// 0x83A03288
bool AptArray::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
#line 633 "AptValue\\AptArray.cpp"
    APT_ASSERT(pContext->isArray());

    if (_isIndex(pName->c_str()))
    {
        int nNum = atoi(pName->c_str());
        pContext->c_array()->set(nNum, pValue == 0 ? gpUndefinedValue : pValue);
        return (true);
    }

    return (false);
}

/**
  \brief Array.concat: a new array of this array's values followed by the arguments (array
         arguments are flattened one level).
  \param pThis    The array.
  \param nParams  The number of arguments on the stack.
  \return         The new array, or undefined if this is not an array.
*/
// 0x83A18300
NATIVE_MEMBER_FUNCTION(AptArray, concat)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        AptArray *pNewArray = new AptArray();
        int i;

        // copy the original array
        for (i = 0; i < pArray->mnLength; i++)
        {
            pNewArray->set(pNewArray->mnLength, pArray->GetAt(i));
        }

        // flatten the concat parameters
        for (i = 0; i < nParams; i++)
        {
            AptValue *pValue = gAptActionInterpreter.stackAt(i);
            if (pValue->isArray())
            {
                AptArray *pArray2 = pValue->c_array();
                for (int j = 0; j < pArray2->mnLength; j++)
                {
                    pNewArray->set(pNewArray->mnLength, pArray2->GetAt(j));
                }
            }
            else
            {
                pNewArray->set(pNewArray->mnLength, pValue);
            }
        }
        return pNewArray;
    }

    return gpUndefinedValue;
}

/**
  \brief Array.join (and toString): the values as one string, separated by the argument (default
         ",").
  \param pThis    The array.
  \param nParams  The number of arguments on the stack.
  \return         A new string, or undefined if this is not an array.
*/
// 0x83A25110
NATIVE_MEMBER_FUNCTION(AptArray, join)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        EAStringC sBuf;
        EAStringC sSeparator;

        if (nParams > 0)
        {
            gAptActionInterpreter.stackAt(0)->toString(sSeparator);
            pArray->toString(sBuf, sSeparator.ConstRawPtr());
        }
        else
        {
            pArray->toString(sBuf);
        }

        AptString *pString = AptString::Create();
        pString->str = sBuf;
        return pString;
    }

    return gpUndefinedValue;
}

/**
  \brief Array.pop: removes the last value.
  \param pThis    The array.
  \param nParams  Not used.
  \return         The removed value (its reference passes to the caller), or undefined.
*/
// 0x839F3320
NATIVE_MEMBER_FUNCTION(AptArray, pop)
{
    AptValue *pRet = gpUndefinedValue;

    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        if (pArray->mnLength > 0)
        {
            pRet = pArray->get(pArray->mnLength - 1);
            // Not released here, or it would be destroyed before reaching the stack: the caller
            // (callMethod) releases it
            pArray->mnLength--;
            pArray->mpValues[pArray->mnLength] = NULL;
        }
    }

    return pRet;
}

/**
  \brief Array.push: appends the arguments.
  \param pThis    The array.
  \param nParams  The number of arguments on the stack.
  \return         The new length, or undefined if this is not an array.
*/
// 0x83A09680
NATIVE_MEMBER_FUNCTION(AptArray, push)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        for (int i = 0; i < nParams; i++)
        {
            pArray->set(pArray->mnLength, gAptActionInterpreter.stackAt(i));
        }
        return AptInteger::Create(pArray->mnLength);
    }

    return gpUndefinedValue;
}

/**
  \brief Array.shift: removes the first value.
  \param pThis    The array.
  \param nParams  Not used.
  \return         The removed value (its reference passes to the caller), or undefined.
*/
// 0x839F33B8
NATIVE_MEMBER_FUNCTION(AptArray, shift)
{
    AptValue *pRet = gpUndefinedValue;

    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        if (pArray->mnLength > 0)
        {
            pRet = pArray->get(0);
            pArray->mnLength--;
            // Not released here: the caller (callMethod) releases it
            if (pArray->mnLength)
            {
                memmove(&pArray->mpValues[0], &pArray->mpValues[1], sizeof(AptValue *) * pArray->mnLength);
            }
            pArray->mpValues[pArray->mnLength] = NULL;
        }
    }

    return pRet;
}

/**
  \brief Array.unshift: inserts the arguments at the start.
  \param pThis    The array.
  \param nParams  The number of arguments on the stack.
  \return         The new length, or undefined if this is not an array.
*/
// 0x83A097B0
NATIVE_MEMBER_FUNCTION(AptArray, unshift)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        pArray->_reserve(pArray->mnLength + nParams);
        if (nParams)
        {
            memmove(&pArray->mpValues[nParams], &pArray->mpValues[0], sizeof(AptValue *) * pArray->mnLength);
            pArray->mnLength += nParams;

            for (int i = 0; i < nParams; i++)
            {
                // The slot's old value moved: clear it so set does not release it
                pArray->mpValues[i] = NULL;
                pArray->set(i, gAptActionInterpreter.stackAt(i));
            }
        }
        return AptInteger::Create(pArray->mnLength);
    }

    return gpUndefinedValue;
}

/**
  \brief qsort comparison of Array.sort without a function: the values compare as strings (as in
         Flash: 11 < 2 < "Z" < "a").
  \param a  The first value's slot.
  \param b  The second value's slot.
  \return     strcmp's result.
*/
// 0x83A09888
int AptArray::defaultSortCompareFunc(const void *a, const void *b)
{
    AptValue *pA = *(AptValue **)a;
    AptValue *pB = *(AptValue **)b;

    TO_STRING(pA, psA);
    TO_STRING(pB, psB);
    return strcmp(*psA, *psB);
}

EAStringC strFieldName; // the field Array.sortOn sorts by (defaultSortOnCompareFunc reads it)

static AptValue *gpfnScriptSortFunctionFunction = 0; // the compare function of Array.sort
static AptCIH *gpfnScriptSortFunctionContext = 0;    // and the movie clip it runs in

/**
  \brief qsort comparison of Array.sort with a function: calls the script function with both
         values.
  \param a  The first value's slot.
  \param b  The second value's slot.
  \return     The function's result as an integer (0 without a function).
*/
// 0x83A1DA28
int AptArray::scriptFunctionSortFunc(const void *a, const void *b)
{
    if (!gpfnScriptSortFunctionFunction)
    {
        return 0;
    }

    AptValue *pA = *(AptValue **)a;
    AptValue *pB = *(AptValue **)b;

    APT_DEFINE_ACTION_SETUP(gpfnScriptSortFunctionContext, gpfnScriptSortFunctionFunction,
                            "AptArraySortScriptFunction", AptActionType_ArraySortFunction);
    void *pSavedValue = gAptActionInterpreter.PrepareForExecution(&oActionSetup);

    // The arguments are pushed last first
    gAptActionInterpreter.stackPush(pB);
    gAptActionInterpreter.stackPush(pA);
    gAptActionInterpreter.callFunction(gpfnScriptSortFunctionContext, gpfnScriptSortFunctionFunction, 2, NULL, NULL);

    int nResult = gAptActionInterpreter.stackAt(0)->toInteger();
    gAptActionInterpreter.stackPop();

    gAptActionInterpreter.CleanupAfterExecution(pSavedValue, &oActionSetup);
    return (nResult);
}

/**
  \brief Array.sort: sorts in place, as strings or by the compare function given.
  \param pThis    The array.
  \param nParams  The number of arguments on the stack (the compare function, if any).
  \return         Undefined.
*/
// 0x83A1DB00
NATIVE_MEMBER_FUNCTION(AptArray, sort)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        if (nParams == 0)
        {
            qsort(pArray->mpValues, pArray->mnLength, sizeof(AptValue *), defaultSortCompareFunc);
        }
        else
        {
            gpfnScriptSortFunctionFunction = gAptActionInterpreter.stackAt(0);
            gpfnScriptSortFunctionContext = gpfnScriptSortFunctionFunction->c_scriptfunction()->mpCIH;
            qsort(pArray->mpValues, pArray->mnLength, sizeof(AptValue *), scriptFunctionSortFunc);
        }
    }

    return gpUndefinedValue;
}

/**
  \brief qsort comparison of Array.sortOn: objects compare by the member strFieldName, arrays by
         the value at that index, as strings.
  \param a  The first value's slot.
  \param b  The second value's slot.
  \return     The comparison, or 0 when the field is missing (no sorting).
*/
// 0x83A09918
int AptArray::defaultSortOnCompareFunc(const void *a, const void *b)
{
    AptValue *pA = *(AptValue **)a;
    AptValue *pB = *(AptValue **)b;

    if (pA->isObject() && pB->isObject())
    {
        AptObject *pAObject = pA->c_object();
        AptObject *pBObject = pB->c_object();
        AptValue *pAValue = NULL;
        AptValue *pBValue = NULL;

        pAValue = pAObject->Lookup(&strFieldName);
        if (pAValue)
        {
            pBValue = pBObject->Lookup(&strFieldName);
            if (pBValue)
            {
                return defaultSortCompareFunc(&pAValue, &pBValue);
            }
        }
    }
    else if (pA->isArray() && pB->isArray())
    {
        AptValue *pAValue = NULL;
        AptValue *pBValue = NULL;

        pAValue = pA->c_array()->get(atoi(strFieldName));
        pBValue = pB->c_array()->get(atoi(strFieldName));
        return defaultSortCompareFunc(&pAValue, &pBValue);
    }
    else
    {
        // Other values have no fields to sort by
#line 902 "AptValue\\AptArray.cpp"
        APT_ASSERT(NOT_REACHED);
        return 0;
    }

    // The field is missing: compare equal (no sorting)
    return 0;
}

/**
  \brief Array.sortOn: sorts objects by one field (no sort options in Apt).
  \param pThis    The array.
  \param nParams  The number of arguments on the stack (the field name).
  \return         Undefined.
*/
// 0x83A25200
NATIVE_MEMBER_FUNCTION(AptArray, sortOn)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        if (nParams > 0)
        {
            // Apt does not support the other parameters (Array.NUMERIC ...)
#line 920 "AptValue\\AptArray.cpp"
            APT_ASSERT(nParams == 1);
            gAptActionInterpreter.stackAt(0)->toString(strFieldName);
            qsort(pArray->mpValues, pArray->mnLength, sizeof(AptValue *), defaultSortOnCompareFunc);
            strFieldName.Clear();
        }
    }

    return gpUndefinedValue;
}

/**
  \brief Array.reverse: reverses the values in place.
  \param pThis    The array.
  \param nParams  Not used.
  \return         The array, or undefined if this is not an array.
*/
// 0x839F3460
NATIVE_MEMBER_FUNCTION(AptArray, reverse)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        AptValue *pTemp;
        for (int i = 0; i < pArray->mnLength / 2; i++)
        {
            pTemp = pArray->mpValues[i];
            pArray->mpValues[i] = pArray->mpValues[pArray->mnLength - i - 1];
            pArray->mpValues[pArray->mnLength - i - 1] = pTemp;
        }
        return pThis;
    }

    return gpUndefinedValue;
}

/**
  \brief Array.splice(start [, deleteCount [, items...]]): removes values and inserts the items
         in their place.
  \param pThis    The array.
  \param nParams  The number of arguments on the stack.
  \return         A new array of the removed values, or undefined (no start, an undefined
                  argument, a negative delete count, not an array).
*/
// 0x83A18690
NATIVE_MEMBER_FUNCTION(AptArray, splice)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        if (nParams > 0)
        {
            AptValue *pStackValue = gAptActionInterpreter.stackAt(0);
            if (pStackValue->isUndefined())
            {
                return gpUndefinedValue;
            }

            int nStart = pStackValue->toInteger();
            if (nStart < 0)
            {
                // A negative start counts from the end
                nStart = pArray->mnLength + nStart;
                if (nStart < 0)
                {
                    nStart = 0;
                }
            }

            if (nStart >= pArray->mnLength)
            {
                nStart = pArray->mnLength;
            }

#line 982 "AptValue\\AptArray.cpp"
            APT_ASSERT( nStart <= pArray->mnLength );

            // How many values are deleted
            int nNumToDelete = pArray->mnLength - nStart;
            if (nParams > 1)
            {
                AptValue *pStackValue = gAptActionInterpreter.stackAt(1);
                if (pStackValue->isUndefined())
                {
                    return gpUndefinedValue;
                }
                else
                {
                    nNumToDelete = pStackValue->toInteger();
                    if (nNumToDelete > (pArray->mnLength - nStart))
                    {
                        nNumToDelete = pArray->mnLength - nStart;
                    }
                }
            }

#line 1002 "AptValue\\AptArray.cpp"
            APT_ASSERT( nStart >= 0 );
            APT_ASSERT( nStart <= pArray->mnLength );
            APT_ASSERT( nNumToDelete <= (pArray->mnLength - nStart) );

            // A negative delete count returns undefined
            if (nNumToDelete >= 0)
            {
                int i = 0;
                AptArray *pNewArray = new AptArray();

                if (nNumToDelete > 0)
                {
#line 1015 "AptValue\\AptArray.cpp"
                    APT_ASSERT( nStart < pArray->mnLength );

                    // The deleted values go to the returned array
                    for (i = 0; i < nNumToDelete; i++)
                    {
                        AptValue *pValue = pArray->GetAt(nStart + i);
                        pNewArray->set(pNewArray->mnLength, pValue);
                        if (pValue)
                        {
                            _APT_DEC(pValue);
                        }
                    }

                    // Close the gap left by the deleted values
                    memmove(&pArray->mpValues[nStart], &pArray->mpValues[nStart + nNumToDelete],
                            sizeof(AptValue *) * (pArray->mnLength - (nStart + nNumToDelete)));
                    for (i = 0; i < nNumToDelete; i++)
                    {
                        pArray->mpValues[(pArray->mnLength - nNumToDelete) + i] = NULL;
                    }
                    pArray->mnLength -= nNumToDelete;
                }

                if (nParams > 2)
                {
                    // The items to insert
                    int nNumToAdd = nParams - 2;
                    pArray->_reserve(pArray->mnLength + nNumToAdd);

#line 1045 "AptValue\\AptArray.cpp"
                    APT_ASSERT( nStart >= 0 );
                    if (pArray->mnLength - nStart > 0)
                    {
                        // Shift everything from nStart on right to make room for the items
                        memmove(&pArray->mpValues[nStart + nNumToAdd], &pArray->mpValues[nStart],
                                sizeof(AptValue *) * (pArray->mnLength - nStart));
                    }

                    pArray->mnLength += nNumToAdd;
#line 1055 "AptValue\\AptArray.cpp"
                    APT_ASSERT( nStart < pArray->mnLength );
                    APT_ASSERT( (nStart + nNumToAdd) <= pArray->mnLength );
                    for (i = 0; i < nNumToAdd; i++)
                    {
                        // The slot's old value moved: clear it so set does not release it
                        pArray->mpValues[nStart + i] = NULL;
                        pArray->set(nStart + i, gAptActionInterpreter.stackAt(i + 2));
                    }
                }

#line 1065 "AptValue\\AptArray.cpp"
                APT_ASSERT( pNewArray->mnLength == nNumToDelete );
                return pNewArray;
            }
        }
    }

    return gpUndefinedValue;
}

/**
  \brief Array.slice([start [, end]]): a new array of the values from start up to (not
         including) end; negative positions count from the end.
  \param pThis    The array.
  \param nParams  The number of arguments on the stack.
  \return         The new array, or undefined (start after end, negative positions left, not an
                  array).
*/
// 0x83A18A98
NATIVE_MEMBER_FUNCTION(AptArray, slice)
{
    if (pThis->isArray())
    {
        AptArray *pArray = pThis->c_array();
        AptArray *pNewArray = NULL;
        int i;

        int nStart = 0;              // default: the start
        int nEnd = pArray->mnLength; // default: the end

        if (nParams > 0)
        {
            nStart = gAptActionInterpreter.stackAt(0)->toInteger();
            if (nStart < 0)
            {
                nStart = pArray->mnLength + nStart;
            }
        }

        if (nParams > 1)
        {
            nEnd = gAptActionInterpreter.stackAt(1)->toInteger();
            if (nEnd < 0)
            {
                nEnd = pArray->mnLength + nEnd;
            }
            else if (nEnd > pArray->mnLength)
            {
                nEnd = pArray->mnLength;
            }
        }

        // nStart == nEnd is valid and gives an empty array
        if (nStart > nEnd || nStart < 0 || nEnd < 0)
        {
            return gpUndefinedValue;
        }

        pNewArray = new AptArray();
        for (i = nStart; i < nEnd; i++)
        {
            pNewArray->set(pNewArray->mnLength, pArray->GetAt(i));
        }
        return pNewArray;
    }

    return gpUndefinedValue;
}
