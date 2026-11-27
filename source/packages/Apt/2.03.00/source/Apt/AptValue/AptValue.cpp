// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptValue: the base of every ActionScript value (reference counting, type flags, conversions to
/// integer, float, boolean and string, member lookup with the reserved names), and the set-up and
/// tear-down of Apt's shared values (undefined, the global objects, the built-in classes).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (the Apt 3.02.02
/// AptValue.cpp is the model; layout, names of statics and locals are reconstructions). The asserts
/// sit on the lines the binary passes (#line).
///
/// Reference counting: AddRef and Release count references in the value's 12-bit count. A value
/// whose count drops to zero is not deleted at once when it allows delayed deletion: it is pushed
/// to the deferred-release vector (gpValuesToRelease), and AptValueVector::ReleaseValues deletes it
/// at the end of the frame unless something referenced it again. A count that once reached
/// MAX_REFCOUNT is stuck there (the value is never deleted by Release); the garbage collector then
/// owns it. New values are pushed to the deferred vector by their constructor, so a value nothing
/// ever references is freed at the end of the frame too.
///
/// Differences from Apt 3.02.02 that the binary shows: no AptVFT_ExternalFunction, MovieClipLoader,
/// AptUtil or class names; the deferred vector is only used from the simulation thread (values made
/// on another thread are not pushed, values released on the render thread are deleted at once);
/// findChild has no bIsMember parameter and the built-in classes are set up from AptGlobal's hash.

#include "_Apt.h"
#include "string/StringPool.h"
#include "Display/AptRenderingContext.h"
#include "AptValue/AptValueVector.h"
#include "AptValue/AptCIH.h"
#include "AptValue/AptLookup.h"
#include "AptValue/AptRegister.h"
#include "AptObject/AptStringObject.h"
#include "AptObject/AptDate.h"
#include "AptObject/AptError.h"
#include "AptObject/AptMathObj.h"
#include "AptObject/AptKey.h"
#include "AptObject/AptGlobalObject.h"
#include "AptObject/AptGlobalExtensionObject.h"
#include "AptObject/AptScriptFunction.h"
#include "AptObjects.h"
#include "AptStd/aptmatrix.h"
#include "AptStd/aptcxform.h"
#include "eabase/eabase.h"
#include "eathread/eathread.h"

#include "AptValue/AptValue.inl"

////////////////////////////////////////////////////////////////////////////////////////////////////
// Reserved names
////////////////////////////////////////////////////////////////////////////////////////////////////

// The indexes ObjectIndex::in_word_set gives the reserved names findChild resolves itself
// (Objects::nIndex): _target, this, _root, Key, Math, _level0 to _level24, _parent, extern, super,
// _global, Mouse, String, Stage and the alternate input object.
static const int AptObject_target = 1;
static const int AptObjectthis = 2;
static const int AptObject_root = 3;
static const int AptObjectKey = 4;
static const int AptObjectMath = 5;
static const int AptObject_level0 = 6;
static const int AptObject_level1 = 7;
static const int AptObject_level2 = 8;
static const int AptObject_level3 = 9;
static const int AptObject_level4 = 10;
static const int AptObject_level5 = 11;
static const int AptObject_level6 = 12;
static const int AptObject_level7 = 13;
static const int AptObject_level8 = 14;
static const int AptObject_level9 = 15;
static const int AptObjectparent = 16;
static const int AptObjectextern = 17;
static const int AptObjectsuper = 18;
static const int AptObject_global = 19;
static const int AptObjectMouse = 20;
static const int AptObject_level10 = 21;
static const int AptObject_level11 = 22;
static const int AptObject_level12 = 23;
static const int AptObject_level13 = 24;
static const int AptObject_level14 = 25;
static const int AptObject_level15 = 26;
static const int AptObject_level16 = 27;
static const int AptObject_level17 = 28;
static const int AptObject_level18 = 29;
static const int AptObject_level19 = 30;
static const int AptObject_level20 = 31;
static const int AptObject_level21 = 32;
static const int AptObject_level22 = 33;
static const int AptObject_level23 = 34;
static const int AptObject_level24 = 35;
static const int AptObject_String = 36;
static const int AptObject_Stage = 37;
static const int AptObject_AlternateInput = 38;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Globals
////////////////////////////////////////////////////////////////////////////////////////////////////

// All are in Apt-xenon-BulkBuild.obj in the Skate 1 map; Apt 3.02.02 defines them here, in this
// order. Set up by AptValueInitialize, released by AptValueShutdown (the undefined and extern values
// by AptValueShutdownRemaining).

/// The identity transformations.
AptMatrix gIdentityMatrix;
AptCXForm gIdentityCXForm;

/// The native global functions setInterval, clearInterval, isNaN, unescape, escape, Boolean and
/// ASSetPropFlags (AptActionInterpreter's cbCallMethod_* callbacks).
AptNativeFunction *gpCBsetInterval;
AptNativeFunction *gpCBclearInterval;
AptNativeFunction *gpCBisNaN;
AptNativeFunction *gpCBunescape;
AptNativeFunction *gpCBescape;
AptNativeFunction *gpCBboolean;
AptNativeFunction *gpASSetPropFlags;

/// The global Math and Key objects.
AptMathObj *gpGlobalMathObject;
AptKey *gpGlobalKeyObject;
AptNone *gpUndefinedValue;
AptCIHNone *gpUndefinedCIH;
AptExtern *gpExternValue;
AptString *gpGlobalStringObject;

/// The current transformations of the renderer (matrix and color stacks).
AptRenderingContext *gpRenderingContext;
/// The prototypes of Object and MovieClip (cached for isMCInParentChain).
AptValue *gpGlobalObjectPrototype;
AptValue *gpGlobalMovieclipPrototype;

/// The classes registered with Object.registerClass (made by the first call), and the native
/// function that implements it.
AptNativeHash *gpObjRegistrationHash;
AptNativeFunction *gpObjRegistrationFunc;

int gbLeaksInPool;

bool AptValue::sbSuspendRefcountDeletions = false;

void (*AptValue::sReferenceRegistrationCb)(const AptValue *, AptValue *&, const char *, int) = NULL;

////////////////////////////////////////////////////////////////////////////////////////////////////
// Construction and flags
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Constructor: a defined value of the type with no references, allowed delayed deletion.

  Values made on the simulation thread are pushed to the deferred-release vector, so they are freed
  at the end of the frame if nothing references them by then; prototypes, script and native
  functions and extension objects are not (they live as long as their owners keep them).

  \param eType  The value's type.
*/
// 0x839FD4E0
AptValue::AptValue(AptVirtualFunctionTable_Indices eType)
{
    setVtblIndex(eType);
    setRefCount(0);
    setIsDefined(1);
    setGCMark(false);
    setGCRoot(0);
    SetAllowDelayedDeletion(true);
    ClearDestroyedGC();

    if (eType == AptVFT_Prototype || eType == AptVFT_ScriptFunction1 || eType == AptVFT_ScriptFunction2 ||
        eType == AptVFT_NativeFunction || eType == AptVFT_Extension)
    {
        ClearReleaseAtEnd();
    }
    else if (AptGetSimulationThreadID() == EA::Thread::GetThreadId())
    {
        SetReleaseAtEnd();
        gpValuesToRelease->PushValue(this);
    }
    SetMaxRefCountHit(false);
}

/**
  \brief Constructor of the character instance handles: like the other one, but never pushed to the
  deferred-release vector and not allowed delayed deletion.
  \param eType  The value's type.
  \param eCIH   CO_CIH.
*/
// 0x839F4718
AptValue::AptValue(AptVirtualFunctionTable_Indices eType, const CIH_ONLY eCIH)
{
    setVtblIndex(eType);
    setRefCount(0);
    setIsDefined(1);
    setGCMark(false);
    setGCRoot(0);
    SetAllowDelayedDeletion(false);
    ClearDestroyedGC();
    SetMaxRefCountHit(false);
    ClearReleaseAtEnd();
}

/**
  \brief Sets whether a release to zero may put the value on the deferred vector (else it is
  deleted at once).
  \param bAllowed  Whether delayed deletion is allowed.
*/
// 0x839E9530
void AptValue::SetAllowDelayedDeletion(bool bAllowed)
{
    mValueBitfield.mbAllowsDelayedDeletion = bAllowed ? 1 : 0;
}

/**
  \brief Sets the reference count; a count above MAX_REFCOUNT sticks at MAX_REFCOUNT and records
  that it was hit (the value is then never deleted by Release).
  \param n  The count.
*/
// 0x839E9550
void AptValue::setRefCount(unsigned int n)
{
    if (n > MAX_REFCOUNT)
    {
        SetMaxRefCountHit(true);
        n = MAX_REFCOUNT;
    }
    mValueBitfield.mnReferenceCount = n;
}

/**
  \brief Sets the value's type.
  \param n  The type (a real one: not AptVFT_xxx or AptVFT_NumVFTs).
*/
// 0x839E9578
void AptValue::setVtblIndex(AptVirtualFunctionTable_Indices n)
{
#line 353
    APT_ASSERT(n > AptVFT_xxx);
    APT_ASSERT(n < AptVFT_NumVFTs);
    mValueBitfield.meValueType = n;
}

/// Sets whether the value is defined.
// 0x839E95F0
void AptValue::setIsDefined(bool bDefined)
{
    mValueBitfield.mbIsDefined = bDefined ? 1 : 0;
}

/// Sets the garbage collector's mark (referenced in the current collection).
// 0x839E9610
void AptValue::setGCMark(bool bMark)
{
    mValueBitfield.mbHasRegisterReferenceMark = bMark ? 1 : 0;
}

/**
  \brief Sets the garbage collection root count (a root is never collected).
  \param nRoot  The count, at most MAX_GCROOT.
*/
// 0x839E9630
void AptValue::setGCRoot(unsigned int nRoot)
{
#line 433
    APT_ASSERT((nRoot >= 0) && (nRoot <= MAX_GCROOT));
    mValueBitfield.mnGCRootCount = nRoot;
}

/// Increments the garbage collection root count (not past MAX_GCROOT).
// 0x839E96A0
void AptValue::incGCRoot()
{
#line 460
    APT_ASSERT(mValueBitfield.mnGCRootCount < MAX_GCROOT);
    if (mValueBitfield.mnGCRootCount < MAX_GCROOT)
        mValueBitfield.mnGCRootCount++;
}

/// Decrements the garbage collection root count (not below 0).
// 0x839E9720
void AptValue::decGCRoot()
{
#line 490
    APT_ASSERT(mValueBitfield.mnGCRootCount > 0);
    if (mValueBitfield.mnGCRootCount > 0)
        mValueBitfield.mnGCRootCount--;
}

/// Records that DestroyGCPointers has run (the destructor asserts it).
// 0x839E97A0
void AptValue::SetDestroyedGC()
{
    mValueBitfield.mbDestroyedGC = 1;
}

/// Clears the DestroyGCPointers record (a new value).
// 0x839E97B0
void AptValue::ClearDestroyedGC()
{
    mValueBitfield.mbDestroyedGC = 0;
}

/// Records that the value is on the deferred-release vector.
// 0x839E97C0
void AptValue::SetReleaseAtEnd()
{
    mValueBitfield.mbIsInDeferredVector = 1;
}

/// Records that the value is no longer on the deferred-release vector.
// 0x839E97D0
void AptValue::ClearReleaseAtEnd()
{
    mValueBitfield.mbIsInDeferredVector = 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Conversions
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief The string of a string value or of a String object (asserts it is one of them).
  \return  The string value.
*/
// 0x839E97E0
AptString *AptValue::c_string() const
{
#line 630
    APT_ASSERT(isString());
    if (getVtblIndex() == AptVFT_StringValue)
    {
        return (AptString *)this;
    }
    return ((AptStringObject *)this)->mpStringObject;
}

/**
  \brief Converts the value to an integer: strings are parsed (hexadecimal with a "0x" prefix),
  floats are clamped to the integer range, any other defined value is 1, undefined 0.
  \return  The integer.
*/
// 0x839F4768
int AptValue::toInteger() const
{
    if (isUndefined())
    {
        return 0;
    }

    switch (getVtblIndex())
    {
        case AptVFT_StringObject:
        case AptVFT_StringValue:
        {
            AptString *pString = c_string();
            EAStringC *sBuf = pString->GetInternalString();
            if (sBuf->Size() > 2 && (*sBuf)[0] == '0' && (*sBuf)[1] == 'x')
            {
                return strtol(sBuf->c_str(), NULL, 16);
            }
            return atoi(sBuf->c_str());
        }
        case AptVFT_Boolean:
        {
            return ((AptBoolean *)this)->GetBool();
        }
        case AptVFT_Integer:
        {
            return ((AptInteger *)this)->GetInt();
        }
        case AptVFT_Float:
        {
            const float fVal = ((AptFloat *)this)->GetFloat();
#line 698
            APT_ASSERT((fVal <= (float)INT32_MAX && fVal >= (float)INT32_MIN) && "This float value does not lie in the integer value range; this may cause unexpected behaviour.");
            return (fVal > (float)INT32_MAX) ? INT32_MAX : (fVal < (float)INT32_MIN) ? INT32_MIN : (int)fVal;
        }
        default:
        {
            // Objects are "true" if they are defined (here: not the undefined value).
            return (this != gpUndefinedValue) ? 1 : 0;
        }
    }
}

/**
  \brief Converts the value to a float: strings are parsed, booleans are 1 or 0, any other defined
  value is 1, undefined 0.
  \return  The float.
*/
// 0x839F4998
float AptValue::toFloat() const
{
    if (isUndefined())
    {
        return 0.0f;
    }

    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_StringObject:
        {
            return (float)atof(c_string()->GetInternalString()->c_str());
        }
        case AptVFT_Boolean:
        {
            return c_boolean()->GetBool() ? 1.0f : 0.0f;
        }
        case AptVFT_Integer:
        {
            return (float)c_integer()->GetInt();
        }
        case AptVFT_Float:
        {
            return c_float()->GetFloat();
        }
        default:
        {
            // Objects are "true" if they are defined (here: not the undefined value).
            return (this != gpUndefinedValue) ? 1.0f : 0.0f;
        }
    }
}

/**
  \brief Converts the value to a boolean. Strings follow the movie's Flash version: in Flash 7 a
  string is true when it is not empty; before, it is converted to a number (hexadecimal with a "0x"
  prefix, else a float) and true when that is not 0.
  \return  The boolean.
*/
// 0x839F4B98
bool AptValue::toBool() const
{
    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_StringObject:
        {
            if (AptGetSwfVersion() == 7)
            {
                return !c_string()->GetInternalString()->IsEmpty();
            }

            AptString *pString = c_string();
            EAStringC *sBuf = pString->GetInternalString();
            if (sBuf->Size() > 2 && (*sBuf)[0] == '0' && (*sBuf)[1] == 'x')
            {
                return strtol(sBuf->c_str(), NULL, 16) != 0;
            }
            return (float)atof(c_string()->GetInternalString()->c_str()) != 0.0f;
        }
        case AptVFT_Boolean:
        {
            return c_boolean()->GetBool();
        }
        case AptVFT_Integer:
        {
            return c_integer()->GetInt() != 0;
        }
        case AptVFT_Float:
        {
            return c_float()->GetFloat() != 0.0f;
        }
        default:
        {
            // Objects are "true" if they are defined (here: not the undefined value).
            return this != gpUndefinedValue;
        }
    }
}

/**
  \brief Converts the value to a string (see toString(EAStringC &)) into a buffer.
  \param szBuf  The buffer; it must hold the whole string.
*/
// 0x83A26EE0
void AptValue::toString(char *szBuf) const
{
    EAStringC sBuf;
    toString(sBuf);
    strcpy(szBuf, sBuf.c_str());
}

/**
  \brief Converts the value to a string, as ActionScript's String(): "undefined" (Flash 7) or the
  empty string for undefined, "true"/"false", the number, the instance name of a movie clip, the
  elements of an array; a bracketed description of the type for the other objects.
  \param sBuf  Receives the string.
*/
// 0x83A21598
void AptValue::toString(EAStringC &sBuf) const
{
    if (isUndefined())
    {
        if (AptGetSwfVersion() == 7)
        {
            sBuf = *StringPool::GetString(SC_Undefined);
        }
        else
        {
            sBuf.Clear();
        }
        return;
    }

    // Large enough for every sprintf below.
    char szTemp[128];
    switch (getVtblIndex())
    {
        case AptVFT_StringValue:
        case AptVFT_StringObject:
        {
            sBuf = *(c_string()->GetInternalString());
            break;
        }
        case AptVFT_Boolean:
        {
            if (((AptBoolean *)this)->GetBool())
            {
                sBuf = *StringPool::GetString(SC_true);
            }
            else
            {
                sBuf = *StringPool::GetString(SC_false);
            }
            break;
        }
        case AptVFT_Integer:
        {
            sprintf(szTemp, "%d", ((AptInteger *)this)->GetInt());
            sBuf = szTemp;
            break;
        }
        case AptVFT_Float:
        {
            AptFloat *pF = (AptFloat *)this;
            // Whole numbers print without decimals, as in Flash.
            if (fmod(pF->GetFloat(), 1.f) == 0.f)
            {
                sprintf(szTemp, "%d", (int)pF->GetFloat());
            }
            else
            {
                sprintf(szTemp, "%f", pF->GetFloat());
            }
            sBuf = szTemp;
            break;
        }
        case AptVFT_Array:
        {
            AptArray *pA = c_array();
            pA->toString(sBuf);
            break;
        }
        case AptVFT_NativeFunction:
        {
            sprintf(szTemp, "[native function 0x%p]", c_nativefunction()->pFunc);
            sBuf = szTemp;
            break;
        }
        case AptVFT_ScriptFunction1:
        case AptVFT_ScriptFunction2:
        case AptVFT_ScriptFunctionByteCodeBlock:
        {
            sBuf = "[function]";
            break;
        }
        case AptVFT_Global:
        case AptVFT_Math:
        case AptVFT_Key:
        case AptVFT_Object:
        case AptVFT_TextFormat:
        case AptVFT_Stage:
        case AptVFT_Mouse:
        {
            sBuf = "[object Object]";
            break;
        }
        case AptVFT_Xml:
        case AptVFT_XmlAttributes:
        case AptVFT_XmlNode:
        {
            sBuf = "[object]";
            break;
        }
        case AptVFT_Prototype:
        {
            sBuf = "[object (prototype)]";
            break;
        }
        case AptVFT_Date:
        {
            // AptDate has no toString of its own in Apt 2.03: this calls AptValue::toString on the
            // date again (as the binary does).
            AptDate *pA = c_date();
            pA->toString(sBuf);
            break;
        }
        case AptVFT_MovieClip:
        {
            sBuf = "[MovieClip]";
            break;
        }
        case AptVFT_Register:
        {
            sBuf = "[Register]";
            break;
        }
        case AptVFT_Lookup:
        {
            sBuf = "[Lookup]";
            break;
        }
        case AptVFT_Extern:
        {
            sBuf = "[Extern]";
            break;
        }
        case AptVFT_FrameStack:
        {
            sBuf = "[FrameStack]";
            break;
        }
        case AptVFT_Extension:
        {
            sBuf = "[Extension]";
            break;
        }
        case AptVFT_GlobalExtension:
        {
            sBuf = "[GlobalExtension]";
            break;
        }
        case AptVFT_Error:
        {
            AptError *pError = (AptError *)this;
            sBuf = pError->msMessage;
            break;
        }
        case AptVFT_CharacterInstHandle:
        {
            // The name lookup only works on these instance types.
            AptCIH *pCIH = c_cih(false);
            if (pCIH->GetCharacterInst() == NULL)
                sBuf = pCIH->GetInstanceName();
            else if (pCIH->IsSpriteInstBase() || pCIH->IsButtonInst() || pCIH->IsDynamicTextInst() ||
                     pCIH->IsStaticTextInst() || pCIH->IsLevelInst())
                AptActionInterpreter::getName(c_cih(false), sBuf);
            else if (pCIH->IsShapeInst())
                sBuf = "Shape Instance";
            else
                sBuf = "No Instance Name";
            break;
        }
        default:
        {
            sprintf(szTemp, "[Type=0x%X]", getVtblIndex());
            sBuf = szTemp;
            break;
        }
    }
}

/**
  \brief Appends the value's members to a string as "{name=value,...}" (debug output; nothing for a
  value without members).
  \param sBuf  The string to append to.
*/
// 0x83A21CC0
void AptValue::dumpToString(EAStringC &sBuf)
{
    EAStringC string_value;

    AptNativeHash *pNativeHash = GetNativeHashVirtual();
    if (pNativeHash)
    {
        AptHashItem *pHashItem = pNativeHash->GetFirstItem();
        sBuf += "{";
        while (pHashItem != NULL)
        {
            sBuf += pHashItem->Key.c_str();
            sBuf += "=";
            pHashItem->mValue->toString(string_value);
            sBuf += string_value;
            pHashItem = pNativeHash->GetNextItem(pHashItem);
            if (pHashItem != NULL)
            {
                sBuf += ",";
            }
        }
        sBuf += "}";
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Set-up and tear-down
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief The constructor function of the built-in classes (Object, Array, ...): does nothing; the
  interpreter makes the objects itself.
  \return  Undefined.
*/
// 0x839E9858
static AptValue *_constructorObject(AptValue *pThis, int nParams)
{
    return gpUndefinedValue;
}

/**
  \brief Object.registerClass(name, constructor): registers (or, with a constructor of none,
  unregisters) the class a symbol name is instantiated as, in gpObjRegistrationHash (made by the
  first call).
  \param pThis    Unused.
  \param nParams  The number of arguments on the interpreter's stack (2).
  \return         True when the arguments were valid.
*/
// 0x83A1E5D0
static AptValue *_gObjRegistrationFunc(AptValue *pThis, int nParams)
{
    if (nParams != 2)
        return AptBoolean::Create(false);

    AptValue *pParam1 = gAptActionInterpreter.stackAt(0);
    if (pParam1->getIsDefined() && pParam1->isString())
    {
        AptValue *pParam2 = gAptActionInterpreter.stackAt(1);
        if (pParam1->isUndefined())
            return AptBoolean::Create(false);

        if (!gpObjRegistrationHash)
        {
            gpObjRegistrationHash = new AptNativeHash(APT_OBJECTHASHSIZE);
        }

        if (pParam2->isNone())
        {
            gpObjRegistrationHash->Unset(pParam1->c_string()->GetInternalString());
        }
        else
        {
            gpObjRegistrationHash->Set(pParam1->c_string()->GetInternalString(), pParam2);
        }
        return AptBoolean::Create(true);
    }
    return AptBoolean::Create(false);
}

/// The prototype of Object (cached to save constant lookups).
AptPrototype *gpObjectPrototype = NULL;

/**
  \brief Makes the built-in classes Object, Array, Date, TextFormat, MovieClip, XML, Error and
  String in _global: each is a native constructor function (_constructorObject) with a new
  prototype whose __proto__ is Object's prototype; all are garbage collection roots. Also makes
  Object.registerClass's function.
*/
// 0x83A1E708
static void _constructBuiltInObjects(void)
{
    gpValuesToRelease->ReleaseValues();

    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Object), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Array), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Date), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_TextFormat), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_MovieClip), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_XML), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_Error), new AptNativeFunction(_constructorObject));
    gpGlobalGlobalObject->Set(StringPool::GetString(SC_String), new AptNativeFunction(_constructorObject));

    AptValue *pObject = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Object));
    gpObjectPrototype = new AptPrototype();
    pObject->GetNativeHashVirtual()->SetPrototype(gpObjectPrototype);
    gpGlobalObjectPrototype = gpObjectPrototype;
    pObject->setGCRoot(1);
    gpObjectPrototype->setGCRoot(1);

    AptValue *pArray = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Array));
    AptPrototype *pArrayPrototype = new AptPrototype();
    pArray->GetNativeHashVirtual()->SetPrototype(pArrayPrototype);
    pArray->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    pArray->setGCRoot(1);
    pArrayPrototype->setGCRoot(1);

    AptValue *pDate = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Date));
    AptPrototype *pDatePrototype = new AptPrototype();
    pDate->GetNativeHashVirtual()->SetPrototype(pDatePrototype);
    pDate->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    pDate->setGCRoot(1);
    pDatePrototype->setGCRoot(1);

    AptValue *pTextFormat = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_TextFormat));
    AptPrototype *pTextFormatPrototype = new AptPrototype();
    pTextFormat->GetNativeHashVirtual()->SetPrototype(pTextFormatPrototype);
    pTextFormat->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    pTextFormat->setGCRoot(1);
    pTextFormatPrototype->setGCRoot(1);

    // MovieClip's prototype is cached too (isMCInParentChain).
    AptValue *pMovieClip = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_MovieClip));
    AptPrototype *pMovieClipPrototype = new AptPrototype();
    gpGlobalMovieclipPrototype = pMovieClipPrototype;
    pMovieClip->setGCRoot(1);
    pMovieClipPrototype->setGCRoot(1);
    pMovieClip->GetNativeHashVirtual()->SetPrototype(pMovieClipPrototype);
    pMovieClip->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);

    AptValue *pXml = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_XML));
    AptPrototype *pXmlPrototype = new AptPrototype();
    pXml->GetNativeHashVirtual()->SetPrototype(pXmlPrototype);
    pXml->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    pXml->setGCRoot(1);
    pXmlPrototype->setGCRoot(1);

    AptValue *pError = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_Error));
    AptPrototype *pErrorPrototype = new AptPrototype();
    pError->GetNativeHashVirtual()->SetPrototype(pErrorPrototype);
    pError->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    pError->setGCRoot(1);
    pErrorPrototype->setGCRoot(1);

    AptValue *pString = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_String));
    AptPrototype *pStringPrototype = new AptPrototype();
    pString->GetNativeHashVirtual()->SetPrototype(pStringPrototype);
    pString->GetNativeHashVirtual()->Set__Proto__(gpObjectPrototype);
    pString->setGCRoot(1);
    pStringPrototype->setGCRoot(1);

    gpObjRegistrationFunc = new AptNativeFunction(_gObjRegistrationFunc);
    gpObjRegistrationFunc->setGCRoot(1);
    gpObjRegistrationFunc->AddRef();

    gpValuesToRelease->ReleaseValues();
}

/**
  \brief Sets up the shared values: undefined, the pools of booleans, lookups and registers, the
  undefined character instance, the rendering context, extern, the global Math, Key, _global,
  extension and String objects, the built-in classes, the identity transformations and the native
  global functions. Each global object gets a reference so it is never released before shutdown.
*/
// 0x83A32128
void AptValueInitialize(void)
{
    gpUndefinedValue = new AptNone();
    AptBoolean::Initialize();
    AptLookup::Initialize();
    AptRegister::Initialize();
    AptCharacterHelper::Initialize();

    gpUndefinedCIH = new AptCIHNone();
    gpUndefinedCIH->SetInstanceName("EmptyCIH");

    gpRenderingContext = new AptRenderingContext();
    gpExternValue = new AptExtern();

    gpGlobalMathObject = new AptMathObj;
    gpGlobalMathObject->AddRef();

    gpGlobalKeyObject = new AptKey;
    gpGlobalKeyObject->AddRef();

    gpGlobalGlobalObject = new AptGlobal;
    gpGlobalGlobalObject->AddRef();

    gpGlobalExtensionObject = new AptGlobalExtensionObject;
    gpGlobalExtensionObject->AddRef();

    gpGlobalStringObject = AptString::Create();
    gpGlobalStringObject->setGCRoot(1);
    gpGlobalStringObject->AddRef(); // never deleted before shutdown

    // Made only when Object.registerClass is called.
    gpObjRegistrationHash = NULL;

    _constructBuiltInObjects();

    // Scale by 255 (1.0) in every channel, translate by 0.
    AptColorHelperScale &vColorMul4 = gIdentityCXForm.scale;
    AptColorHelperTranslate &vColorAdd4 = gIdentityCXForm.translate;
    vColorMul4.SetValuef(AptColorHelper::Red, 255.f);
    vColorMul4.SetValuef(AptColorHelper::Green, 255.f);
    vColorMul4.SetValuef(AptColorHelper::Blue, 255.f);
    vColorMul4.SetValuef(AptColorHelper::Alpha, 255.f);
    vColorAdd4.SetValuef(AptColorHelper::Red, 0.f);
    vColorAdd4.SetValuef(AptColorHelper::Green, 0.f);
    vColorAdd4.SetValuef(AptColorHelper::Blue, 0.f);
    vColorAdd4.SetValuef(AptColorHelper::Alpha, 0.f);

    gIdentityMatrix.a = 1.f;
    gIdentityMatrix.b = 0.f;
    gIdentityMatrix.c = 0.f;
    gIdentityMatrix.d = 1.f;
    gIdentityMatrix.tx = 0.f;
    gIdentityMatrix.ty = 0.f;

    gpCBsetInterval = new AptNativeFunction(AptActionInterpreter::cbCallMethod_setInterval);
    gpCBsetInterval->setGCRoot(1);
    gpCBsetInterval->AddRef();

    gpCBclearInterval = new AptNativeFunction(AptActionInterpreter::cbCallMethod_clearInterval);
    gpCBclearInterval->setGCRoot(1);
    gpCBclearInterval->AddRef();

    gpCBisNaN = new AptNativeFunction(AptActionInterpreter::cbCallMethod_isNaN);
    gpCBisNaN->setGCRoot(1);
    gpCBisNaN->AddRef();

    gpCBunescape = new AptNativeFunction(AptActionInterpreter::cbCallMethod_unescape);
    gpCBunescape->setGCRoot(1);
    gpCBunescape->AddRef();

    gpCBescape = new AptNativeFunction(AptActionInterpreter::cbCallMethod_escape);
    gpCBescape->setGCRoot(1);
    gpCBescape->AddRef();

    gpCBboolean = new AptNativeFunction(AptActionInterpreter::cbCallMethod_boolean);
    gpCBboolean->setGCRoot(1);
    gpCBboolean->AddRef();

    gpASSetPropFlags = new AptNativeFunction(AptActionInterpreter::cbCallMethod_ASSetPropFlags);
    gpASSetPropFlags->setGCRoot(1);
    gpASSetPropFlags->AddRef();

    memset(gAptActionInterpreter.apRegisters, 0, sizeof(gAptActionInterpreter.apRegisters));

    gpValuesToRelease->ReleaseValues();
}

/**
  \brief Undoes AptValueInitialize (except undefined, extern and the value pools: see
  AptValueShutdownRemaining): releases the global objects and functions and deletes the class
  registrations and the rendering context.
  \param bQuiet  Unused.
*/
// 0x83A19600
void AptValueShutdown(int bQuiet)
{
    if (gpObjRegistrationHash)
    {
        gpObjRegistrationHash->DestroyGCPointers();
        delete gpObjRegistrationHash;
        gpObjRegistrationHash = NULL;
    }

    gpGlobalExtensionObject->DestroyGCPointers();
    gpGlobalExtensionObject->Release();
    gpGlobalExtensionObject = NULL;

    gpGlobalGlobalObject->DestroyGCPointers();
    gpGlobalGlobalObject->Release();
    gpGlobalGlobalObject = NULL;

    gpGlobalMathObject->DestroyGCPointers();
    gpGlobalMathObject->Release();
    gpGlobalMathObject = NULL;

    gpGlobalKeyObject->DestroyGCPointers();
    gpGlobalKeyObject->Release();
    gpGlobalKeyObject = NULL;

    gpGlobalStringObject->DestroyGCPointers();
    gpGlobalStringObject->Release();
    gpGlobalStringObject = NULL;

    delete gpRenderingContext;

    gpCBsetInterval->DestroyGCPointers();
    gpCBsetInterval->Release();
    gpCBsetInterval = NULL;

    gpCBclearInterval->DestroyGCPointers();
    gpCBclearInterval->Release();
    gpCBclearInterval = NULL;

    gpCBisNaN->DestroyGCPointers();
    gpCBisNaN->Release();
    gpCBisNaN = NULL;

    gpCBunescape->DestroyGCPointers();
    gpCBunescape->Release();
    gpCBunescape = NULL;

    gpCBescape->DestroyGCPointers();
    gpCBescape->Release();
    gpCBescape = NULL;

    gpCBboolean->DestroyGCPointers();
    gpCBboolean->Release();
    gpCBboolean = NULL;

    gpASSetPropFlags->DestroyGCPointers();
    gpASSetPropFlags->Release();
    gpASSetPropFlags = NULL;

    gpObjRegistrationFunc->DestroyGCPointers();
    gpObjRegistrationFunc->Release();
    gpObjRegistrationFunc = NULL;
}

/// Deletes the values AptValueShutdown leaves (undefined, extern, the boolean, lookup and register
/// pools and the dynamic characters), at the very end of Apt's shutdown.
// 0x83A046A0
void AptValueShutdownRemaining()
{
    gpUndefinedValue->ForceDelete();
    AptBoolean::Shutdown();
    AptLookup::Shutdown();
    AptRegister::Shutdown();
    AptCharacterHelper::Shutdown();
    gpExternValue->ForceDelete();
}

/**
  \brief Encodes the value's members as "name=value&name=value" (LoadVars, the custom-control
  render data), without __proto__ and prototype.
  \return  The encoded members (empty for an undefined value or one without members).
*/
// 0x83A21D98
EAStringC AptValue::urlEncode()
{
    EAStringC sProperties;
    if (!getIsDefined())
    {
        return sProperties;
    }

    AptNativeHash *pObjHash = GetNativeHashVirtual();
    if (!pObjHash)
        return sProperties;

    EAStringC sValueBuf;
    for (AptHashItem *pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
    {
        // There is no DontEnum flag on the hash keys: these two are left out by name.
        if (pInitItem->Key.EqualNoCase(*StringPool::GetString(SC___proto__)) ||
            pInitItem->Key.EqualNoCase(*StringPool::GetString(SC_prototype)))
        {
            continue;
        }

        pInitItem->mValue->toString(sValueBuf);
        sProperties += pInitItem->Key;
        sProperties += "=";
        sProperties += sValueBuf;
        sProperties += "&";
    }

    sProperties.EndWithRemove("&");
    return sProperties;
}

/**
  \brief Encodes the custom-render properties of the value as "name=value&...": the members whose
  name starts with '_', except __proto__ and _type, that are not native functions.
  \return  The encoded properties (empty for an undefined value or one without members).
*/
// 0x83A21F50
EAStringC AptValue::urlEncodeCustomRender()
{
    EAStringC sProperties;
    if (!getIsDefined())
    {
        return sProperties;
    }

    AptNativeHash *pObjHash = GetNativeHashVirtual();
    if (!pObjHash)
        return sProperties;

    EAStringC sValueBuf;
    for (AptHashItem *pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
    {
        EAStringC strKey = pInitItem->Key;
        if (strKey[0] == '_')
        {
            const char *pStrBuffer = strKey.c_str() + 1;
            if (strcmp(pStrBuffer, "_proto__") == 0)
            {
                continue;
            }
            if (strcmp(pStrBuffer, "type") == 0)
            {
                continue;
            }

            AptValue *pValue = pInitItem->mValue;
            if (!pValue->isNativeFunction())
            {
                pValue->toString(sValueBuf);
                sProperties += strKey;
                sProperties += "=";
                sProperties += sValueBuf;
                sProperties += "&";
            }
        }
    }

    sProperties.EndWithRemove("&");
    return sProperties;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Lookup
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Finds a name in a scope: the reserved names (this, _root, _parent, super, _global, _levelN,
  Key, Math ...) resolve to what they stand for; any other name is looked up in the scope's
  members and along its __proto__ chain, then in the global extension object and in _global.
  \param pName  The name.
  \param pWith  The scope to search (a with() object), or NULL for this.
  \return       The value, or NULL (not found; also _target and the names that need a movie clip
                scope).
*/
// 0x83A30A40
AptValue *AptValue::findChild(const EAStringC *pName, AptValue *pWith)
{
    AptValue *pCur = pWith ? pWith : this;

    const char *szName = pName->c_str();
    Objects *pReserved = ObjectIndex::in_word_set(szName, pName->Size());
    if (pReserved)
    {
        switch (pReserved->nIndex)
        {
            case AptObjectthis:
            {
                // Super fix: "this" may be one of the super classes of the current this.
                AptValue *pValue = gAptActionInterpreter.thisStack.top();
                AptValue *pThis = this;
                if (pValue == pThis)
                    return pThis;

                // A with() object whose class hierarchy contains the current this stands for it.
                if (gAptActionInterpreter.withStack.size() > 0 && !gAptActionInterpreter.withStack.top()->isUndefined())
                {
                    AptValue *pWithStkTop = gAptActionInterpreter.withStack.top();
#line 1726
                    APT_ASSERT(pWithStkTop != NULL);
                    APT_ASSERT(pWithStkTop->ContainsNativeHashVirtual());
                    if (pValue == pWithStkTop)
                    {
                        return pValue;
                    }

                    AptNativeHash *pNativeHash = pWithStkTop->GetNativeHashVirtual();
                    while (pNativeHash)
                    {
                        AptValue *pTempValue = pNativeHash->Get__Proto__();
                        if (!pTempValue)
                            break;
                        if (pTempValue == pValue)
                            return pWithStkTop;
                        pNativeHash = pTempValue->GetNativeHashVirtual();
                    }
                }

                AptNativeHash *pNativeHash = pThis->GetNativeHashVirtual();
                while (pNativeHash)
                {
                    AptValue *pValue1 = pNativeHash->Get__Proto__();
                    if (!pValue1)
                        break;
                    if (pValue1 == pValue)
                        return this;
                    pNativeHash = pValue1->GetNativeHashVirtual();
                }
                return gAptActionInterpreter.thisStack.top();
            }

            case AptObject_root:
            {
                if (!pCur->isCIH(false))
                {
                    // Not a movie clip scope (an object's key handler, say): the root of the movie
                    // clip the running function belongs to, else level 0.
                    AptCIH *pParentAnim = gAptActionInterpreter.mpCurrentFunction->mpParentAnim;
                    if (pParentAnim && pParentAnim->isCIH(false))
                    {
                        while (pParentAnim->GetDisplayListParent())
                        {
                            pParentAnim = pParentAnim->GetDisplayListParent();
                        }
                        return pParentAnim;
                    }
                    return _AptGetAnimationAtLevel(0);
                }

                // (The binary tests isCIH() a second time here.)
                if (pCur->isCIH(false))
                {
                    AptCIH *pParentAnim = pCur->c_cih(false);
                    while (pParentAnim->GetDisplayListParent())
                    {
                        pParentAnim = pParentAnim->GetDisplayListParent();
                    }
                    return pParentAnim;
                }
                break;
            }

            case AptObject_global:
            {
                return gpGlobalGlobalObject;
            }

            case AptObjectKey:
            {
                return gpGlobalKeyObject;
            }

            case AptObjectMouse:
            {
                // No Mouse object in this build.
                return gpUndefinedValue;
            }

            case AptObject_AlternateInput:
            {
#line 1840
                APT_ASSERT(0 && "APT-Warning-AlternateInput object cannot be used as it is compiled out, make sure to compile with APT_ALTERNATE_INPUT defined in Aptdefine.h");
                break;
            }

            case AptObjectMath:
            {
                return gpGlobalMathObject;
            }

            case AptObject_String:
            {
                return gpGlobalStringObject;
            }

            case AptObject_Stage:
            {
#line 1876
                APT_ASSERT(0 && "APT-Warning-Stage object cannot be used as it is compiled out, make sure to compile with APT_USE_STAGE_OBJECT defined in Aptdefine.h");
                return gpUndefinedValue;
            }

            case AptObjectextern:
            {
                return gpExternValue;
            }

            case AptObjectsuper:
            {
                AptValue *pStackTop = gAptActionInterpreter.thisStack.top();
                AptNativeHash *pNativeHash = pStackTop->GetNativeHashVirtual();
                if (pNativeHash)
                {
                    AptValue *pValue = pNativeHash->Get__Proto__();
                    if (pValue)
                    {
                        if (pStackTop != this && !pStackTop->isCIH(false) && pStackTop->isMCInParentChain())
                        {
                            // An object made in the main instance: its class's super class.
                            if (pStackTop->isObject() && pStackTop->c_object()->getInMainInst())
                            {
                                pNativeHash = pValue->GetNativeHashVirtual();
                                if (pNativeHash)
                                {
                                    pValue = pNativeHash->Get__Proto__();
                                    if (pValue)
                                    {
                                        return pValue;
                                    }
                                }
                            }
                            return pValue;
                        }
                        else if (pStackTop->isPrototype())
                        {
                            return pValue;
                        }

                        // An AS 2.0 class (its prototype has a super constructor): when the call
                        // came through a with() on this object, skip one level so each super
                        // constructor runs once.
                        if (pValue->isPrototype() && pValue->c_prototype()->GetSuperConstructor())
                        {
                            if (gAptActionInterpreter.withStack.size() > 0 && gAptActionInterpreter.withStack.top() == pStackTop)
                            {
                                if (pStackTop->isCIH(false))
                                {
                                    if (!pStackTop->c_cih(false)->IsInCtor())
                                    {
                                        return pValue->GetNativeHashVirtual()->Get__Proto__();
                                    }
                                }
                                else if (pStackTop->isObject() && pStackTop->GetHasClass())
                                {
                                    return pValue->GetNativeHashVirtual()->Get__Proto__();
                                }
                            }
                            return pValue;
                        }

                        // An AS 1.0 class: the __proto__ of the __proto__.
                        pNativeHash = pValue->GetNativeHashVirtual();
                        if (pNativeHash)
                        {
                            pValue = pNativeHash->Get__Proto__();
                            if (pValue)
                            {
                                return pValue;
                            }
                        }
                    }
                }
                return gpUndefinedValue;
            }

            case AptObjectparent:
            {
                if (pCur->isCIH(false))
                {
                    return pCur->c_cih(false)->GetDisplayListParent();
                }
                break;
            }

            case AptObject_target:
            {
                return NULL;
            }

            case AptObject_level0:
            case AptObject_level1:
            case AptObject_level2:
            case AptObject_level3:
            case AptObject_level4:
            case AptObject_level5:
            case AptObject_level6:
            case AptObject_level7:
            case AptObject_level8:
            case AptObject_level9:
            case AptObject_level10:
            case AptObject_level11:
            case AptObject_level12:
            case AptObject_level13:
            case AptObject_level14:
            case AptObject_level15:
            case AptObject_level16:
            case AptObject_level17:
            case AptObject_level18:
            case AptObject_level19:
            case AptObject_level20:
            case AptObject_level21:
            case AptObject_level22:
            case AptObject_level23:
            case AptObject_level24:
            {
                // "_levelN": the number follows the six letters of "_level".
                const int nLevel = atoi(szName + 6);
                return _AptGetAnimationAtLevel(nLevel);
            }

            default:
            {
#line 2021
                APT_ASSERT(NOT_REACHED);
                break;
            }
        }
        return NULL;
    }

    if (pCur->isUndefined())
    {
        return NULL;
    }

    AptNativeHash *pNativeHash = pCur->GetNativeHashVirtual();
    while (pNativeHash)
    {
        AptValue *pRet = pNativeHash->Lookup(pName);
        if (pRet)
            return pRet;

        AptValue *pProto = pNativeHash->Get__Proto__();
        if (!pProto)
            break;
        pNativeHash = pProto->GetNativeHashVirtual();
    }

    AptValue *pRet = gpGlobalExtensionObject->Lookup(pName);
    // Inside a with() block the global scope is not searched.
    if (pRet == NULL && this != pWith)
    {
        pRet = gpGlobalGlobalObject->Lookup(pName);
    }
    return pRet;
}

/**
  \brief Whether MovieClip's prototype is in the value's __proto__ chain (before Object's).
  \return  1 if it is, else 0.
*/
// 0x839E9868
int AptValue::isMCInParentChain() const
{
    int iRet = 0;

    AptValue *pPrototypeMovieClip = gpGlobalMovieclipPrototype;
    AptValue *pPrototypeObject = gpGlobalObjectPrototype;
    if (this == pPrototypeMovieClip)
        return 1;

    AptNativeHash *pNativeHash = ((AptValue *)this)->GetNativeHashVirtual();
    while (pNativeHash)
    {
        AptValue *pValue = pNativeHash->Get__Proto__();
        if (!pValue)
            break;
        if (pValue == pPrototypeMovieClip)
            return 1;
        else if (pValue == pPrototypeObject)
            return 0;
        pNativeHash = pValue->GetNativeHashVirtual();
    }
    return iRet;
}

/**
  \brief Whether a script object can be made with this value's type (a class registered for it).
  \return  True for objects, strings, arrays, dates, text formats, movie clips, XML, errors and the
           native and script functions.
*/
// 0x839E9908
bool AptValue::CanCreateScriptObject() const
{
    switch (getVtblIndex())
    {
        case AptVFT_Object:
        case AptVFT_StringValue:
        case AptVFT_StringObject:
        case AptVFT_Array:
        case AptVFT_Date:
        case AptVFT_TextFormat:
        case AptVFT_MovieClip:
        case AptVFT_Xml:
        case AptVFT_Error:
        case AptVFT_NativeFunction:
        case AptVFT_ScriptFunction1:
        case AptVFT_ScriptFunction2:
            return true;
        default:
            return false;
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Reference counting
////////////////////////////////////////////////////////////////////////////////////////////////////

/// Adds a reference.
// 0x839F4DF0
void AptValue::AddRef()
{
    IncrementAptValue();
}

/**
  \brief Increments the reference count (sticking at MAX_REFCOUNT, see setRefCount).
  \return  The new count.
*/
// 0x839E99D8
int AptValue::IncrementAptValue()
{
    unsigned int n = getRefCount() + 1;
    if (n > MAX_REFCOUNT)
    {
        SetMaxRefCountHit(true);
        n = MAX_REFCOUNT;
    }
    mValueBitfield.mnReferenceCount = n;
    return n;
}

/**
  \brief Decrements the reference count.
  \return  The new count.
*/
// 0x839E9A10
int AptValue::DecrementAptValue()
{
    unsigned int n = getRefCount() - 1;
    mValueBitfield.mnReferenceCount = n;
    return n;
}

/**
  \brief Removes a reference. At zero (unless the garbage collector suspended deletions of collected
  values) the value is deleted, or put on the deferred-release vector when it allows delayed
  deletion: at once when released on the render thread or when the vector is full. A value whose
  count once hit MAX_REFCOUNT is never deleted here: its count goes back to MAX_REFCOUNT.
*/
// 0x839FD5B0
void AptValue::Release()
{
    const int nRefCount = DecrementAptValue();
#line 2379
    APT_ASSERT(nRefCount + 1 > 0);
    if (nRefCount == 0 && (sbSuspendRefcountDeletions == false || IsGarbageCollected() == false))
    {
        if (GetMaxRefCountHit())
        {
            // The real number of references is unknown.
            setRefCount(MAX_REFCOUNT);
            return;
        }

        if (GetAllowDelayedDeletion())
        {
            if (IsReleaseAtEnd() == false)
            {
                // The deferred vector belongs to the simulation thread.
                if (AptGetRenderThreadID() == EA::Thread::GetThreadId() || gpValuesToRelease->IsVectorFull())
                {
                    ForceDelete();
                }
                else
                {
                    SetReleaseAtEnd();
                    gpValuesToRelease->PushValue(this);
                }
            }
        }
        else
        {
            ForceDelete();
        }
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// AptValueWithHash
////////////////////////////////////////////////////////////////////////////////////////////////////

/// \return  The value's member hash.
// 0x839E9A30
AptNativeHash *AptValueWithHash::GetNativeHashVirtual()
{
    return &mNativeHash;
}

/// \return  True: the value has a member hash.
// 0x839E9A38
bool AptValueWithHash::ContainsNativeHashVirtual() const
{
    return true;
}

/// Registers the members with the garbage collector (marks them referenced).
// 0x839F4E20
void AptValueWithHash::RegisterReferences()
{
    mNativeHash.RegisterReferences(this);
}

/// Releases the members (before the value is deleted).
// 0x83A11DE0
void AptValueWithHash::DestroyGCPointers()
{
    AptValueGC::DestroyGCPointers();
    mNativeHash.DestroyGCPointers();
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// AptExtern
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief Setting a member of extern sets the game's extern variable of that name to the value as
  a string.
  \param pContext  Unused.
  \param pName     The variable name.
  \param pValue    The value.
  \return          True.
*/
// 0x83A22110
bool AptExtern::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
    EAStringC sBuf;
    pValue->toString(sBuf);
    gAptFuncs.pfnSetExternVariable(pName->c_str(), sBuf.c_str());
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// String helpers
////////////////////////////////////////////////////////////////////////////////////////////////////

/**
  \brief The value as a string without a copy when it is one.
  \param sPotentialBuffer  Receives the string when the value is not a string.
  \return                  The value's own string, or sPotentialBuffer.
*/
// 0x839E9A40
const EAStringC *AptValue::Get_ToString(EAStringC &sPotentialBuffer)
{
#line 2578
    APT_ASSERT(this);
    if (isString())
        return c_string()->GetInternalString();
    toString(sPotentialBuffer);
    return &sPotentialBuffer;
}

/**
  \brief Appends the value as a string.
  \param sString  The string to append to.
*/
// 0x83A22180
void AptValue::Append_ToString(EAStringC &sString) const
{
#line 2590
    APT_ASSERT(this);
    if (isString())
        sString += *(c_string()->GetInternalString());
    else if (sString.IsEmpty())
        toString(sString);
    else
    {
        EAStringC sAppend;
        toString(sAppend);
        sString += sAppend;
    }
}
