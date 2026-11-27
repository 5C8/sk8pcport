// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptActionInterpreter: Apt's ActionScript byte code interpreter (stream resolve and run, variable
/// lookup, function calls, the global callbacks such as setInterval and escape) and the handler of
/// every opcode (_FunctionAptAction*).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptActionInterpreter.cpp is the model and
/// gives the definition order. Asserts sit on the binary's lines (#line). Version 2.03 has no
/// function profiler, no debugger hooks, no PushRegister and no parseInt/parseFloat callbacks;
/// the AS2 checks test for SWF version 7 exactly. GetNextProto, HasMethodImplementation and
/// FindSuperImplementor (members in Apt 3.02.02) are file statics here (no symbols).

#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <ctype.h>

#include "aptdefine.h"
#include "aptstring/eastring.h"
#include "eabase/eabase.h"
#include "eathread/eathread.h"
#include "_Apt.h"
#include "_AptValue.h"
#include "AptValue/AptValueVector.h"
#include "AptValue/aptstring.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptfloat.h"
#include "AptValue/aptboolean.h"
#include "AptValue/AptCIH.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptCharacterInst.h"
#include "Display/AptDisplayList.h"
#include "string/StringPool.h"
#include "AptObject/AptScriptFunction.h"
#include "AptObject/AptGlobalObject.h"
#include "_AptFile.h"
#include "AptValue/AptLookup.h"
#include "AptValue/AptRegister.h"
#include "AptValue/aptarray.h"
#include "AptObject/AptNativeFunction.h"
#include "AptObject/AptStringObject.h"
#include "AptObject/AptDate.h"
#include "AptObject/AptError.h"
#include "AptObject/AptTextFormat.h"
#include "AptObject/AptMovieClip.h"
#include "AptObject/AptXml.h"
#include "_AptLoad.h"

#include "AptActionInterpreter.inl"

// Two floats closer than this compare equal (Equals; the binary compares in double precision).
#define APT_EPSILON     0.001

// The AS2 rules (undefined operands give undefined) apply to SWF 7 movies.
#define APT_AS2_SWF_VERSION     7

// The longest variable path / name getContext splits (its stack buffers; Apt 3.02.02
// APT_SCARY_MAX_NATIVE_STRING_LENGTH).
enum { kAptMaxPathLength = 256 };

// Rounds an instruction pointer up to the 4-byte alignment of the opcode operands.
#define _TONEXTALIGNED(_) { _ = (unsigned char *)((((uintptr_t)_) + 3) & ~3); }

/// The prefix of a getURL target that sends an fscommand to the game.
const char *FSCOMMAND = "FSCommand:";

/**
  \brief Tells whether a value is not a number (isNaN): numbers are numbers; a string is one when
         it is a hexadecimal "0x..." number, or when its first and last characters can belong to
         a number and the rest are digits with at most one '.' and an exponent 'e' (followed by
         a sign or a digit); undefined is a number before SWF 7; everything else is not.
  \param pValue  The value.
  \return        True when it is not a number.
*/
// 0x83A22310
static bool _isNaN(AptValue *pValue)
{
    if (pValue->isInteger() || pValue->isFloat())
    {
        return false;
    }
    if (pValue->isString())
    {
        EAStringC szBuf;
        pValue->toString(szBuf);
        if (szBuf.GetInternalSize() == 0)
        {
            return true;        // empty string: not a number
        }

        // a hexadecimal number ("0x" and at least one more character, all valid) is a number;
        // binary: an invalid one is checked as a decimal number next
        if (szBuf.c_str()[0] == '0' && szBuf.GetInternalSize() > 2 && szBuf.c_str()[1] == 'x')
        {
            char *pBuf;
            strtol(szBuf.c_str(), &pBuf, 16);
            if (*pBuf == 0)
            {
                return false;
            }
        }

        bool bFloat = false;    // only one dot is allowed
        unsigned char c = szBuf.c_str()[szBuf.GetInternalSize() - 1];
        if (c != '-' && c != '+' && c != 'e' && c != '.' && !isdigit(c))
        {
            return true;        // the last character is not valid
        }
        c = szBuf.c_str()[0];
        if (c != '.' && c != '-' && c != '+' && !isdigit(c))
        {
            return true;        // the first character is not valid
        }
        for (unsigned int i = 1; i < szBuf.GetInternalSize(); ++i)
        {
            c = szBuf.c_str()[i];
            if (c == '.' && !bFloat)
            {
                bFloat = true;
            }
            else if (c == 'e' && i != 1)
            {
                if (i == 2 && (szBuf.c_str()[0] == '+' || szBuf.c_str()[0] == '-'))
                {
                    return true;    // a sign without digits before the e
                }
                if (i + 1 < szBuf.GetInternalSize())
                {
                    c = szBuf.c_str()[i + 1];
                    if (c != '-' && c != '+' && !isdigit(c))
                    {
                        return true;    // the character after the e is not valid
                    }
                    ++i;
                }
            }
            else if (!isdigit(c))
            {
                return true;
            }
        }
        return false;
    }
    if (pValue->isUndefined() || pValue->isNone())
    {
        // undefined is a number before SWF 7
        return (AptGetSwfVersion() == APT_AS2_SWF_VERSION);
    }
    return true;
}

/// The action interpreter.
AptActionInterpreter gAptActionInterpreter;

/// The names of the movie clip properties, indexed by the property number of GetProperty and
/// SetProperty (values dumped from the binary, 0x844ACF08).
static StringCode gaszPropertyNames[22] =
{
    SC__x,
    SC__y,
    SC__xscale,
    SC__yscale,
    SC__currentframe,
    SC__totalframes,
    SC__alpha,
    SC__visible,
    SC__width,
    SC__height,
    SC__rotation,
    SC__target,
    SC__framesloaded,
    SC__name,
    SC__droptarget,
    SC__url,
    SC__highquality,
    SC__focusrect,
    SC__soundbuftime,
    SC__quality,
    SC__xmouse,
    SC__ymouse,
};

/**
  \brief Sets up the interpreter's stacks with the sizes Apt was initialized with.
  \param aptInitParms  The parameters passed to AptInitialize.
*/
// 0x83A05620
void AptActionInterpreter::initialize(const AptInitParmsT &aptInitParms)
{
    stack.Init(aptInitParms.iStackSize);
    withStack.init(aptInitParms.iCallStackDepth);
    setTargetStack.init(aptInitParms.iCallStackDepth);
    thisStack.init(aptInitParms.iCallStackDepth);
    createdObjectsStack.init(aptInitParms.iCallStackDepth);
    bShutDown = false;
    mnStackFrameBase = 0;
    mbSkipTraceBytecodes = aptInitParms.bSkipTraceBytecodes;
    debugCallStack.Init(aptInitParms.iCallStackDepth);
    AptScriptFunctionBase::InitializeStaticData(aptInitParms);
}

/// Frees the interpreter's stacks.
// 0x83A056B8
void AptActionInterpreter::shutdown(void)
{
    stack.Shutdown();
    withStack.shutdown();
    setTargetStack.shutdown();
    thisStack.shutdown();
    createdObjectsStack.shutdown();
    AptScriptFunctionBase::ShutdownStaticData();
    debugCallStack.Shutdown();
#line 303
    APT_ASSERT(mnStackFrameBase == 0);
}

/**
  \brief Pushes a stream operand: a constant pool lookup or a register pushes the value it
         stands for, any other value itself.
  \param pValue  The operand.
*/
// 0x839F6AF0
void AptActionInterpreter::stackPushIndirect(AptValue *const pValue)
{
#line 331
    APT_ASSERT(pValue);
    AptValue *pPushValue;
    if (pValue->isLookup())
    {
        pPushValue = constantPool.apItems[pValue->c_lookup()->nLookup];
    }
    else if (pValue->isRegister())
    {
        int iRegNum = pValue->c_register()->nVal;
#line 341
        APT_ASSERT(iRegNum >= 0);
        pPushValue = AptScriptFunctionBase::GetRegisterValue(iRegNum);
    }
    else
    {
        pPushValue = pValue;
    }
    stack.Push(pPushValue);
}

// Resolves or unresolves (bUnresolve) a pointer operand of the stream against pBase.
#define APT_RU(_item_) if (bUnresolve) APT_UNRESOLVE(_item_) else APT_RESOLVE(_item_)

/**
  \brief Walks an action stream and turns its pointer operands from offsets into pointers
         (resolve: the Push constants become values, strings from the string pool) or back
         (unresolve, aConstantFile NULL: the values are released and replaced by their constant
         indices again).
  \param aActionStream           The stream.
  \param pBase                   The start of the movie data the offsets are relative to.
  \param aConstantFile           The movie's constants, or NULL to unresolve.
  \param pnCurrentConstantIndex  The index of the next constant; advanced over the Push operands.
*/
// 0x83A1A1C0
void AptActionInterpreter::_parseStream(unsigned char *aActionStream, unsigned char *pBase, AptConstFile *aConstantFile, int *pnCurrentConstantIndex)
{
    int bUnresolve = (aConstantFile == 0);
    unsigned char *pInstruction = aActionStream;
    if (!bUnresolve)
    {
        gpValuesToRelease->ReleaseValues();
    }

    for (;;)
    {
        Actions eAction = static_cast<Actions>(*pInstruction++);
#line 401
        APT_ASSERT(sGlobalTable[eAction].mCheckAlignment == eAction);
        if (eAction == AptActionEnd)
        {
            break;
        }

        switch (eAction)
        {
            case AptActionDictCallFuncPop:
            case AptActionDictCallFuncSetVar:
            case AptActionDictCallMethodPop:
            case AptActionDictCallMethodSetVar:
            case AptActionPushByte:
            case AptActionStringDictByteGetVar:
            case AptActionStringDictByteGetMember:
            case AptActionPushStringDictByte:
            {
                pInstruction++;
                break;
            }
            case AptActionPushWord:
            case AptActionPushStringDictWord:
            {
                pInstruction += 2;
                break;
            }
            case AptActionPushString:
            case AptActionPushStringGetVar:
            case AptActionPushStringGetMember:
            case AptActionPushStringSetVar:
            case AptActionPushStringSetMember:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_PushString *pData = (AptAction_PushString *)pInstruction;
                pInstruction += sizeof(AptAction_PushString);
                APT_RU(pData->szStringToBePushed);
                break;
            }
            case AptActionPush:
            case AptActionDefineDictionary:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_Push *pData = (AptAction_Push *)pInstruction;
                pInstruction += sizeof(AptAction_Push);
                if (!bUnresolve)
                {
                    APT_RESOLVE(pData->items.apItems);
                    for (int i = 0; i < pData->items.nItems; i++)
                    {
                        int nConstTableIndex = (int)pData->items.apItems[i];
#line 559
                        APT_ASSERT(nConstTableIndex == *pnCurrentConstantIndex);
                        (*pnCurrentConstantIndex)++;
                        AptVirtualFunctionTable_Indices eType = aConstantFile->aConstants[nConstTableIndex].eType;
                        AptValue *pAtom = NULL;
                        if (eType == AptVFT_StringValue)
                        {
                            // the strings are offsets into the constant file
                            unsigned char *pBase = (unsigned char *)aConstantFile;
                            APT_RESOLVE(aConstantFile->aConstants[nConstTableIndex].szString);
                            pAtom = StringPool::GetFromPool(aConstantFile->aConstants[nConstTableIndex].szString);
                            APT_UNRESOLVE(aConstantFile->aConstants[nConstTableIndex].szString);
                        }
                        else
                        {
                            switch (eType)
                            {
                                case AptVFT_Float:
                                {
                                    float f = aConstantFile->aConstants[nConstTableIndex].fFloat;
                                    if (f == 0.f)
                                    {
                                        pAtom = AptInteger::Create(0);
                                    }
                                    else
                                    {
                                        pAtom = AptFloat::Create(aConstantFile->aConstants[nConstTableIndex].fFloat);
                                    }
                                    break;
                                }
                                case AptVFT_Integer:
                                {
                                    pAtom = AptInteger::Create(aConstantFile->aConstants[nConstTableIndex].nInteger);
                                    break;
                                }
                                case AptVFT_Lookup:
                                {
                                    pAtom = AptLookup::Create(aConstantFile->aConstants[nConstTableIndex].nLookup);
                                    break;
                                }
                                case AptVFT_Boolean:
                                {
                                    pAtom = AptBoolean::Create(aConstantFile->aConstants[nConstTableIndex].bBoolean != 0);
                                    break;
                                }
                                case AptVFT_Register:
                                {
                                    pAtom = AptRegister::Create(aConstantFile->aConstants[nConstTableIndex].nRegister);
                                    break;
                                }
                                case AptVFT_None:
                                {
                                    pAtom = gpUndefinedValue;
                                    break;
                                }
                                default:
                                    break;
                            }
                        }
#line 618
                        APT_ASSERT(pAtom);
                        pData->items.apItems[i] = pAtom;
                        if (pAtom->isString() == false)
                        {
                            pAtom->AddRef();
                        }
                        // creating the values queues temporaries: release them now and then
                        if ((i % 16) == 0)
                        {
                            gpValuesToRelease->ReleaseValues();
                        }
                    }
                }
                else
                {
                    for (int i = 0; i < pData->items.nItems; i++)
                    {
                        AptValue *pValue = pData->items.apItems[i];
                        if (pValue->isString())
                        {
                            StringPool::RemoveFromPool(pValue->c_string());
                        }
                        else
                        {
                            pValue->Release();
                        }
                        pData->items.apItems[i] = (AptValue *)(*pnCurrentConstantIndex);
                        (*pnCurrentConstantIndex)++;
                    }
                }
                if (bUnresolve)
                {
                    APT_UNRESOLVE(pData->items.apItems);
                }
                break;
            }
            case AptActionBranchIfTrue:
            case AptActionBranchAlways:
            case AptActionBranchIfFalse:
            {
                _TONEXTALIGNED(pInstruction);
                pInstruction += sizeof(AptAction_BranchAddress);
                break;
            }
            case AptActionGetUrl:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_GetUrl *pData = (AptAction_GetUrl *)pInstruction;
                pInstruction += sizeof(AptAction_GetUrl);
                APT_RU(pData->szUrl);
                APT_RU(pData->szWin);
                break;
            }
            case AptActionGotoFrame:
            {
                _TONEXTALIGNED(pInstruction);
                pInstruction += sizeof(AptAction_GotoFrame);
                break;
            }
            case AptActionGotoFrame2:
            {
                _TONEXTALIGNED(pInstruction);
                pInstruction += sizeof(AptAction_GotoFrame2);
                break;
            }
            case AptActionSetTarget:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_SetTarget *pData = (AptAction_SetTarget *)pInstruction;
                pInstruction += sizeof(AptAction_SetTarget);
                APT_RU(pData->szTarget);
                break;
            }
            case AptActionGotoLabel:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_GotoLabel *pData = (AptAction_GotoLabel *)pInstruction;
                pInstruction += sizeof(AptAction_GotoLabel);
                APT_RU(pData->szLabel);
                break;
            }
            case AptActionDefineFunction:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_DefineFunction *pData = (AptAction_DefineFunction *)pInstruction;
                pInstruction += sizeof(AptAction_DefineFunction);
                APT_RU(pData->szName);
                if (!bUnresolve)
                {
                    APT_RESOLVE(pData->aszParams);
                }
                for (int i = 0; i < pData->nParams; i++)
                {
                    APT_RU(pData->aszParams[i]);
                }
                if (bUnresolve)
                {
                    // the function's constant pool is built when it is defined: mark it unset
                    APT_UNRESOLVE(pData->aszParams);
                    pData->constantPool.nItems = 0x98765432;
                    pData->constantPool.apItems = (AptValue **)0x12345678;
                }
                break;
            }
            case AptActionStoreRegister:
            {
                _TONEXTALIGNED(pInstruction);
                pInstruction += sizeof(AptAction_StoreRegister);
                break;
            }
            case AptActionWith:
            {
                // the end of the with block is relative to the end of the operand
                _TONEXTALIGNED(pInstruction);
                AptAction_With *pData = (AptAction_With *)pInstruction;
                pInstruction += sizeof(AptAction_With);
                if (bUnresolve)
                {
                    pData->pEnd = (unsigned char *)(pData->pEnd - (intptr_t)pInstruction);
                }
                else
                {
                    pData->pEnd = (unsigned char *)(pInstruction + (intptr_t)pData->pEnd);
                }
                break;
            }
            case AptActionDefineFunction2:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_DefineFunction2 *pData = (AptAction_DefineFunction2 *)pInstruction;
                pInstruction += sizeof(AptAction_DefineFunction2);
                APT_RU(pData->szName);
                if (!bUnresolve)
                {
                    APT_RESOLVE(pData->aszParams);
                }
                for (int i = 0; i < pData->nParams; i++)
                {
                    APT_RU(pData->aszParams[i].szParamName);
                }
                if (bUnresolve)
                {
                    APT_UNRESOLVE(pData->aszParams);
                    pData->constantPool.nItems = 0x98765432;
                    pData->constantPool.apItems = (AptValue **)0x12345678;
                }
                break;
            }
            case AptActionTry:
            {
                _TONEXTALIGNED(pInstruction);
                AptAction_TryCatchFinallyBlock *pData = (AptAction_TryCatchFinallyBlock *)pInstruction;
                pInstruction += sizeof(AptAction_TryCatchFinallyBlock);
                if (!pData->putCaughtObjectInRegister())
                {
                    APT_RU(pData->szCaughtVarName);
                }
                break;
            }
            case AptActionPushDWord:
            case AptActionPushFloat:
            case AptActionTraceStart:
            {
                pInstruction += 4;
                break;
            }
            default:
                // no operand, or none with pointers
                break;
        }
        if (!bUnresolve)
        {
            gpValuesToRelease->ReleaseValues();
        }
    }
}

/**
  \brief Turns a resolved action stream back into offsets (see _parseStream).
  \param aActionStream           The stream.
  \param pBase                   The start of the movie data.
  \param pnCurrentConstantIndex  The index of the next constant.
*/
// 0x83A1A9D8
void AptActionInterpreter::unresolveStream(unsigned char *aActionStream, unsigned char *pBase, int *pnCurrentConstantIndex)
{
    _parseStream(aActionStream, pBase, 0, pnCurrentConstantIndex);
}

/**
  \brief Resolves an action stream of loaded movie data (see _parseStream).
  \param aActionStream           The stream.
  \param pBase                   The start of the movie data.
  \param aConstantFile           The movie's constants.
  \param pnCurrentConstantIndex  The index of the next constant.
*/
// 0x83A1A9E8
void AptActionInterpreter::resolveStream(unsigned char *aActionStream, unsigned char *pBase, AptConstFile *aConstantFile, int *pnCurrentConstantIndex)
{
#line 1248
    APT_ASSERT(aActionStream);
    APT_ASSERT(pBase);
    APT_ASSERT(aConstantFile);
    _parseStream(aActionStream, pBase, aConstantFile, pnCurrentConstantIndex);
}

/**
  \brief loadVariables(): asks the game for a URL encoded variable list ("a=1&b=2") and sets
         each variable in the context.
  \param pContext  The context the variables are set in.
  \param pWith     The with object.
  \param pURL      The URL handed to the game's pfnLoadVariables, or NULL to call
                   pfnLoadVariablesNULL (LoadVars.sendAndLoad).
*/
// 0x83A3A5A0
void AptActionInterpreter::loadVariables(AptValue *pContext, AptValue *pWith, const EAStringC *pURL)
{
    AptValue *pValue = NULL;
    if (pURL == NULL)
    {
#line 1290
        APT_ASSERT(gAptFuncs.pfnLoadVariablesNULL);
        pValue = gAptFuncs.pfnLoadVariablesNULL();
    }
    else
    {
        pValue = gAptFuncs.pfnLoadVariables(pURL->c_str());
    }

    EAStringC loadVarsString;
    pValue->Append_ToString(loadVarsString);
    const char *szCur = loadVarsString.c_str();
    EAStringC sKey;
    EAStringC sValue;
    for (;;)
    {
        szCur = urlDecode(szCur, sKey, sValue);
        if (!szCur)
        {
            break;
        }
        if (sKey.IsEmpty())
        {
            AptDebuggerPrint(kAptDebugMsgDebugLvl, "loadVariable for '%s' returned empty variable name\n", pURL->c_str());
            continue;       // don't try setting nothing
        }
        AptString *pVariable = AptString::Create();
        *pVariable->GetInternalString() = sValue;     // str is protected
        setVariable(pContext, pWith, &sKey, pVariable, true);
    }
}

/**
  \brief Finds the object a path names ("a.b", "/a:b", ...).
  \param pCurrentContext  The context the path starts from.
  \param pWith            The with object.
  \param pPathName        The path.
  \return                 The object (an empty path gives the context), or NULL when the path
                          names no object.
*/
// 0x83A3A748
AptValue *AptActionInterpreter::getObject(AptValue *pCurrentContext, AptValue *pWith, const EAStringC *pPathName)
{
    if (pPathName->Size() == 0)
    {
        return pCurrentContext;
    }

    EAStringC sVar;
    AptValue *pContext;
    getContext(pCurrentContext, pWith, pPathName, &pContext, sVar);
    if (pContext)
    {
        AptValue *pValue = pContext->findChild(&sVar, pWith);
        if (pValue && pValue->ContainsNativeHashVirtual())
        {
            return pValue;
        }
    }
    return NULL;
}

/**
  \brief Splits a variable path into the object that holds the variable and the variable's
         name; a simple name (no '.', ':', '/' or other character below '0') outside a with
         block is the name itself in the current context.
  \param pCurrentContext  The context the path starts from.
  \param pWith            The with object.
  \param pVarName         The path.
  \param ppContext        Receives the object holding the variable (NULL when the path is bad).
  \param sName            Receives the variable's name.
  \return                 Whether the path started at the root ('/').
*/
// 0x83A33220
bool AptActionInterpreter::getContext(AptValue *pCurrentContext, AptValue *pWith, const EAStringC *pVarName, AptValue **ppContext, EAStringC &sName)
{
    const char *pBuffer = pVarName->c_str();
    char cCar;
    bool bSimple = true;
    for (;;)
    {
        cCar = *pBuffer++;
        if (cCar == 0)
        {
            break;
        }
        if (cCar < '0')
        {
            bSimple = false;
            break;
        }
        if (cCar == ':')
        {
            bSimple = false;
            break;
        }
    }
    if (bSimple && (pWith == NULL))
    {
        sName = *pVarName;
        *ppContext = pCurrentContext;
        return false;
    }

    char szBuf[kAptMaxPathLength];
    bool bRet = getContext(pCurrentContext, pWith, pVarName, ppContext, szBuf);
    sName = szBuf;
    return bRet;
}

/**
  \brief Splits a variable path into the object that holds the variable and the variable's
         name: '/' starts at the root movie, "a.b" and "a:b" step into children ("..", the
         parent, stays in the name), the with object only applies to the first step.
  \param pCurrentContext  The context the path starts from.
  \param pWith            The with object.
  \param pVarName         The path.
  \param ppContext        Receives the object holding the variable (NULL when the path is bad).
  \param szName           Receives the variable's name (kAptMaxPathLength characters).
  \return                 Whether the path started at the root ('/').
*/
// 0x83A311D0
bool AptActionInterpreter::getContext(AptValue *pCurrentContext, AptValue *pWith, const EAStringC *pVarName, AptValue **ppContext, char *szName)
{
    const char *pCurChar;
    AptValue *pContext = pCurrentContext;
    AptValue *pNewContext;
    bool bId = false;
    const char *szVarName = pVarName->c_str();

    szName[0] = '\0';
    if (szVarName[0] == '/')
    {
        // get root
        pContext = GetTargetSim()->GetAnimationTarget()->GetDisplayList()->pState->GetFirstItem();
        pCurChar = &szVarName[1];
        *ppContext = pContext;
        bId = true;
    }
    else
    {
        *ppContext = pCurrentContext;
        pCurChar = &szVarName[0];
    }

    char szNextDir[kAptMaxPathLength];
    char *pNextDir = szNextDir;
    for (;;)
    {
        switch (*pCurChar)
        {
            case '.':
                if (pCurChar[1] == '.')
                {
                    *pNextDir++ = *pCurChar++;
                    *pNextDir++ = *pCurChar++;
                    continue;
                }
                else if (pCurChar[1] == '\0')
                {
                    // a trailing '.' names nothing
                    *ppContext = NULL;
                    return (bId);
                }
                *pNextDir = 0;
                {
                    EAStringC strNextDir(szNextDir);
                    pContext = pContext->findChild(&strNextDir, pWith);
                }
                pWith = NULL;
                if (pContext == NULL)
                {
                    *ppContext = NULL;
                    return (bId);
                }
                pCurChar++;
                pNextDir = szNextDir;
                break;
            case ':':
                *pNextDir = 0;
                {
                    EAStringC strNextDir(szNextDir);
                    pNewContext = pContext->findChild(&strNextDir, pWith);
                }
                pWith = NULL;
                if (pNewContext)
                {
                    *ppContext = pNewContext;
                    strcpy(szName, pCurChar + 1);
                    return (bId);
                }
                pCurChar++;
                pNextDir = szNextDir;
                break;
            case '\0':
                *pNextDir = 0;
                *ppContext = pWith ? pWith : pContext;
                strcpy(szName, szNextDir);
                return (bId);
            default:
                *pNextDir++ = *pCurChar++;
                break;
        }
    }
}

/**
  \brief Sets a variable: a member of the object the path names (objectMemberSet first, for the
         built-in members), else (bGlobal) the running function's scope chain, the object's
         hash, or the function's movie clip; local variables (bGlobal false) go to the running
         function's scope.
  \param pCurrentContext       The context the path starts from.
  \param pWith                 The with object.
  \param pVarName              The variable's path.
  \param pValue                The new value.
  \param bGlobal               Not a local variable (DefineLocal passes false).
  \param bLookInFunctionScope  Look in the running function's scope chain first.
  \param bIsMember             pVarName is a member name of pCurrentContext, not a path.
  \return                      false when there is no object to set the variable in (or it is a shape).
*/
// 0x83A33318
bool AptActionInterpreter::setVariable(AptValue *pCurrentContext, AptValue *pWith, const EAStringC *pVarName, AptValue *pValue, int bGlobal, int bLookInFunctionScope, int bIsMember)
{
    AptValue *pContext;
    EAStringC sVar;
    if (bIsMember == false)
    {
        getContext(pCurrentContext, pWith, pVarName, &pContext, sVar);
    }
    else
    {
        pContext = pCurrentContext;
        sVar = *pVarName;
    }

    if (pContext == NULL)
    {
        return false;
    }
    if (pContext->isCIH() && pContext->c_cih(false)->IsShapeInst())
    {
        return false;
    }

    if (pContext->isUndefined() == false)
    {
        if (pContext->objectMemberSet(pContext, &sVar, pValue))
        {
            return (true);
        }
    }

    if (bGlobal)
    {
        if (bLookInFunctionScope && mpCurrentFunction)
        {
            if (mpCurrentFunction->SetWhereExistsInScopeChain(&sVar, pValue))
            {
                return (true);
            }
        }

        AptNativeHash *pNativeHash = pContext->GetNativeHashVirtual();
        if (pContext == pWith && pValue == NULL)
        {
            // deleting a with object's variable it does not have: delete it in the context
            AptValue *pLookupValue = pNativeHash->Lookup(&sVar);
            if (!pLookupValue)
            {
                pNativeHash = pCurrentContext->GetNativeHashVirtual();
            }
        }

        if (pNativeHash != NULL)
        {
            pNativeHash->Set(&sVar, pValue);
            pNativeHash->UpdateObjectMethods(pContext, &sVar, (pValue == NULL || pValue->isUndefined()) ? 1 : 0);
            if ((pContext == gpGlobalObjectPrototype) && pValue->isScriptFunction())
            {
                // a function set on Object.prototype: its prototype must not inherit from itself
                pValue->GetNativeHashVirtual()->GetPrototype()->GetNativeHashVirtual()->Set__Proto__(NULL);
            }
        }
        else
        {
            if (!pContext->isCIH() && (mpCurrentFunction) && !bIsMember)
            {
                AptNativeHash *pThisNativeHash = mpCurrentFunction->mpParentAnim->GetNativeHashVirtual();
                if (pThisNativeHash != NULL)
                {
                    pThisNativeHash->Set(&sVar, pValue);
                }
            }
            else if (pContext->isCIH() && pContext->c_cih(false)->IsButtonInst())
            {
#line 1645
                APT_ASSERT(false && "SHOULD NOT GET HERE ANYMORE");
                AptNativeHash *pParentNativeHash = pContext->c_cih(false)->GetDisplayListParent()->GetNativeHash();
                if (pParentNativeHash != NULL)
                {
                    pParentNativeHash->Set(&sVar, pValue);
                }
            }
        }
    }
    else
    {
        if (mpCurrentFunction)
        {
            mpCurrentFunction->SetInLocalScope(&sVar, pValue);
        }
        else
        {
            AptNativeHash *pNativeHash = pContext->GetNativeHashVirtual();
            if (pNativeHash != NULL)
            {
                pNativeHash->Set(&sVar, pValue);
                pNativeHash->UpdateObjectMethods(pContext, &sVar, (pValue == NULL || pValue->isUndefined()) ? 1 : 0);
            }
        }
    }
    return (true);
}

/**
  \brief setInterval(function, interval, params...) or setInterval(object, "method", interval,
         params...): starts a timer in a free slot of the target's interval timers.
  \param pContext  Unused.
  \param nParams   The number of arguments on the stack.
  \return          The timer's id, or undefined (no callback, or every timer in use).
*/
// 0x83A313B8
AptValue *AptActionInterpreter::cbCallMethod_setInterval(AptValue *pContext, int nParams)
{
#line 1680
    APT_ASSERT(nParams >= 2);
    AptValue *pCBValue = gAptActionInterpreter.stackAt(0);
    AptValue *pIntervalValue = gAptActionInterpreter.stackAt(1);
    int i;
    int nParamStart = 2;        // where the parameters for the callback start on the stack

    if (pCBValue->isUndefined())
    {
        AptDebuggerPrint(kAptDebugMsgDefaultLvl, "[INTERVAL] Undefined callback specified for setInterval, returning undefined.\n");
        return gpUndefinedValue;
    }

    int nIntervalId = AptIntervalTimer::GenerateId();
    for (i = 0; i < GetTargetSim()->GetAnimationTarget()->GetMaxIntervalTimers(); i++)
    {
        if (!GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].bValid)
        {
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].bValid = true;
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pContext = gpUndefinedValue;
            if (!pCBValue->isScriptFunction() && !pCBValue->isNativeFunction())
            {
                // an object and the name of its method: the method runs with the object as "this"
#line 1713
                APT_ASSERT(pCBValue->isObject() || pCBValue->c_cih(false)->IsSpriteInst() || pCBValue->c_cih(false)->IsAnimationInst());
                AptValue *pTemp = pCBValue;
                pIntervalValue = gAptActionInterpreter.stackAt(2);
                AptString *pStringLevel1 = (AptString *)gAptActionInterpreter.stackAt(1);
                pCBValue = pCBValue->findChild(pStringLevel1->GetInternalString(), NULL);
#line 1722
                APT_ASSERT(pCBValue);
                nParamStart = 3;
#line 1730
                APT_ASSERT(pCBValue->isScriptFunction() && !pCBValue->isNativeFunction());
                GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pContext = pTemp;
            }
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pCBFunction = pCBValue;
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pCBFunction->AddRef();
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pContext->AddRef();
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].fInterval = pIntervalValue->toFloat();
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].fCurTime = GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].fInterval;
            GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].nIntervalId = nIntervalId;
            if (nParams > nParamStart)
            {
                for (int j = 0; j < nParams - nParamStart; j++)
                {
                    GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pParams.push(gAptActionInterpreter.stackAt(j + nParamStart));
                }
            }
            break;
        }
    }

    if (i == GetTargetSim()->GetAnimationTarget()->GetMaxIntervalTimers())
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "[INTERVAL] <WARNING> Maximum number of interval timers reached. Returning undefined.\n");
        return gpUndefinedValue;
    }
    return AptInteger::Create(nIntervalId);
}

/**
  \brief clearInterval(id): stops the timer with that id.
  \param pContext  Unused.
  \param nParams   The number of arguments on the stack.
  \return          undefined.
*/
// 0x839FDBC8
AptValue *AptActionInterpreter::cbCallMethod_clearInterval(AptValue *pContext, int nParams)
{
    AptValue *pIndex = gAptActionInterpreter.stackAt(0);
    if (!pIndex->isUndefined())
    {
        int nIntervalId = pIndex->toInteger();
        for (int i = 0; i < GetTargetSim()->GetAnimationTarget()->GetMaxIntervalTimers(); i++)
        {
            if (GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].bValid &&
                GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].nIntervalId == nIntervalId)
            {
                GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pCBFunction->Release();
                if (GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pContext)
                {
                    GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].pContext->Release();
                }
                GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].bValid = false;
                GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].CleanParams();
                GetTargetSim()->GetAnimationTarget()->GetIntervalTimers()[i].nIntervalId = 0;
            }
        }
    }
    return gpUndefinedValue;
}

/**
  \brief hitTest(x, y[, shapeFlag]): whether the point is inside the clip's bounding rectangle
         (the shape flag is read but not used).
  \param pCIH     The clip.
  \param nParams  The number of arguments on the stack.
  \return         1 when the point is inside, else undefined.
*/
// 0x83A05740
AptValue *AptActionInterpreter::cbCallMethod_hitTest(AptCIH *pCIH, int nParams)
{
    AptValue *pRet = gpUndefinedValue;
    if (nParams == 1)
    {
        // hitTest(target) is not supported
    }
    else if (nParams > 1)
    {
        float fX, fY;
        fX = gAptActionInterpreter.stackAt(0)->toFloat();
        fY = gAptActionInterpreter.stackAt(1)->toFloat();
        if (nParams > 2)
        {
            gAptActionInterpreter.stackAt(2)->toInteger();      // shapeFlag
        }

        AptRect rect;
        pCIH->GetBoundingRect(&rect);
        if (fX >= rect.fLeft && fX <= rect.fRight &&
            fY >= rect.fTop && fY <= rect.fBottom)
        {
            pRet = AptInteger::Create(1);
        }
    }
    return pRet;
}

/**
  \brief isNaN(value).
  \param pContext  Unused.
  \param nParams   The number of arguments on the stack.
  \return          Whether the value is not a number (true without an argument).
*/
// 0x83A22578
AptValue *AptActionInterpreter::cbCallMethod_isNaN(AptValue *pContext, int nParams)
{
#line 1840
    APT_ASSERT(nParams <= 1);
    if (nParams == 0)
    {
        return AptBoolean::Create(true);
    }
    AptValue *pValue = gAptActionInterpreter.stackAt(0);
    return AptBoolean::Create(_isNaN(pValue));
}

void _unEscape(EAStringC &sEsc);
void _escape(EAStringC &sEsc);

/**
  \brief unescape(string): decodes the %XX escapes of a string.
  \param pContext  Unused.
  \param nParams   The number of arguments on the stack.
  \return          The decoded string (empty when the argument is not a string).
*/
// 0x83A225F8
AptValue *AptActionInterpreter::cbCallMethod_unescape(AptValue *pContext, int nParams)
{
#line 1857
    APT_ASSERT(nParams <= 1);
    AptString *pRetValue = AptString::Create();
    AptValue *pValue = gAptActionInterpreter.stackAt(0);
    if (pValue->isString())
    {
        EAStringC szBuf;
        pValue->toString(szBuf);
        _unEscape(szBuf);
        *pRetValue->GetInternalString() = szBuf;
    }
    return pRetValue;
}

/**
  \brief escape(string): encodes the characters of a string that are not letters or digits as
         %XX.
  \param pContext  Unused.
  \param nParams   The number of arguments on the stack.
  \return          The encoded string (empty when there is no string argument).
*/
// 0x83A226D0
AptValue *AptActionInterpreter::cbCallMethod_escape(AptValue *pContext, int nParams)
{
#line 1881
    APT_ASSERT(nParams <= 1);
    AptString *pRetValue = AptString::Create();
    if (nParams == 0)
    {
        return pRetValue;
    }
    AptValue *pValue = gAptActionInterpreter.stackAt(0);
    if (pValue->isString())
    {
        EAStringC szBuf;
        pValue->toString(szBuf);
        _escape(szBuf);
        *pRetValue->GetInternalString() += szBuf;
    }
    return pRetValue;
}

/**
  \brief Boolean(value): clips and objects are true, undefined false, numbers true when not 0,
         numeric strings by their value, booleans themselves, other strings (SWF 7) true when
         not empty.
  \param pContext  Unused.
  \param nParams   The number of arguments on the stack.
  \return          The boolean, or undefined without an argument.
*/
// 0x83A227A0
AptValue *AptActionInterpreter::cbCallMethod_boolean(AptValue *pContext, int nParams)
{
#line 1907
    APT_ASSERT(nParams <= 1);
    if (nParams == 0)
    {
        return gpUndefinedValue;
    }

    AptValue *pValue = gAptActionInterpreter.stackAt(0);
    if (pValue->isCIH() || pValue->isObject())
    {
        return (AptBoolean::Create(true));
    }
    else if (pValue == gpUndefinedValue)
    {
        return (AptBoolean::Create(false));
    }
    else if (!pValue->isFloat() && !pValue->isInteger())
    {
        if (!_isNaN(pValue))
        {
            // a string holding a number
            if (pValue->toFloat())
            {
                return (AptBoolean::Create(true));
            }
        }
        else if (pValue->isBoolean())
        {
            return (AptBoolean::Create(pValue->c_boolean()->GetBool()));
        }
        else if (pValue->isString())
        {
            if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
            {
                bool bEmpty = pValue->c_string()->GetInternalString()->IsEmpty();
                return AptBoolean::Create(!bEmpty);
            }
        }
        return (AptBoolean::Create(false));
    }
    else if (pValue->isFloat() || pValue->isInteger())
    {
        if (pValue->toFloat())
        {
            return (AptBoolean::Create(true));
        }
        else
        {
            return (AptBoolean::Create(false));
        }
    }
    return (AptBoolean::Create(false));
}

/**
  \brief ASSetPropFlags(object, properties, set[, clear]): not implemented.
  \param pContext  Unused.
  \param nParams   The number of arguments on the stack.
  \return          undefined.
*/
// 0x839EBAF0
AptValue *AptActionInterpreter::cbCallMethod_ASSetPropFlags(AptValue *pContext, int nParams)
{
#line 2093
    APT_ASSERT(nParams <= 3);
    return gpUndefinedValue;
}

/// The separator of the paths _getNameString builds: slash ("/a/b", getName2) or dot ("_level0.a.b", getName).
enum NameStringType
{
    NameString_Slash,
    NameString_Dot
};

/**
  \brief Appends the path of a clip to a string: the parent's path, then the clip's instance
         name (a nameless clip is named "instance<depth>" here and added to its parent);
         a root clip gives "_level<depth>" (in slash form only below level 0).
  \param pContext         The clip.
  \param sBuf             The string the path is appended to.
  \param eNameStringType  The separator.
*/
// 0x83A1F348
static void _getNameString(AptCIH *pContext, EAStringC &sBuf, NameStringType eNameStringType)
{
#line 2102
    APT_ASSERT(pContext->IsSpriteInstBase() || pContext->IsButtonInst() || pContext->IsLevelInst() || pContext->IsDynamicTextInst());
    const char *szSep = (eNameStringType == NameString_Slash ? "/" : ".");
    if (pContext->GetDisplayListParent() == NULL)
    {
#line 2107
        APT_ASSERT(pContext->IsSpriteInstBase() || pContext->IsButtonInst() || pContext->IsLevelInst() || pContext->IsDynamicTextInst());
        if ((eNameStringType == NameString_Slash && pContext->GetDepth() != 0)
            || (eNameStringType == NameString_Dot))
        {
            char szTemp[16];
            sprintf(szTemp, "_level%d", pContext->GetDepth());
            sBuf = szTemp;
        }
        return;
    }
    else
    {
        // get the name of everything up to pContext
        AptCIH *pParent = pContext->GetDisplayListParent();
        _getNameString(pParent, sBuf, eNameStringType);
        if (pContext->GetInstanceName().IsEmpty() == false)
        {
            sBuf += szSep + pContext->GetInstanceName();
        }
        else
        {
            // Flash names a nameless clip "instance<n>"; the depth stands in for n
            int nInstanceNumber = pContext->GetDepth();
            EAStringC sNewName;
            sBuf += szSep;
            sNewName.Format("instance%ld", nInstanceNumber);
            sBuf += sNewName;
            pContext->SetInstanceName(sNewName);
            pParent->GetCharacterInst()->GetNativeHash()->Set(&sNewName, pContext);
        }
    }
}

/**
  \brief The slash path of a clip ("/a/b"; "/" for the root).
  \param pCIH  The clip.
  \param sBuf  Receives the path.
*/
// 0x83A1F598
void AptActionInterpreter::getName2(AptCIH *pCIH, EAStringC &sBuf)
{
    sBuf = "";
    _getNameString(pCIH, sBuf, NameString_Slash);
    if (sBuf.Size() == 0)
    {
        sBuf = "/";
    }
}

/**
  \brief The dot path of a clip ("_level0.a.b", _target).
  \param pCIH  The clip.
  \param sBuf  Receives the path.
*/
// 0x83A1F638
void AptActionInterpreter::getName(AptCIH *pCIH, EAStringC &sBuf)
{
    sBuf = "";
    _getNameString(pCIH, sBuf, NameString_Dot);
#line 2176
    APT_ASSERT(sBuf.Size() != 0);
}

/**
  \brief duplicateMovieClip: inserts a copy of a clip into the clip's parent and sets the
         members of the init object (but __proto__ and prototype) on it.
  \param pCurrentCIH  The running clip (where a source path starts).
  \param pWith        The with object.
  \param pSource      The clip to copy (a clip or its path).
  \param pTarget      The new clip's name.
  \param nDepthInt    The new clip's depth.
  \param pInitObject  The object whose members initialize the copy, or NULL.
  \return             The new clip, or undefined (no source, or the source is a root clip).
*/
// 0x83A418D0
AptValue *AptActionInterpreter::_doCloneSprite(AptCIH *pCurrentCIH, AptValue *pWith, AptValue *pSource,
                                               AptValue *pTarget, int nDepthInt, AptValue *pInitObject)
{
    AptValue *pSourceContext = NULL;
    valueToObject(pCurrentCIH, pWith, pSource, &pSourceContext);
    TO_STRING(pTarget, psBuf);
    if (pSourceContext)
    {
        AptCIH *pSourceCIH = pSourceContext->c_cih(false);
        if (!pSourceCIH->GetDisplayListParent())
        {
            return gpUndefinedValue;
        }

        AptCIH *pInserted = pSourceCIH->GetDisplayListParent()->InsertChild(pSourceCIH, pSourceCIH->GetCharacterInst()->GetCharacterWritable(), nDepthInt, const_cast<EAStringC *>(psBuf), pInitObject);
        pInserted->GetCharacterInst()->CopyRenderDataFrom(pSourceCIH->GetCharacterInst());
        if (pInitObject && pInserted->ContainsNativeHashVirtual())
        {
            AptNativeHash *pObjHash = pInitObject->GetNativeHashVirtual();
            if (pObjHash)
            {
                for (AptHashItem *pInitItem = pObjHash->GetFirstItem(); pInitItem; pInitItem = pObjHash->GetNextItem(pInitItem))
                {
                    if ((pInitItem->Key == *StringPool::GetString(SC___proto__)) ||
                        (pInitItem->Key == *StringPool::GetString(SC_prototype)))
                    {
                        continue;
                    }
                    gAptActionInterpreter.setVariable(pInserted, NULL, &pInitItem->Key, pInitItem->mValue, true);
                }
            }
        }
        GetTargetSim()->GetAnimationTarget()->TickNewInsts();
        return (pInserted);
    }
    return gpUndefinedValue;
}

/**
  \brief Looks a variable up: names starting with '$' are string constants; else, after the
         object the path names, the running function's scope chain, the object's built-in
         members, its children and hash, the with object's scope (retried without it), and
         the running function's movie clip. An unknown variable is reported to the game.
  \param pCurrentContext       The context the path starts from.
  \param pWith                 The with object.
  \param pVarName              The variable's path.
  \param bGlobal               Not a local variable lookup.
  \param bLookInFunctionScope  Look in the running function's scope chain.
  \param bIsMember             pVarName is a member name of pCurrentContext, not a path.
  \return                      The value (the context itself for an empty name), or undefined.
*/
// 0x83A33760
AptValue *AptActionInterpreter::getVariable(AptValue *pCurrentContext,
                                            AptValue *pWith,
                                            const EAStringC *pVarName,
                                            int bGlobal,
                                            int bLookInFunctionScope,
                                            int bIsMember)
{
    AptValue *pContext;
    EAStringC sVar;
    const EAStringC *sVar1 = NULL;

    if (pCurrentContext == gpUndefinedCIH)
    {
        return gpUndefinedValue;
    }
#line 2312
    APT_ASSERT(!pCurrentContext || !pCurrentContext->isCIH() || pCurrentContext->c_cih(false)->IsButtonInst() || pCurrentContext->c_cih(false)->IsSpriteInstBase() || pCurrentContext->c_cih(false)->IsLevelInst() || pCurrentContext->c_cih(false)->IsDynamicTextInst());

    if (*pVarName->c_str() == '$')
    {
        AptString *pString = AptString::Create();
        pString->cpy(pVarName);
        return pString;
    }

    bool bRet = false;
    if (!bIsMember)
    {
        bRet = getContext(pCurrentContext, pWith, pVarName, &pContext, sVar);
        sVar1 = &sVar;
    }
    else
    {
        pContext = pCurrentContext;
        sVar1 = pVarName;
    }

    if (sVar1->IsEmpty())
    {
        // the path names an object, not a variable in it
        return (pContext ? pContext : gpUndefinedValue);
    }

    AptValue *pRet = NULL;
    if (bRet == true && pContext)
    {
        pRet = pContext->findChild(sVar1, pWith);
        if (pRet != NULL)
        {
            return (pRet);
        }
    }

    if (bLookInFunctionScope && mpCurrentFunction)
    {
        pRet = mpCurrentFunction->GetInScopeChain((EAStringC *)sVar1);
        if (pRet != NULL)
        {
            return (pRet);
        }
    }

    if ((pContext == NULL) || pContext->isUndefined())
    {
        return (pWith ? getVariable(pCurrentContext, NULL, pVarName, bGlobal) : gpUndefinedValue);
    }

    pRet = pContext->objectMemberLookup(pContext, sVar1);
    if (pRet != NULL)
    {
        return (pRet);
    }

    if (bGlobal && bIsMember)
    {
        pRet = pContext->findChild(sVar1, pContext);
    }
    else
    {
        pRet = pContext->findChild(sVar1, pWith);
    }
    if (pRet != NULL)
    {
        return (pRet);
    }

    if (pWith != NULL)
    {
        return (getVariable(pCurrentContext, NULL, pVarName, bGlobal));
    }

    if (!pContext->isCIH() && (mpCurrentFunction) && !bIsMember)
    {
        // a variable of the movie clip the running function belongs to
        AptNativeHash *pThisNativeHash = mpCurrentFunction->mpParentAnim->GetNativeHashVirtual();
        if (pThisNativeHash != NULL)
        {
            pRet = pThisNativeHash->Lookup(sVar1);
            if (pRet)
            {
                return (pRet);
            }
        }
    }

    if (gAptFuncs.pfnUninitializedVarAccess)
    {
        gAptFuncs.pfnUninitializedVarAccess((char *)pVarName->c_str());
    }
    return (gpUndefinedValue);
}

/**
  \brief The object a value stands for: a clip or object is itself, a string is the path of one.
  \param pCurrentContext  The context a path starts from.
  \param pWith            The with object.
  \param pVal             The value.
  \param ppInst           Receives the object (NULL when a path names none).
*/
// 0x83A3A808
void AptActionInterpreter::valueToObject(AptValue *pCurrentContext, AptValue *pWith, AptValue *pVal, AptValue **ppInst)
{
    if (pVal->isCIH() || pVal->ContainsNativeHashVirtual())
    {
        *ppInst = pVal;
    }
    else if (pVal->isString())
    {
        *ppInst = getObject(pCurrentContext, pWith, pVal->c_string()->GetInternalString());
    }
    else
    {
#line 2455
        APT_ASSERT(NOT_REACHED);
    }
}

/**
  \brief Calls a function with nStackParams arguments on the stack and leaves its return value
         there: a native function directly; a script function runs its byte code in its own
         constant pool and scope (a function whose clip is gone, unloaded, or a level that is
         not loaded returns undefined); anything else returns undefined.
  \param pContext        The "this" of the call.
  \param pFuncDef        The function.
  \param nStackParams    The number of arguments on the stack (popped).
  \param pOverrideThis   The "this" to use in place of pContext, or NULL.
  \param pOverrideSuper  The "super" to use, or NULL.
*/
// 0x839FDD20
void AptActionInterpreter::callFunction(AptValue *pContext,
                                        AptValue *pFuncDef,
                                        int nStackParams,
                                        AptValue *pOverrideThis,
                                        AptValue *pOverrideSuper)
{
    int i;
    int nStackElementsPre = stack.GetSize() - nStackParams;

    if (pFuncDef && pFuncDef->isNativeFunction())
    {
        AptConstantPool origConstantPool = constantPool;
        AptNativeFunction *pNativeFunction = pFuncDef->c_nativefunction();
        AptValue *pRetValue = pNativeFunction->pFunc(pContext, nStackParams);
        stack.PopAndPush(nStackParams, pRetValue);
        constantPool = origConstantPool;
    }
    else if (pFuncDef && pFuncDef->isScriptFunction())
    {
        AptConstantPool origConstantPool = constantPool;
        AptScriptFunctionBase *pPreviousFunction = mpCurrentFunction;
        mpCurrentFunction = pFuncDef->c_scriptfunction();
        constantPool = mpCurrentFunction->GetConstantPool();

        if (mpCurrentFunction->mpCIH->isUndefined() ||
            (mpCurrentFunction->mpCIH->isCIH() &&
             ((mpCurrentFunction->mpCIH->GetCIHState() == AptCIH::AptCIHState_Unloaded) ||
              (mpCurrentFunction->mpCIH->IsLevelInst() && (mpCurrentFunction->mpCIH->GetCIHState() == AptCIH::AptCIHState_Normal)) ||
              (mpCurrentFunction->mpCIH->IsLevelInst() && (mpCurrentFunction->mpCIH->GetCIHState() == AptCIH::AptCIHState_Zombie)))))
        {
            // the function's clip is gone: the call returns undefined and the function forgets it
            stack.Pop(nStackParams);
            stack.PushNoInc(gpUndefinedValue);
            if (mpCurrentFunction->mpCIH)
            {
                mpCurrentFunction->mpCIH->Release();
            }
            mpCurrentFunction->mpCIH = gpUndefinedCIH;
        }
        else
        {
            thisStack.push(pContext);
            AptScriptFunctionState pFuncState;
            mpCurrentFunction->AddRef();
            mpCurrentFunction->SetupBeforeExecution(&pFuncState, pContext, pOverrideThis, pOverrideSuper);

            int nExpectedArgs = mpCurrentFunction->GetNumArguments();
            int nMin = nExpectedArgs < nStackParams ? nExpectedArgs : nStackParams;
            if (nMin > stack.GetSize())
            {
#line 2561
                APT_ASSERT(nMin <= stack.GetSize() && "Number of arguments passed on stack are fewer than expected number of parameters for Actionscript function being executed");
                nMin = stack.GetSize();
                nStackParams = nMin;
                nStackElementsPre = nMin;
            }
            for (i = 0; i < nMin; i++)
            {
                AptValue *pParam = stack.At(i);
                mpCurrentFunction->SetArgument(pParam, i);
            }
            for ( /* continue */ ; i < nExpectedArgs; i++)
            {
                mpCurrentFunction->SetArgument(gpUndefinedValue, i);
            }
            stack.Pop(nStackParams);

            AptCIH *pRoot = mpCurrentFunction->mpParentAnim->GetRootAnimation();
            AptCharacterInst *pCharacterInst = pRoot ? pRoot->GetAnimationInst() : NULL;
            runStream(mpCurrentFunction->GetByteCodeBase(), mpCurrentFunction->mpCIH, mpCurrentFunction->GetByteCodeSize(), pCharacterInst);

            mpCurrentFunction->CleanupAfterExecution(&pFuncState);
            mpCurrentFunction->Release();
            thisStack.pop();
        }
        mpCurrentFunction = pPreviousFunction;
        constantPool = origConstantPool;
    }
    else
    {
        stack.Pop(nStackParams);
        stack.PushNoInc(gpUndefinedValue);
    }

    int nStackElementsPost = stack.GetSize();
    if (doUnwindStack())
    {
        // an exception: drop what the function left on the stack
        if (nStackElementsPost > nStackElementsPre)
        {
            stack.Pop(nStackElementsPost - nStackElementsPre);
        }
    }
    else
    {
#line 2623
        APT_ASSERT(nStackElementsPost == nStackElementsPre || nStackElementsPost == (nStackElementsPre+1));
    }
}

/**
  \brief Saves the script function state before a top level script call (no debug call stack entry).
  \param pszLocationinfo  What is being run (for messages).
  \return                 The saved state, for CleanupAfterExecution.
*/
// 0x839EBB40
void *AptActionInterpreter::PrepareForExecution(const char *pszLocationinfo)
{
#line 2655
    APT_ASSERT(!hasThrownValue());
    return AptScriptFunctionBase::PushStaticData();
}

/**
  \brief Saves the script function state before a top level script call and pushes the call
         onto the debug call stack.
  \param pActionSetup  What is being run.
  \return              The saved state, for CleanupAfterExecution.
*/
// 0x83A0C7F0
void *AptActionInterpreter::PrepareForExecution(AptActionSetup *pActionSetup)
{
#line 2685
    APT_ASSERT(!hasThrownValue());
    debugCallStack.Push(new DebugCallStackInfoT(pActionSetup->m_strFunction, pActionSetup->m_pFuncValue, pActionSetup->m_eType));
    return AptScriptFunctionBase::PushStaticData();
}

/**
  \brief After a top level script call: reports and drops an exception nothing caught, and
         restores the script function state.
  \param pszLocationinfo  What was run (for the message).
  \param pPassedValue     What PrepareForExecution returned.
*/
// 0x83A0C8D8
void AptActionInterpreter::CleanupAfterExecution(const char *pszLocationinfo, void *pPassedValue)
{
    if (hasThrownValue())
    {
        AptValue *pThrown = getThrownValue();
        TO_STRING(pThrown, pAns);
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "<WARNING> Actionscript un-caught exception encountered during \"%s\"\n", pszLocationinfo);
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "<WARNING> Actionscript error message: \"%s\"\n", pAns->c_str());
        clearThrownValue();
    }
    AptScriptFunctionBase::PopStaticData(pPassedValue);
}

/**
  \brief After a top level script call: reports and drops an exception nothing caught, restores
         the script function state and pops the debug call stack.
  \param pPassedValue  What PrepareForExecution returned.
  \param pActionSetup  What was run.
*/
// 0x83A1AA90
void AptActionInterpreter::CleanupAfterExecution(void *pPassedValue, AptActionSetup *pActionSetup)
{
    if (hasThrownValue())
    {
        AptValue *pThrown = getThrownValue();
        TO_STRING(pThrown, pAns);
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "<WARNING> Actionscript un-caught exception encountered during \"%s\"\n", pActionSetup->m_strFunction);
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "<WARNING> Actionscript error message: \"%s\"\n", pAns->c_str());
        clearThrownValue();
    }
    AptScriptFunctionBase::PopStaticData(pPassedValue);
    debugCallStack.Pop();
}

/**
  \brief new <name>(params): creates the object (the built-in classes Array, String, Date,
         TextFormat, MovieClip, XML and Error, else a plain object), links it to the
         constructor's prototype (created on first use) and runs the constructor.
  \param pCurrentContext  The context the constructor's name is looked up in.
  \param pCurWith         The with object.
  \param szObject         The constructor's name.
  \param nParams          The number of constructor arguments on the stack (popped).
  \param bRunConstructor  Run the constructor (false for the AS2 class setup).
  \return                 The object, with one extra reference the caller must release, or NULL
                          when there is no such constructor.
*/
// 0x83A33B08
AptObject *AptActionInterpreter::_createObject(AptValue *pCurrentContext, AptValue *pCurWith, const EAStringC *szObject, int nParams, bool bRunConstructor)
{
    AptObject *pObject = NULL;
    AptValue *pConstructor = getVariable(pCurrentContext, pCurWith, szObject);
    if (!pConstructor->isUndefined() && pConstructor->CanCreateScriptObject())
    {
        if (szObject->EqualNoCase("Array"))
        {
            AptArray *pArray = new AptArray();
            if (nParams == 1 &&
                ((stackAt(0)->isInteger() && stackAt(0)->toInteger() >= 0) ||
                 (stackAt(0)->isFloat() && (fmod(stackAt(0)->toFloat(), 1.f) == 0.f))))
            {
                // new Array(n): n undefined elements
                int nElements = stackAt(0)->toInteger();
#line 2860
                APT_ASSERT(nElements >= 0);
                pArray->set(nElements - 1, gpUndefinedValue);
            }
            else
            {
                for (int i = 0; i < nParams; i++)
                {
                    pArray->set(i, stackAt(i));
                }
            }
            pObject = pArray;
        }
        else if (szObject->EqualNoCase("String"))
        {
            AptString *pString = AptString::Create();
            if (nParams == 1)
            {
                stackAt(0)->Append_ToString(*pString->GetInternalString());
            }
            pConstructor = gpGlobalGlobalObject->Lookup(StringPool::GetString(SC_String));
            pObject = new AptStringObject(pString);
        }
        else if (szObject->EqualNoCase("Date"))
        {
            AptDate *pDate = new AptDate(
                nParams > 0 ? stackAt(0)->toInteger() : -1,
                nParams > 1 ? stackAt(1)->toInteger() : -1,
                nParams > 2 ? stackAt(2)->toInteger() : -1,
                nParams > 3 ? stackAt(3)->toInteger() : -1,
                nParams > 4 ? stackAt(4)->toInteger() : -1,
                nParams > 5 ? stackAt(5)->toInteger() : -1,
                nParams > 6 ? stackAt(6)->toInteger() : -1);
            pObject = pDate;
        }
        else if (szObject->EqualNoCase("TextFormat"))
        {
            AptTextFormat *pTextFormat = new AptTextFormat(
                nParams > 0 ? stackAt(0) : gpUndefinedValue,               // font name
                nParams > 1 ? stackAt(1)->toFloat() : -1,                  // font size
                nParams > 2 ? stackAt(2)->toInteger() : -1,                // font colour
                nParams > 3 ? stackAt(3)->toInteger() : -1,                // bold
                nParams > 4 ? stackAt(4)->toInteger() : -1,                // italic
                nParams > 5 ? stackAt(5)->toInteger() : -1,                // underline
                nParams > 6 ? stackAt(6)->toInteger() : 0,                 // url
                nParams > 7 ? stackAt(7)->toInteger() : 0,                 // target
                nParams > 8 ? stackAt(8) : gpUndefinedValue,               // alignment
                nParams > 9 ? stackAt(9)->toInteger() : -1,                // left margin
                nParams > 10 ? stackAt(10)->toInteger() : -1,              // right margin
                nParams > 11 ? stackAt(11)->toInteger() : -1,              // indent
                nParams > 12 ? stackAt(12)->toInteger() : -1);             // leading
            pObject = pTextFormat;
        }
        else if (szObject->EqualNoCase("MovieClip"))
        {
            pObject = new AptMovieClip();
        }
        else if (szObject->EqualNoCase("XML"))
        {
            if (nParams == 1)
            {
                pObject = new AptXml(stackAt(0));
            }
            else
            {
                pObject = new AptXml();
            }
        }
        else if (szObject->EqualNoCase("Error"))
        {
            if (nParams == 1)
            {
                TO_STRING(stackAt(0), psMessage);
                pObject = new AptError(*psMessage);
            }
            else
            {
                pObject = new AptError();
            }
        }
        else
        {
            pObject = new AptObject(AptVFT_Object);
        }

        pObject->AddRef();
        AptNativeHash *pNativeHash = pConstructor->GetNativeHashVirtual();
        AptValue *pConstructorPrototype = pNativeHash->GetPrototype();
        if (pConstructorPrototype == NULL)
        {
            AptPrototype *pTemp = new AptPrototype();
            pTemp->SetSuperConstructor(pConstructor);
            pConstructorPrototype = pTemp;
            pNativeHash->SetPrototype(pConstructorPrototype);
        }
        pObject->SetHasClass(1);
        pObject->setInMainInst(1);
        pObject->Set__Proto__(pConstructorPrototype);

        if (pConstructor->isObject() || pConstructor->isScriptFunction())
        {
            // the interfaces the class implements (instanceof)
            int nImplementedObjects;
            AptArray *prototypes = ((AptObject *)pConstructor)->GetImplementedObjects(&nImplementedObjects);
            if (nImplementedObjects > 0)
            {
                pObject->SetImplementedObjects(prototypes, nImplementedObjects);
            }
        }

        if (bRunConstructor)
        {
            thisStack.push(pObject);
            debugCallStack.Push(new DebugCallStackInfoT(szObject->c_str(), pObject, AptActionType_ConstructorFunc));
            createdObjectsStack.push(pObject);
            callFunction(pObject, pConstructor, nParams, NULL, NULL);
#line 3014
            APT_ASSERT(createdObjectsStack.top() == pObject);
            createdObjectsStack.pop();
            stack.Pop();        // throw away the constructor's return value
            thisStack.pop();
            debugCallStack.Pop();
        }
        pObject->setInMainInst(0);
    }
    else
    {
        stackSafePop(nParams);      // pop the constructor arguments
    }
    return pObject;
}

/**
  \brief for..in: replaces the object (or the name of a variable holding it) on the stack with
         undefined followed by the names of its members and its prototypes' members.
  \param pCurrentContext  The current context (to look the variable up).
  \param pCurWith         The current with object.
*/
// 0x83A34560
void AptActionInterpreter::_doEnumerate(AptValue *pCurrentContext, AptValue *pCurWith)
{
    AptValue *pObject = stackAt(0);

    if (pObject->isString())
    {
        // Enumerate: the name of a variable
        pObject = getVariable(pCurrentContext, pCurWith, pObject->c_string()->GetInternalString());
    }
    else
    {
        // Enumerate2: the object itself
    }

    stack.PopNoDec();   // no release: pObject is released at the end (the binary only drops the count)
    stackPushNoInc(gpUndefinedValue);

    AptNativeHash *pNativeHash = pObject->GetNativeHashVirtual();
    while (pNativeHash)
    {
        for (AptHashItem *pItem = pNativeHash->GetFirstItem(); pItem; pItem = pNativeHash->GetNextItem(pItem))
        {
            // There are no DontEnum flags: skip __proto__ and prototype by name.
            if ((pItem->Key.EqualNoCase(*StringPool::GetString(SC___proto__))) ||
                (pItem->Key.EqualNoCase(*StringPool::GetString(SC_prototype))))
            {
                continue;
            }
            AptString *pString = AptString::Create();
            pString->cpy(&pItem->Key);
            stackPush(pString);
        }
        AptValue *pProto = pNativeHash->Get__Proto__();
        pNativeHash = pProto ? pProto->GetNativeHashVirtual() : 0;
    }

    _APT_DEC(pObject);  // the reference left from above
}

/**
  \brief b + a as strings (Add2 with a string operand).
  \param pA  The second operand.
  \param pB  The first operand.
  \return    The new string.
*/
// 0x83A22980
static AptString *_concatAsStrings(AptValue *pA, AptValue *pB)
{
    AptString *pBA = AptString::Create();

    pB->Append_ToString(*pBA->GetInternalString());
    pA->Append_ToString(*pBA->GetInternalString());

    return pBA;
}

// One handler of sGlobalTable: its opcode (checked by _parseStream) and function.
#define FILL_ACTION(action, function)   {   action, function    }

/// The opcode handlers, indexed by opcode (dumped from the binary, 0x844ACF60); unused opcodes
/// have AptActionInvalid and no handler.
AptActionInterpreter::FunctionTable AptActionInterpreter::sGlobalTable[LastAptAction] =
{
// 0x000
    FILL_ACTION(AptActionEnd, &AptActionInterpreter::_FunctionAptActionEnd),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionNextFrame, &AptActionInterpreter::_FunctionAptActionNextFrame),
    FILL_ACTION(AptActionPrevFrame, &AptActionInterpreter::_FunctionAptActionPrevFrame),
    FILL_ACTION(AptActionPlay, &AptActionInterpreter::_FunctionAptActionPlay),
    FILL_ACTION(AptActionStop, &AptActionInterpreter::_FunctionAptActionStop),
// 0x008
    FILL_ACTION(AptActionToggleQuality, &AptActionInterpreter::_FunctionAptActionToggleQuality),
    FILL_ACTION(AptActionStopSounds, &AptActionInterpreter::_FunctionAptActionStopSounds),
    FILL_ACTION(AptActionAdd, &AptActionInterpreter::_FunctionAptActionAdd),
    FILL_ACTION(AptActionSubtract, &AptActionInterpreter::_FunctionAptActionSubtract),
    FILL_ACTION(AptActionMultiply, &AptActionInterpreter::_FunctionAptActionMultiply),
    FILL_ACTION(AptActionDivide, &AptActionInterpreter::_FunctionAptActionDivide),
    FILL_ACTION(AptActionEquals, &AptActionInterpreter::_FunctionAptActionEquals),
    FILL_ACTION(AptActionLessThan, &AptActionInterpreter::_FunctionAptActionLessThan),
// 0x010
    FILL_ACTION(AptActionAnd, &AptActionInterpreter::_FunctionAptActionAnd),
    FILL_ACTION(AptActionOr, &AptActionInterpreter::_FunctionAptActionOr),
    FILL_ACTION(AptActionNot, &AptActionInterpreter::_FunctionAptActionNot),
    FILL_ACTION(AptActionStringEquals, &AptActionInterpreter::_FunctionAptActionStringEquals),
    FILL_ACTION(AptActionStringLength, &AptActionInterpreter::_FunctionAptActionStringLength),
    FILL_ACTION(AptActionSubString, &AptActionInterpreter::_FunctionAptActionSubString),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionPop, &AptActionInterpreter::_FunctionAptActionPop),
// 0x018
    FILL_ACTION(AptActionToInteger, &AptActionInterpreter::_FunctionAptActionToInteger),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionGetVariable, &AptActionInterpreter::_FunctionAptActionGetVariable),
    FILL_ACTION(AptActionSetVariable, &AptActionInterpreter::_FunctionAptActionSetVariable),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
// 0x020
    FILL_ACTION(AptActionSetTarget2, &AptActionInterpreter::_FunctionAptActionSetTarget2),
    FILL_ACTION(AptActionStringAdd, &AptActionInterpreter::_FunctionAptActionStringAdd),
    FILL_ACTION(AptActionGetProperty, &AptActionInterpreter::_FunctionAptActionGetProperty),
    FILL_ACTION(AptActionSetProperty, &AptActionInterpreter::_FunctionAptActionSetProperty),
    FILL_ACTION(AptActionCloneSprite, &AptActionInterpreter::_FunctionAptActionCloneSprite),
    FILL_ACTION(AptActionRemoveSprite, &AptActionInterpreter::_FunctionAptActionRemoveSprite),
    FILL_ACTION(AptActionTrace, &AptActionInterpreter::_FunctionAptActionTrace),
    FILL_ACTION(AptActionStartDragMovie, &AptActionInterpreter::_FunctionAptActionStartDragMovie),
// 0x028
    FILL_ACTION(AptActionStopDragMovie, &AptActionInterpreter::_FunctionAptActionStopDragMovie),
    FILL_ACTION(AptActionStringLessThan, &AptActionInterpreter::_FunctionAptActionStringLessThan),
    FILL_ACTION(AptActionThrow, &AptActionInterpreter::_FunctionAptActionThrow),
    FILL_ACTION(AptActionCastOp, &AptActionInterpreter::_FunctionAptActionCastOp),
    FILL_ACTION(AptActionImplementsOp, &AptActionInterpreter::_FunctionAptActionImplementsOp),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
// 0x030
    FILL_ACTION(AptActionRandom, &AptActionInterpreter::_FunctionAptActionRandom),
    FILL_ACTION(AptActionMBLength, &AptActionInterpreter::_FunctionAptActionMBLength),
    FILL_ACTION(AptActionCharToAscii, &AptActionInterpreter::_FunctionAptActionCharToAscii),
    FILL_ACTION(AptActionAsciiToChar, &AptActionInterpreter::_FunctionAptActionAsciiToChar),
    FILL_ACTION(AptActionGetTimer, &AptActionInterpreter::_FunctionAptActionGetTimer),
    FILL_ACTION(AptActionMBSubString, &AptActionInterpreter::_FunctionAptActionMBSubString),
    FILL_ACTION(AptActionMBCharToAscii, &AptActionInterpreter::_FunctionAptActionMBCharToAscii),
    FILL_ACTION(AptActionMBAsciiToChar, &AptActionInterpreter::_FunctionAptActionMBAsciiToChar),
// 0x038
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionDelete, &AptActionInterpreter::_FunctionAptActionDelete),
    FILL_ACTION(AptActionDelete2, &AptActionInterpreter::_FunctionAptActionDelete2),
    FILL_ACTION(AptActionDefineLocal, &AptActionInterpreter::_FunctionAptActionDefineLocal),
    FILL_ACTION(AptActionCallFunction, &AptActionInterpreter::_FunctionAptActionCallFunction),
    FILL_ACTION(AptActionReturn, &AptActionInterpreter::_FunctionAptActionReturn),
    FILL_ACTION(AptActionModulo, &AptActionInterpreter::_FunctionAptActionModulo),
// 0x040
    FILL_ACTION(AptActionNewObject, &AptActionInterpreter::_FunctionAptActionNewObject),
    FILL_ACTION(AptActionDefineLocal2, &AptActionInterpreter::_FunctionAptActionDefineLocal2),
    FILL_ACTION(AptActionInitArray, &AptActionInterpreter::_FunctionAptActionInitArray),
    FILL_ACTION(AptActionInitObject, &AptActionInterpreter::_FunctionAptActionInitObject),
    FILL_ACTION(AptActionTypeOf, &AptActionInterpreter::_FunctionAptActionTypeOf),
    FILL_ACTION(AptActionTargetPath, &AptActionInterpreter::_FunctionAptActionTargetPath),
    FILL_ACTION(AptActionEnumerate, &AptActionInterpreter::_FunctionAptActionEnumerate),
    FILL_ACTION(AptActionAdd2, &AptActionInterpreter::_FunctionAptActionAdd2),
// 0x048
    FILL_ACTION(AptActionLessThan2, &AptActionInterpreter::_FunctionAptActionLessThan2),
    FILL_ACTION(AptActionEquals2, &AptActionInterpreter::_FunctionAptActionEquals2),
    FILL_ACTION(AptActionToNumber, &AptActionInterpreter::_FunctionAptActionToNumber),
    FILL_ACTION(AptActionToString, &AptActionInterpreter::_FunctionAptActionToString),
    FILL_ACTION(AptActionPushDuplicate, &AptActionInterpreter::_FunctionAptActionPushDuplicate),
    FILL_ACTION(AptActionStackSwap, &AptActionInterpreter::_FunctionAptActionStackSwap),
    FILL_ACTION(AptActionGetMember, &AptActionInterpreter::_FunctionAptActionGetMember),
    FILL_ACTION(AptActionSetMember, &AptActionInterpreter::_FunctionAptActionSetMember),
// 0x050
    FILL_ACTION(AptActionIncrement, &AptActionInterpreter::_FunctionAptActionIncrement),
    FILL_ACTION(AptActionDecrement, &AptActionInterpreter::_FunctionAptActionDecrement),
    FILL_ACTION(AptActionCallMethod, &AptActionInterpreter::_FunctionAptActionCallMethod),
    FILL_ACTION(AptActionNewMethod, &AptActionInterpreter::_FunctionAptActionNewMethod),
    FILL_ACTION(AptActionInstanceOf, &AptActionInterpreter::_FunctionAptActionInstanceOf),
    FILL_ACTION(AptActionEnumerate2, &AptActionInterpreter::_FunctionAptActionEnumerate2),
    FILL_ACTION(AptActionPushThis, &AptActionInterpreter::_FunctionAptActionPushThis),
    FILL_ACTION(AptActionInvalid, NULL),
// 0x058
    FILL_ACTION(AptActionPushGlobal, &AptActionInterpreter::_FunctionAptActionPushGlobal),
    FILL_ACTION(AptActionPush0, &AptActionInterpreter::_FunctionAptActionPush0),
    FILL_ACTION(AptActionPush1, &AptActionInterpreter::_FunctionAptActionPush1),
    FILL_ACTION(AptActionCallFuncAndPop, &AptActionInterpreter::_FunctionAptActionCallFuncAndPop),
    FILL_ACTION(AptActionCallFuncSetVar, &AptActionInterpreter::_FunctionAptActionCallFuncSetVar),
    FILL_ACTION(AptActionCallMethodPop, &AptActionInterpreter::_FunctionAptActionCallMethodPop),
    FILL_ACTION(AptActionCallMethodSetVar, &AptActionInterpreter::_FunctionAptActionCallMethodSetVar),
    FILL_ACTION(AptActionInvalid, NULL),
// 0x060
    FILL_ACTION(AptActionBitAnd, &AptActionInterpreter::_FunctionAptActionBitAnd),
    FILL_ACTION(AptActionBitOr, &AptActionInterpreter::_FunctionAptActionBitOr),
    FILL_ACTION(AptActionBitXor, &AptActionInterpreter::_FunctionAptActionBitXor),
    FILL_ACTION(AptActionBitLShift, &AptActionInterpreter::_FunctionAptActionBitLShift),
    FILL_ACTION(AptActionBitRShift, &AptActionInterpreter::_FunctionAptActionBitRShift),
    FILL_ACTION(AptActionBitURShift, &AptActionInterpreter::_FunctionAptActionBitURShift),
    FILL_ACTION(AptActionStrictEquals, &AptActionInterpreter::_FunctionAptActionStrictEquals),
    FILL_ACTION(AptActionGreater, &AptActionInterpreter::_FunctionAptActionGreater),
// 0x068
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionExtends, &AptActionInterpreter::_FunctionAptActionExtends),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
// 0x070
    FILL_ACTION(AptActionPushThisVariable, &AptActionInterpreter::_FunctionAptActionPushThisVariable),
    FILL_ACTION(AptActionPushGlobalVariable, &AptActionInterpreter::_FunctionAptActionPushGlobalVariable),
    FILL_ACTION(AptActionPushZeroSetVar, &AptActionInterpreter::_FunctionAptActionPushZeroSetVar),
    FILL_ACTION(AptActionPushTrue, &AptActionInterpreter::_FunctionAptActionPushTrue),
    FILL_ACTION(AptActionPushFalse, &AptActionInterpreter::_FunctionAptActionPushFalse),
    FILL_ACTION(AptActionPushNULL, &AptActionInterpreter::_FunctionAptActionPushNULL),
    FILL_ACTION(AptActionPushUndefined, &AptActionInterpreter::_FunctionAptActionPushUndefined),
    FILL_ACTION(AptActionTraceStart, &AptActionInterpreter::_FunctionAptActionTraceStart),
// 0x078
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
// 0x080
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionGotoFrame, &AptActionInterpreter::_FunctionAptActionGotoFrame),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionGetUrl, &AptActionInterpreter::_FunctionAptActionGetUrl),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionStoreRegister, &AptActionInterpreter::_FunctionAptActionStoreRegister),
// 0x088
    FILL_ACTION(AptActionDefineDictionary, &AptActionInterpreter::_FunctionAptActionDefineDictionary),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionWaitForFrame, &AptActionInterpreter::_FunctionAptActionWaitForFrame),
    FILL_ACTION(AptActionSetTarget, &AptActionInterpreter::_FunctionAptActionSetTarget),
    FILL_ACTION(AptActionGotoLabel, &AptActionInterpreter::_FunctionAptActionGotoLabel),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionDefineFunction2, &AptActionInterpreter::_FunctionAptActionDefineFunction2),
    FILL_ACTION(AptActionTry, &AptActionInterpreter::_FunctionAptActionTry),
// 0x090
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionWith, &AptActionInterpreter::_FunctionAptActionWith),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionPush, &AptActionInterpreter::_FunctionAptActionPush),
    FILL_ACTION(AptActionInvalid, NULL),
// 0x098
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionBranchAlways, &AptActionInterpreter::_FunctionAptActionBranchAlways),
    FILL_ACTION(AptActionGetUrl2, &AptActionInterpreter::_FunctionAptActionGetUrl2),
    FILL_ACTION(AptActionDefineFunction, &AptActionInterpreter::_FunctionAptActionDefineFunction),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionBranchIfTrue, &AptActionInterpreter::_FunctionAptActionBranchIfTrue),
    FILL_ACTION(AptActionCallFrame, &AptActionInterpreter::_FunctionAptActionCallFrame),
    FILL_ACTION(AptActionGotoFrame2, &AptActionInterpreter::_FunctionAptActionGotoFrame2),
// 0x0A0
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionPushString, &AptActionInterpreter::_FunctionAptActionPushString),
    FILL_ACTION(AptActionPushStringDictByte, &AptActionInterpreter::_FunctionAptActionPushStringDictByte),
    FILL_ACTION(AptActionPushStringDictWord, &AptActionInterpreter::_FunctionAptActionPushStringDictWord),
    FILL_ACTION(AptActionPushStringGetVar, &AptActionInterpreter::_FunctionAptActionPushStringGetVar),
    FILL_ACTION(AptActionPushStringGetMember, &AptActionInterpreter::_FunctionAptActionPushStringGetMember),
    FILL_ACTION(AptActionPushStringSetVar, &AptActionInterpreter::_FunctionAptActionPushStringSetVar),
    FILL_ACTION(AptActionPushStringSetMember, &AptActionInterpreter::_FunctionAptActionPushStringSetMember),
// 0x0A8
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionInvalid, NULL),
    FILL_ACTION(AptActionStringDictByteGetVar, &AptActionInterpreter::_FunctionAptActionStringDictByteGetVar),
    FILL_ACTION(AptActionStringDictByteGetMember, &AptActionInterpreter::_FunctionAptActionStringDictByteGetMember),
// 0x0B0
    FILL_ACTION(AptActionDictCallFuncPop, &AptActionInterpreter::_FunctionAptActionDictCallFuncPop),
    FILL_ACTION(AptActionDictCallFuncSetVar, &AptActionInterpreter::_FunctionAptActionDictCallFuncSetVar),
    FILL_ACTION(AptActionDictCallMethodPop, &AptActionInterpreter::_FunctionAptActionDictCallMethodPop),
    FILL_ACTION(AptActionDictCallMethodSetVar, &AptActionInterpreter::_FunctionAptActionDictCallMethodSetVar),
    FILL_ACTION(AptActionPushFloat, &AptActionInterpreter::_FunctionAptActionPushFloat),
    FILL_ACTION(AptActionPushByte, &AptActionInterpreter::_FunctionAptActionPushByte),
    FILL_ACTION(AptActionPushWord, &AptActionInterpreter::_FunctionAptActionPushWord),
    FILL_ACTION(AptActionPushDWord, &AptActionInterpreter::_FunctionAptActionPushDWord),
// 0x0B8
    FILL_ACTION(AptActionBranchIfFalse, &AptActionInterpreter::_FunctionAptActionBranchIfFalse),
};

/**
  \brief Runs an action stream: calls each opcode's handler until End or Return (or the end of
         a function's byte code), or until an exception unwinds the stack. The stream runs in
         its own stack frame: what it leaves on the stack is popped, but a function's return
         value.
  \param aActionStream     The stream.
  \param pCurrentContext   The clip (or object) it runs in.
  \param nMaxStreamBytes   The byte code size of a function (its return value is kept), or -1
                           for frame and event actions (pCurrentContext becomes "this").
  \param pParentCharacter  The animation the stream belongs to.
  \return                  Where the stream stopped.
*/
// 0x839F6BE0
const unsigned char *AptActionInterpreter::runStream(const unsigned char *aActionStream, AptCIH *pCurrentContext, int nMaxStreamBytes, AptCharacterInst *pParentCharacter)
{
    if (nMaxStreamBytes == -1)
    {
        thisStack.push(pCurrentContext);
    }

    LocalContextT context;
    context.pCurrentContext = pCurrentContext;
    context.pCurWith = NULL;
    context.pInstruction = aActionStream;
    context.pRemoveWithAt = NULL;
    // looked up once, for the comparisons with super
    context.pSuper = getVariable(pCurrentContext, NULL, StringPool::GetString(SC_super));
    context.bEncounteredReturn = false;
    context.pParentCharacter = pParentCharacter;
    Actions eAction = AptActionInvalid;
    bool bMaxStreamBytesGreaterThanEqualToZero = (nMaxStreamBytes >= 0 ? true : false);
    const unsigned char *pEndOfActionStream = aActionStream + nMaxStreamBytes;

    int nPrevoiousStackFrameBase = mnStackFrameBase;
    mnStackFrameBase = stack.GetSize();
    int nStackSizePre = mnStackFrameBase;

    // an exception stops the stream (the stack is unwound to its handler)
    while (doUnwindStack() == false)
    {
#line 3392
        APT_ASSERT(!context.pRemoveWithAt || context.pInstruction <= context.pRemoveWithAt);
        if ((context.pInstruction == context.pRemoveWithAt) && context.pRemoveWithAt)
        {
            // end of a with block
            context.pCurWith->Release();
            context.pCurWith = NULL;
            context.pRemoveWithAt = NULL;
        }

        // End and Return set bEncounteredReturn
        if (context.bEncounteredReturn)
        {
            if ((eAction == AptActionEnd) && bMaxStreamBytesGreaterThanEqualToZero)
            {
                stackPush(gpUndefinedValue);
            }
            break;
        }
        eAction = (Actions)*context.pInstruction++;

        // a function's byte code may end right before an End action: do not run it
        if ((context.pInstruction > pEndOfActionStream) && bMaxStreamBytesGreaterThanEqualToZero)
        {
            stackPush(gpUndefinedValue);
            break;
        }
#line 3420
        APT_ASSERT(pCurrentContext == NULL || pCurrentContext->getRefCount() > 0);
#line 3423
        APT_ASSERT(sGlobalTable[eAction].mCheckAlignment == eAction);
        sGlobalTable[eAction].mFunctionPointer(this, &context);

        int nStackSizeCurrent = stack.GetSize();
#line 3431
        APT_ASSERT(nStackSizeCurrent >= nStackSizePre);
    }

    // leave the stream's stack frame (keeping a function's return value)
    int nStackSizePost = stack.GetSize();
    if (nStackSizePost > mnStackFrameBase)
    {
        if (bMaxStreamBytesGreaterThanEqualToZero)
        {
            stack.Pop(nStackSizePost - mnStackFrameBase - 1);
        }
        else
        {
            stack.Pop(nStackSizePost - mnStackFrameBase);
        }
    }
    mnStackFrameBase = nPrevoiousStackFrameBase;

    if (nMaxStreamBytes == -1)
    {
        thisStack.pop();
    }

    int iStackSize = stack.GetSize();
    bool bRelease = false;
    if (iStackSize == 0)
    {
        // the stack is empty: the temporaries can go
        bRelease = true;
    }
    else if ((iStackSize == 1) && (stack.At(0) == gpUndefinedValue))
    {
        bRelease = true;
    }
    if (bRelease)
    {
        if (gpValuesToRelease->GetNumValues() != 0)
        {
            gpValuesToRelease->ReleaseValues();
        }
    }
    return context.pInstruction;
}

/// \return  Whether a character is 7-bit ASCII (isascii is not on every platform).
static inline bool IsAsciiChar(int c)
{
    return (c <= 127) && (c >= 0);
}

/**
  \brief escape(): replaces every character that is not an ASCII letter or digit by %XX.
  \param sEsc  The string, escaped in place.
*/
// 0x83A123A0
void _escape(EAStringC &sEsc)
{
    char strBuffer[6] = "";
    char strBuffer1[2] = "";
    EAStringC sUnescapedCopy;
    sUnescapedCopy.ReserveSize(sEsc.Size() * 3);       // at most 3 times the original
    const char *pBuffer = sEsc.c_str();
    unsigned char cChar;
    strBuffer1[1] = 0;
    for (;;)
    {
        cChar = *pBuffer++;
        if (cChar == 0)
        {
            break;
        }
        if (!IsAsciiChar(cChar) || !isalnum(cChar))
        {
            sprintf(strBuffer, "%%%X", cChar);
            sUnescapedCopy += strBuffer;
        }
        else
        {
            strBuffer1[0] = cChar;
            sUnescapedCopy += strBuffer1;
        }
    }
    sEsc = sUnescapedCopy;
}

/**
  \brief The character of a %XX escape ("% " and other non-hex escapes give the second
         character, as Flash).
  \param a  The first hex digit.
  \param b  The second hex digit.
  \return   The character.
*/
// 0x839EBB90
char _escape2Char(const char a, const char b)
{
    if (!isxdigit(a))
    {
        return b;
    }
#line 3575
    APT_ASSERT(isxdigit(b));
    char sBuf[3];
    sBuf[0] = a;
    sBuf[1] = b;
    sBuf[2] = 0;
    unsigned long x = strtoul(sBuf, 0, 16);
    return (char)x;
}

/**
  \brief unescape(): decodes %XX escapes and '+' (a space).
  \param sEsc  The string, decoded in place.
*/
// 0x83A124C0
void _unEscape(EAStringC &sEsc)
{
    char strBuffer[2] = "*";
    EAStringC sUnescapedCopy;
    sUnescapedCopy.ReserveSize(sEsc.Size());
    const char *pBuffer = sEsc.c_str();
    unsigned char cChar;
    for (;;)
    {
        cChar = *pBuffer++;
        if (cChar == 0)
        {
            break;
        }
        if (cChar == '+')
        {
            strBuffer[0] = ' ';
        }
        else if (cChar == '%' && (*pBuffer) != 0)
        {
            strBuffer[0] = _escape2Char(*pBuffer, *(pBuffer + 1));
            pBuffer += 2;
        }
        else
        {
            strBuffer[0] = cChar;
        }
        sUnescapedCopy += strBuffer;
    }
    sEsc = sUnescapedCopy;
}

/**
  \brief Decodes the next "key=value" pair of a URL encoded list ("a=1&b=2").
  \param szURL   Where the pair starts.
  \param sKey    Receives the unescaped key.
  \param sValue  Receives the unescaped value.
  \return        Where the next pair starts, or NULL when there is no pair (no '=').
*/
// 0x83A125B8
const char *AptActionInterpreter::urlDecode(const char *szURL, EAStringC &sKey, EAStringC &sValue)
{
    const char *szCur = szURL;
    const char *szEquals = NULL;
    sKey.Clear();
    sValue.Clear();
    for ( ; szCur && *szCur && *szCur != '&'; szCur++)
    {
        if (*szCur == '=')
        {
            szEquals = szCur;
        }
    }
    if (szEquals)
    {
        sKey.Append(szURL, szEquals - szURL);
        _unEscape(sKey);
        ++szEquals;
        sValue.Append(szEquals, szCur - szEquals);
        _unEscape(sValue);
        if (*szCur == '&')
        {
            szCur++;
        }
    }
    else
    {
        szCur = NULL;
    }
    return szCur;
}

/**
  \brief Whether a getURL target is an fscommand ("FSCommand:...").
  \param szCommand  The target.
  \return           true for an fscommand.
*/
// 0x839EBC38
bool AptActionInterpreter::isFSCommand(const char *szCommand)
{
    if (strncmp(szCommand, FSCOMMAND, strlen(FSCOMMAND)) == 0)
    {
        return true;
    }
    return false;
}

/**
  \brief Hands an fscommand to the game (gAptFuncs.pfnCommand, without the "FSCommand:" prefix).
  \param szCommand  The target ("FSCommand:<command>").
  \param szParams   The command's arguments.
  \return           1.
*/
// 0x839EBC90
int AptActionInterpreter::doFSCommand(const char *szCommand, const char *szParams)
{
#line 3669
    APT_ASSERT(isFSCommand(szCommand));
    szCommand = &szCommand[strlen(FSCOMMAND)];
    gAptFuncs.pfnCommand(szCommand, szParams);
    return 1;
}

/**
  \brief End of an action stream: makes runStream leave its loop after this instruction.
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x839EBD50
void AptActionInterpreter::_FunctionAptActionEnd(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pLocalContext->bEncounteredReturn = 1;
}

/// nextFrame(): goes to the next frame of the current movie clip and stops there.
// 0x83A3F478
void AptActionInterpreter::_FunctionAptActionNextFrame(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptCIH *pCIH = pLocalContext->pCurrentContext->c_cih(false);
    pCIH->jumpToFrame(pCIH->GetSpriteInstBase()->mnFrame + 1);
    pCIH->SetIsPlaying(false);
}

/// prevFrame(): goes to the previous frame of the current movie clip and stops there.
// 0x83A3F520
void AptActionInterpreter::_FunctionAptActionPrevFrame(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptCIH *pCIH = pLocalContext->pCurrentContext->c_cih(false);
    pCIH->jumpToFrame(pCIH->GetSpriteInstBase()->mnFrame - 1);
    pCIH->SetIsPlaying(false);
}

/// play(): starts the tellTarget movie clip, else the current one (not a level).
// 0x839F6EB0
void AptActionInterpreter::_FunctionAptActionPlay(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptCIH *pCurrentContext = pLocalContext->pCurrentContext;
    if (!pCurrentContext->isUndefined() && !pCurrentContext->IsLevelInst())
    {
        if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH(false))
        {
            pLocalContext->pCurWith->c_cih(false)->SetIsPlaying(true);
        }
        else if (pLocalContext->pCurrentContext->isCIH(false))
        {
            pCurrentContext->c_cih(false)->SetIsPlaying(true);
        }
    }
}

/// stop(): stops the current movie clip (not a level).
// 0x839F6F90
void AptActionInterpreter::_FunctionAptActionStop(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptCIH *pCurrentContext = pLocalContext->pCurrentContext;
    if (!pCurrentContext->isUndefined() && !pCurrentContext->IsLevelInst() && pCurrentContext->GetCharacterInst() != NULL)
    {
        pCurrentContext->c_cih(false)->SetIsPlaying(false);
    }
}

/// toggleHighQuality(): not supported.
// 0x839EBD60
void AptActionInterpreter::_FunctionAptActionToggleQuality(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 3841
    APT_ASSERT(false && " [APT] \"Toggle Quality\" is NOT supported. Please do not use this in your actionscript\n");
}

/// stopAllSounds(): nothing to do (no sound objects in this build).
// 0x839EBD88
void AptActionInterpreter::_FunctionAptActionStopSounds(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
}

/// a + b (Flash 4 numeric add); AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A05820
void AptActionInterpreter::_FunctionAptActionAdd(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        // both integers: no float arithmetic
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptInteger::Create(iA + iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptFloat::Create(fA + fB);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// b - a; AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A05930
void AptActionInterpreter::_FunctionAptActionSubtract(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptInteger::Create(iB - iA);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptFloat::Create(fB - fA);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// a * b; AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A05A40
void AptActionInterpreter::_FunctionAptActionMultiply(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptInteger::Create(iA * iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptFloat::Create(fA * fB);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// b / a, always in floats; dividing by 0 gives undefined. AS2 (SWF 7): undefined if an operand
/// is undefined.
// 0x83A05B50
void AptActionInterpreter::_FunctionAptActionDivide(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;
    float fFloat1;
    float fFloat2;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        fFloat1 = pA->toFloat();
        fFloat2 = pB->toFloat();
        if (fFloat1 == 0.f)
        {
            pResult = gpUndefinedValue;
        }
        else
        {
            pResult = AptFloat::Create(fFloat2 / fFloat1);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// a == b (Flash 4 numeric equality, floats within APT_EPSILON); AS2 (SWF 7): undefined if an
/// operand is undefined.
// 0x839F7030
void AptActionInterpreter::_FunctionAptActionEquals(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iA == iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create(fabsf(fA - fB) < APT_EPSILON);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// b < a (Flash 4 numeric); AS2 (SWF 7): undefined if an operand is undefined.
// 0x839F7160
void AptActionInterpreter::_FunctionAptActionLessThan(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iB < iA);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create(fB < fA);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// a && b (Flash 4 logical and of numbers); AS2 (SWF 7): undefined if an operand is undefined.
// 0x839F7278
void AptActionInterpreter::_FunctionAptActionAnd(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iA && iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create((fA != 0.f && fB != 0.f) ? true : false);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// a || b (Flash 4 logical or of numbers); AS2 (SWF 7): undefined if an operand is undefined.
// 0x839F73A8
void AptActionInterpreter::_FunctionAptActionOr(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        if (pA->isInteger() && pB->isInteger())
        {
            int iA = pA->c_integer()->GetInt();
            int iB = pB->c_integer()->GetInt();
            pResult = AptBoolean::Create(iA || iB);
        }
        else
        {
            float fA = pA->toFloat();
            float fB = pB->toFloat();
            pResult = AptBoolean::Create((fA != 0.f || fB != 0.f) ? true : false);
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// !a.
// 0x839F74D8
void AptActionInterpreter::_FunctionAptActionNot(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    AptValue *pRetValue = AptBoolean::Create(!pValue->toBool());
    pInterpreter->stackPop();
    pInterpreter->stackPush(pRetValue);
}

/// a eq b (string equality); AS2 (SWF 7): one undefined operand gives undefined, two are equal.
// 0x83A0C978
void AptActionInterpreter::_FunctionAptActionStringEquals(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;
    int nResult = 0;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined())
        {
            nResult++;
        }
        if (pB->isUndefined())
        {
            nResult++;
        }
        switch (nResult)
        {
            case 0:
                // neither one is undefined, so drop thru
                break;
            case 1:
                // if only one value is undefined, return undefined
                pResult = gpUndefinedValue;
                break;
            case 2:
                // if both values are undefined, they are equal
                pResult = AptBoolean::Create(true);
                break;
        }
    }
    if (pResult == NULL)
    {
        TO_STRING(pA, psAString);
        TO_STRING(pB, psBString);
        pResult = AptBoolean::Create(*psAString == *psBString);
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// length(a): the string's size in bytes.
// 0x83A0CA88
void AptActionInterpreter::_FunctionAptActionStringLength(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    TO_STRING(pA, psAString);
    AptInteger *pResult = AptInteger::Create(psAString->Size());
    pInterpreter->stackPop(1);
    pInterpreter->stackPush(pResult);
}

/// substring(string, index, count): index 1-based; a negative count takes the rest.
// 0x83A1AB78
void AptActionInterpreter::_FunctionAptActionSubString(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pCount = pInterpreter->stackAt(0);
    AptValue *pIndex = pInterpreter->stackAt(1);
    AptValue *pStr = pInterpreter->stackAt(2);
    int nCount, nIndex;

    nCount = pCount->toInteger();
    nIndex = pIndex->toInteger();
    --nIndex;       // 1 based instead of 0
    if (nIndex < 0)
    {
        nIndex = 0;
    }

    TO_STRING(pStr, psString);
    AptString *pSubStr = AptString::Create();
    if (nCount == 0)
    {
        pSubStr->GetInternalString()->Clear();
    }
    else if (nCount < 0)
    {
        *pSubStr->GetInternalString() = psString->UTF8_Mid(nIndex);
    }
    else
    {
        *pSubStr->GetInternalString() = psString->UTF8_Mid(nIndex, nCount);
    }
    pInterpreter->stackPop(3);
    pInterpreter->stackPush(pSubStr);
}

/// Pops a value, but never below the current function's stack frame (Flash compilers pop more
/// than they push); an emptied stack releases the values queued for release.
// 0x839F7540
void AptActionInterpreter::_FunctionAptActionPop(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    int stackElements = pInterpreter->stack.GetSize();
    if (stackElements > pInterpreter->mnStackFrameBase)
    {
        pInterpreter->stackPop();
    }
    if (stackElements == 1)
    {
        // the stack is empty, the intermediate objects can go
        if (gpValuesToRelease->GetNumValues() != 0)
        {
            gpValuesToRelease->ReleaseValues();
        }
    }
}

/// int(a); AS2 (SWF 7): undefined stays undefined.
// 0x83A05C28
void AptActionInterpreter::_FunctionAptActionToInteger(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    int nInt;
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pValue->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        nInt = pValue->toInteger();
        pResult = AptInteger::Create(nInt);
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pResult);
}

/// Replaces the name on top of the stack by the variable's value (an undefined name stays).
// 0x83A348F0
void AptActionInterpreter::_FunctionAptActionGetVariable(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pName = pInterpreter->stackAt(0);
    if (!pName->isUndefined())
    {
        AptValue *pValue = NULL;
        TO_STRING(pName, psBuf);
        pValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, psBuf, true);
        pInterpreter->stackPop();
        pInterpreter->stackPush(pValue);
    }
}

/// Sets the variable named below the top of the stack to the top value; an emptied stack
/// releases the values queued for release.
// 0x83A349B0
void AptActionInterpreter::_FunctionAptActionSetVariable(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    AptValue *pName = pInterpreter->stackAt(1);
    TO_STRING(pName, psBuf);
    pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, psBuf, pValue, true);
    pInterpreter->stackPop(2);
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// tellTarget(path) with the path on the stack: an empty path ends the tellTarget.
// 0x83A3A8D0
void AptActionInterpreter::_FunctionAptActionSetTarget2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pObject = pInterpreter->stackAt(0);
    TO_STRING(pObject, psBuf);
    if (0 == psBuf->Size())
    {
        if (pLocalContext->pCurWith)
        {
            pLocalContext->pCurWith->Release();
        }
        pLocalContext->pCurWith = 0;
    }
    else
    {
#line 4732
        APT_ASSERT(!pLocalContext->pCurWith);
        AptValue *pTarget = getObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, psBuf);
        APT_ASSERT(pTarget);
        pLocalContext->pRemoveWithAt = 0;
        pLocalContext->pCurWith = pTarget;
        pLocalContext->pCurWith->AddRef();
    }
    pInterpreter->stackPop();
}

/// b add a (string concatenation).
// 0x83A229D0
void AptActionInterpreter::_FunctionAptActionStringAdd(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptString *pResult = AptString::Create();
    pB->Append_ToString(*pResult->GetInternalString());
    pA->Append_ToString(*pResult->GetInternalString());
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// getProperty(target, index): the target's property by number (gaszPropertyNames).
// 0x83A3A9E0
void AptActionInterpreter::_FunctionAptActionGetProperty(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pIndex = pInterpreter->stackAt(0);
    AptValue *pTarget = pInterpreter->stackAt(1);
    AptValue *pObject;
    valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pTarget, &pObject);
    if (pObject)
    {
        // normally floats, sometimes ints, always integral numbers
        unsigned int nInt = pIndex->toInteger();
        AptValue *pPropValue = pInterpreter->getVariable(pObject, pLocalContext->pCurWith, StringPool::GetString(gaszPropertyNames[nInt]), true);
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(pPropValue);
    }
    else
    {
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

/// setProperty(target, index, value): sets the target's property by number (gaszPropertyNames).
// 0x83A3AAB0
void AptActionInterpreter::_FunctionAptActionSetProperty(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    AptValue *pIndex = pInterpreter->stackAt(1);
    AptValue *pTarget = pInterpreter->stackAt(2);
    AptValue *pObject;
    valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pTarget, &pObject);
    unsigned int nInt = pIndex->toInteger();
    if (pObject)
    {
        pInterpreter->setVariable(pObject, pLocalContext->pCurWith, StringPool::GetString(gaszPropertyNames[nInt]), pValue, true);
    }
    pInterpreter->stackPop(3);
}

/// duplicateMovieClip(source, target, depth).
// 0x83A41AC8
void AptActionInterpreter::_FunctionAptActionCloneSprite(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pDepth = pInterpreter->stackAt(0);
    AptValue *pTarget = pInterpreter->stackAt(1);
    AptValue *pSource = pInterpreter->stackAt(2);
    int nDepthInt = pDepth->toInteger();
    pInterpreter->_doCloneSprite(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pSource, pTarget, nDepthInt, NULL);
    pInterpreter->stackPop(3);
}

/// removeMovieClip(path): removes a duplicated movie clip from its parent's display list.
// 0x83A3AB60
void AptActionInterpreter::_FunctionAptActionRemoveSprite(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pPath = pInterpreter->stackAt(0);
    AptValue *pObject;
    if (!pPath->isUndefined())      // lets Apt continue when the path is not found
    {
        valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pPath, &pObject);
        if (pObject && pObject->isCIH(false))
        {
            AptCIH *pCIH = pObject->c_cih(false);
            AptCharacterSpriteInstBase *pParentInst = pCIH->GetDisplayListParent()->GetSpriteInstBase();
            pParentInst->mDisplayList.removeClonedObject(pCIH);
        }
    }
    pInterpreter->stackPop();
}

/// trace(value): prints the value through pfnDebugPrint.
// 0x83A0CB60
void AptActionInterpreter::_FunctionAptActionTrace(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    TO_STRING(pValue, psBuf);
    gAptFuncs.pfnDebugPrint("AptTrace: %s\n", psBuf->c_str());
    pInterpreter->stackPop();
}

/**
  \brief startDrag(target, lockCenter[, left, top, right, bottom]): makes the target the
         animation target's dragged movie clip; the drag position matrix holds the mouse offset
         (tx, ty; 0 with lockCenter) and the bounds (a, b, c, d; -9999 for none).
*/
// 0x83A34A90
void AptActionInterpreter::_FunctionAptActionStartDragMovie(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pTarget = pInterpreter->stackAt(0);
    if (pTarget->isString())
    {
        AptValue *pContext = NULL;
        EAStringC sVar;
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pTarget->c_string()->GetInternalString(), &pContext, sVar);
        pTarget = pInterpreter->getVariable(pContext, pLocalContext->pCurWith, &sVar, true);
    }
#line 4990
    APT_ASSERT(pTarget->isCIH());
    int nParams = 3;
    pTarget->AddRef();
    GetTargetSim()->GetAnimationTarget()->SetDragMC(pTarget);                  // the new dragged clip
    GetTargetSim()->GetAnimationTarget()->GetDragPos()->tx = 0.f;               // reset the drag position matrix
    GetTargetSim()->GetAnimationTarget()->GetDragPos()->ty = 0.f;
    GetTargetSim()->GetAnimationTarget()->GetDragPos()->a = -9999.f;
    GetTargetSim()->GetAnimationTarget()->GetDragPos()->b = -9999.f;
    GetTargetSim()->GetAnimationTarget()->GetDragPos()->c = -9999.f;
    GetTargetSim()->GetAnimationTarget()->GetDragPos()->d = -9999.f;

    // lockCenter false: keep the offset between the mouse and the clip
    if (!pInterpreter->stackAt(1)->isInteger())
    {
        GetTargetSim()->GetAnimationTarget()->GetDragPos()->tx = GetTargetSim()->GetAnimationTarget()->GetXMousePos() - pTarget->c_cih(false)->GetPositionMatrixConst()->tx;
        GetTargetSim()->GetAnimationTarget()->GetDragPos()->ty = GetTargetSim()->GetAnimationTarget()->GetYMousePos() - pTarget->c_cih(false)->GetPositionMatrixConst()->ty;
    }

    // the boundary box parameters are set
    if (pInterpreter->stackAt(2)->isInteger())
    {
        nParams += 4;
        GetTargetSim()->GetAnimationTarget()->GetDragPos()->d = pInterpreter->stackAt(3)->toFloat();
        GetTargetSim()->GetAnimationTarget()->GetDragPos()->c = pInterpreter->stackAt(4)->toFloat();
        GetTargetSim()->GetAnimationTarget()->GetDragPos()->b = pInterpreter->stackAt(5)->toFloat();
        GetTargetSim()->GetAnimationTarget()->GetDragPos()->a = pInterpreter->stackAt(6)->toFloat();
    }
    pInterpreter->stackPop(nParams);
}

/// stopDrag(): releases the dragged movie clip.
// 0x839EBD90
void AptActionInterpreter::_FunctionAptActionStopDragMovie(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pDrag = GetTargetSim()->GetAnimationTarget()->GetDragMC();
    if (pDrag)
    {
        pDrag->Release();
    }
    GetTargetSim()->GetAnimationTarget()->SetDragMC(gpUndefinedValue);
}

/// Not implemented.
// 0x839EBDF0
void AptActionInterpreter::_FunctionAptActionStringLessThan(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 5068
    APT_ASSERT(false);
}

/// random(max): an integer in [0, max); an undefined max gives 0.
// 0x83A05CA0
void AptActionInterpreter::_FunctionAptActionRandom(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pMax = pInterpreter->stackAt(0);
    // binary: no check for max 0 (the division traps); kept
    int nRand = pMax->isUndefined() ? 0 : AptRand() % pMax->toInteger();
    AptInteger *pRand = AptInteger::Create(nRand);
    pInterpreter->stackPop();
    pInterpreter->stackPush(pRand);
}

/// Not implemented.
// 0x839EBE18
void AptActionInterpreter::_FunctionAptActionMBLength(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 5125
    APT_ASSERT(false);
}

/// Not implemented.
// 0x839EBE40
void AptActionInterpreter::_FunctionAptActionCharToAscii(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 5154
    APT_ASSERT(false);
}

/// chr(code): the one-character string.
// 0x83A1ACB8
void AptActionInterpreter::_FunctionAptActionAsciiToChar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pVal = pInterpreter->stackAt(0);
    if (!pVal->isUndefined())
    {
        AptString *pTargetString = AptString::Create();
        *pTargetString->GetInternalString() = EAStringC(pVal->toInteger(), 1);
        pInterpreter->stackPop();
        pInterpreter->stackPush(pTargetString);
    }
    else
    {
        pInterpreter->stackPop();
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

/// getTimer(): the ticks run since Apt was initialized.
// 0x83A05D60
void AptActionInterpreter::_FunctionAptActionGetTimer(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(AptInteger::Create(gnCurTick));
}

/// Not implemented.
// 0x839EBE68
void AptActionInterpreter::_FunctionAptActionMBSubString(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 5240
    APT_ASSERT(false);
}

/// Not implemented.
// 0x839EBE90
void AptActionInterpreter::_FunctionAptActionMBCharToAscii(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 5270
    APT_ASSERT(false);
}

/// Not implemented.
// 0x839EBEB8
void AptActionInterpreter::_FunctionAptActionMBAsciiToChar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 5299
    APT_ASSERT(false);
}

/// delete object.member: deletes the member (sets it to NULL) and pushes 1.
// 0x83A34D88
void AptActionInterpreter::_FunctionAptActionDelete(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pName = pInterpreter->stackAt(0);
    AptValue *pObject = pInterpreter->stackAt(1);
    if (pObject->ContainsNativeHashVirtual())
    {
        TO_STRING(pName, psBuf);
        pInterpreter->setVariable(pObject, pLocalContext->pCurWith, psBuf, NULL, 1, 1, 0);
    }
    pInterpreter->stackPop(2);
    // the result of the delete: always assumed to succeed
    pInterpreter->stackPush(AptInteger::Create(1));
}

/// delete variable: deletes the variable (a path) and pushes 1.
// 0x83A34E40
void AptActionInterpreter::_FunctionAptActionDelete2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pName = pInterpreter->stackAt(0);
    TO_STRING(pName, psBuf);
    pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, psBuf, NULL, 1, 1, 0);
    pInterpreter->stackPop();
    pInterpreter->stackPush(AptInteger::Create(1));
}

/// var name = value: sets a local variable of the running function (or of the context outside functions).
// 0x83A34ED8
void AptActionInterpreter::_FunctionAptActionDefineLocal(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    AptValue *pVariable = pInterpreter->stackAt(1);
    if (pInterpreter->mpCurrentFunction)
    {
        pInterpreter->mpCurrentFunction->SetInLocalScope(pVariable->c_string()->GetInternalString(), pValue);
    }
    else
    {
        pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pVariable->c_string()->GetInternalString(), pValue, false);
    }
    pInterpreter->stackPop(2);
}

/// name(params...): calls the function a name (path) or value stands for, in the object that
/// holds it (an array calls its first element: Flash's ["f" + x]() syntax).
// 0x83A34F98
void AptActionInterpreter::_FunctionAptActionCallFunction(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pName = pInterpreter->stackAt(0);
    AptValue *pParams = pInterpreter->stackAt(1);
    EAStringC sVar;
    int nParams = pParams->toInteger();
    AptValue *pFunctionValue = 0;
    AptValue *pContext = 0;

    if (pName->isArray())
    {
        pName = pName->c_array()->get(0);
    }
    if (pName->isString())
    {
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pName->c_string()->GetInternalString(), &pContext, sVar);
        pFunctionValue = pInterpreter->getVariable(pContext, pLocalContext->pCurWith, &sVar, true);
    }
    else
    {
        pFunctionValue = pName;
    }
    pFunctionValue->AddRef();
    pName = NULL;       // the pop may delete these
    pParams = NULL;
    pInterpreter->stackPop(2);

    pInterpreter->debugCallStack.Push(new DebugCallStackInfoT(sVar.c_str(), pContext ? pContext : pLocalContext->pCurrentContext, AptActionType_CallFunction));
    pInterpreter->callFunction(pContext ? pContext : pLocalContext->pCurrentContext, pFunctionValue, nParams, 0, 0);
    pInterpreter->debugCallStack.Pop();
    pFunctionValue->Release();
}

/// return: ends the running function's stream.
// 0x839EBEE0
void AptActionInterpreter::_FunctionAptActionReturn(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pLocalContext->bEncounteredReturn = 1;
}

/// b % a in floats (fmod); a 0 divisor gives undefined. AS2 (SWF 7): undefined if an operand is
/// undefined.
// 0x83A05DA0
void AptActionInterpreter::_FunctionAptActionModulo(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;
    float fFloat1;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        fFloat1 = pA->toFloat();
        if (fFloat1 == 0.f)
        {
            pResult = gpUndefinedValue;
        }
        else
        {
            pResult = AptFloat::Create((float)fmod((double)pB->toFloat(), (double)fFloat1));
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/// new name(params...): creates an object (_createObject) and pushes it (undefined when there
/// is no such constructor).
// 0x83A351E0
void AptActionInterpreter::_FunctionAptActionNewObject(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pObjectName = pInterpreter->stackAt(0);
    AptValue *pParams = pInterpreter->stackAt(1);
    int nParams;
    TO_STRING(pObjectName, psObject);
    nParams = pParams->toInteger();
    pObjectName = NULL;     // the pop may delete these
    pParams = NULL;
    pInterpreter->stackPop(2);

    AptValue *pObject = pInterpreter->_createObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, psObject, nParams, true);
    if (pObject)
    {
        pInterpreter->stackPush(pObject);
        pObject->Release();     // the extra reference of _createObject
    }
    else
    {
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

/// var name: declares a local variable (undefined) unless it exists.
// 0x83A352B8
void AptActionInterpreter::_FunctionAptActionDefineLocal2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pVariable = pInterpreter->stackAt(0);
    EAStringC *pName = pVariable->c_string()->GetInternalString();
    AptValue *pOldValue = gpUndefinedValue;
    if (pInterpreter->mpCurrentFunction)
    {
        AptScriptFunctionBase *pFunc = pInterpreter->mpCurrentFunction;
        if (!pFunc->ExistsInLocalScope(pName))
        {
            pFunc->SetInLocalScope(pName, gpUndefinedValue);
        }
    }
    else
    {
        pOldValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pName, false);
        if (pOldValue->isUndefined())
        {
            pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pName, gpUndefinedValue, false);
        }
    }
    pInterpreter->stackPop();
}

/// [a, b, ...]: makes an array of the n values on the stack.
// 0x83A1ADB8
void AptActionInterpreter::_FunctionAptActionInitArray(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pNumElements = pInterpreter->stackAt(0);
    int nNumElements = pNumElements->toInteger();
    pNumElements = NULL;    // the pop may delete it
    pInterpreter->stackPop();

    AptArray *pArray = new AptArray();
    pArray->AddRef();
    for (int i = 0; i < nNumElements; ++i)
    {
        pArray->set(i, pInterpreter->stackAt(i));
    }
    pInterpreter->stackSafePop(nNumElements);
    pInterpreter->stackPushNoInc(pArray);
}

/// {name: value, ...}: makes an object of the n name/value pairs on the stack.
// 0x83A353E0
void AptActionInterpreter::_FunctionAptActionInitObject(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pNumElements = pInterpreter->stackAt(0);
    int nNumElements = pNumElements->toInteger();
    pNumElements = NULL;    // the pop may delete it
    pInterpreter->stackPop();

    AptValue *pObject = pInterpreter->_createObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, StringPool::GetString(SC_Object), 0, true);
    if (pObject)
    {
        for (int i = 0, stkReg = 0; i < nNumElements; i++, stkReg += 2)
        {
            AptValue *pValue = pInterpreter->stackAt(stkReg);
            AptValue *pName = pInterpreter->stackAt(stkReg + 1);
            TO_STRING(pName, psBuf);
            static_cast<AptObject *>(pObject)->Set(psBuf, pValue);
        }
        pInterpreter->stackPop(2 * nNumElements);
        pInterpreter->stackPush(pObject);
        pObject->Release();     // the extra reference of _createObject
    }
    else
    {
        pInterpreter->stackSafePop(2 * nNumElements);
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

/// typeof a: "number", "boolean", "string", "object", "movieclip", "null", "undefined" or "function".
// 0x83A1AF10
void AptActionInterpreter::_FunctionAptActionTypeOf(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    AptString *pString = AptString::Create();
    if (pValue->getIsDefined())
    {
        if (pValue->isInteger() || pValue->isFloat())
        {
            pString->cpy(StringPool::GetString(SC_Number)->c_str());
        }
        else if (pValue->isBoolean())
        {
            pString->cpy(StringPool::GetString(SC_Boolean)->c_str());
        }
        else if (pValue->isString())
        {
            pString->cpy(StringPool::GetString(SC_String)->c_str());
        }
        else if (pValue->isObject() || pValue->isArray())
        {
            pString->cpy(StringPool::GetString(SC_Object)->c_str());
        }
        else if (pValue->isCIH())
        {
            // only sprites (and animations) are movie clips
            if (pValue->c_cih(false)->IsSpriteInst() || pValue->c_cih(false)->IsAnimationInst())
            {
                pString->cpy(StringPool::GetString(SC_MovieClip)->c_str());
            }
            else if (pValue->c_cih(false)->IsLevelInst())
            {
                pString->cpy(StringPool::GetString(SC_Undefined)->c_str());
            }
            else
            {
                pString->cpy(StringPool::GetString(SC_Object)->c_str());
            }
        }
        else if (pValue->isNone())
        {
            pString->cpy(StringPool::GetString(SC_null)->c_str());
        }
        else if (pValue->isUndefined())
        {
            pString->cpy(StringPool::GetString(SC_Undefined)->c_str());
        }
        else if (pValue->isScriptFunction() || pValue->isNativeFunction())
        {
            pString->cpy(StringPool::GetString(SC_Function)->c_str());
        }
    }
    else
    {
        pString->cpy(StringPool::GetString(SC_Undefined)->c_str());
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pString);
}

/// targetPath(clip): the clip's dot path (an empty string for other objects, undefined when
/// there is no such object).
// 0x83A3AC30
void AptActionInterpreter::_FunctionAptActionTargetPath(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    EAStringC sBuf;
    AptValue *pObject = pInterpreter->stackAt(0);
    AptValue *pContext;
    valueToObject(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pObject, &pContext);
    if (pContext)
    {
        if (pContext->isCIH())
        {
            getName(pContext->c_cih(false), sBuf);
        }
        else
        {
            sBuf = "";
        }
        AptString *pTargetString = AptString::Create();
        *pTargetString->GetInternalString() = sBuf;
        pInterpreter->stackPop();
        pInterpreter->stackPush(pTargetString);
    }
    else
    {
        pInterpreter->stackPop();
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

/// for..in over the current scope (Flash 5 form): see _doEnumerate.
// 0x83A35578
void AptActionInterpreter::_FunctionAptActionEnumerate(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->_doEnumerate(pLocalContext->pCurrentContext, pLocalContext->pCurWith);
}

/// b + a (Flash 5 typed add): string concatenation if either is a string, else an integer or
/// float sum; (AS2) undefined with undefined operands.
// 0x83A22A50
void AptActionInterpreter::_FunctionAptActionAdd2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    int nSwfVersion = AptGetSwfVersion();
    if (pA->isString() || pB->isString())
    {
        AptString *pBA = _concatAsStrings(pA, pB);
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(pBA);
    }
    else if ((pA->isInteger() || pB->isInteger()) && (!pA->isFloat() && !pB->isFloat()))
    {
        if (nSwfVersion == APT_AS2_SWF_VERSION)
        {
            if (pA->isUndefined() || pB->isUndefined())
            {
                pInterpreter->stackPop(2);
                pInterpreter->stackPush(gpUndefinedValue);
                return;
            }
        }
        int nInt1 = pA->toInteger();
        int nInt2 = pB->toInteger();
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(AptInteger::Create(nInt1 + nInt2));
    }
    else
    {
        if (nSwfVersion == APT_AS2_SWF_VERSION)
        {
            if (pA->isUndefined() || pB->isUndefined())
            {
                pInterpreter->stackPop(2);
                pInterpreter->stackPush(gpUndefinedValue);
                return;
            }
        }
        float fFloat1 = pA->toFloat();
        float fFloat2 = pB->toFloat();
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(AptFloat::Create(fFloat1 + fFloat2));
    }
}

/// b < a (Flash 5 typed compare): strings by strcmp, numbers by value; undefined when either is
/// NaN, or (AS2) undefined.
// 0x83A22C38
void AptActionInterpreter::_FunctionAptActionLessThan2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    int nResult = 0;
    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(gpUndefinedValue);
            return;
        }
    }
    if (pA->isString() && pB->isString())
    {
        nResult = strcmp(pB->c_string()->GetInternalString()->c_str(), pA->c_string()->GetInternalString()->c_str()) < 0;
    }
    else if (_isNaN(pA) || _isNaN(pB))
    {
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(gpUndefinedValue);
        return;
    }
    else if (pA->isFloat() || pB->isFloat())
    {
        nResult = (pB->toFloat() < pA->toFloat());
    }
    else
    {
        nResult = (pB->toInteger() < pA->toInteger());
    }
    AptBoolean *pResult = AptBoolean::Create(nResult != 0);
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(pResult);
}

/**
  \brief a == b (Flash 5 typed equality): levels count as undefined; (AS2) undefined equals
         only undefined; numbers, booleans and strings compare by value (a number and a numeric
         string as integers, or as floats within 0.001 when either has a decimal point),
         other values by identity.
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x83A22E18
void AptActionInterpreter::_FunctionAptActionEquals2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    int nResult = 0;

    if (pA->isCIH() && pA->c_cih(false)->IsLevelInst())
    {
        pA = gpUndefinedValue;
    }
    if (pB->isCIH() && pB->c_cih(false)->IsLevelInst())
    {
        pB = gpUndefinedValue;
    }

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined())
        {
            nResult++;
        }
        if (pB->isUndefined())
        {
            nResult++;
        }
        if (nResult > 0)
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(AptBoolean::Create(nResult == 2));
            return;
        }
    }

    if (((pA->isInteger() || pA->isFloat() || pA->isBoolean() || pA->isString()) &&
         (pB->isInteger() || pB->isFloat() || pB->isBoolean() || pB->isString())) ||
        (pA->getVtblIndex() == pB->getVtblIndex()))
    {
        if (pA->isUndefined())
        {
            // null and undefined
            nResult = 1;
        }
        else if (pA->isInteger() && pB->isInteger())
        {
            nResult = (pA->toInteger() == pB->toInteger());
        }
        else if (pA->isFloat() && pB->isFloat())
        {
            nResult = (pA->toFloat() == pB->toFloat());
        }
        else if (pA->isString() && pB->isString())
        {
            if (*pB->c_string()->GetInternalString() == *pA->c_string()->GetInternalString())
            {
                nResult = 1;
            }
        }
        else if (((pA->isInteger() || pA->isFloat()) && !_isNaN(pB)) || ((pB->isInteger() || pB->isFloat()) && !_isNaN(pA)))
        {
            // a number and a number or numeric string
            bool fStrAIsFloat = false;
            bool fStrBIsFloat = false;
            if (pA->isString() || pA->isFloat())
            {
                if (pA->isFloat() || (pA->c_string()->GetInternalString()->Find('.') != -1))
                {
                    fStrAIsFloat = true;
                }
            }
            if (pB->isString() || pB->isFloat())
            {
                if (pB->isFloat() || (pB->c_string()->GetInternalString()->Find('.') != -1))
                {
                    fStrBIsFloat = true;
                }
            }
            if (pA->isInteger())
            {
                int nA = pA->toInteger();
                if (fStrBIsFloat)
                {
                    float fB = pB->toFloat();
                    nResult = fabsf(nA - fB) < 0.001f;
                }
                else
                {
                    int nB = pB->toInteger();
                    nResult = (nA == nB);
                }
            }
            else if (pB->isInteger())
            {
                int nB = pB->toInteger();
                if (fStrAIsFloat)
                {
                    float fA = pA->toFloat();
                    nResult = fabsf(fA - nB) < 0.001f;
                }
                else
                {
                    int nA = pA->toInteger();
                    nResult = (nA == nB);
                }
            }
            else
            {
                float fA = pA->toFloat();
                float fB = pB->toFloat();
                nResult = fabsf(fA - fB) < 0.001f;
            }
        }
        else
        {
            // neither is a number
            if (pA->isString() && !pB->isBoolean())
            {
                TO_STRING(pA, psAString);
                TO_STRING(pB, psBString);
                nResult = *psAString == *psBString ? 1 : 0;
            }
            else if ((pA->isBoolean() && !pB->isString()) || (pB->isBoolean() && !pA->isString()))
            {
                nResult = pA->toInteger() == pB->toInteger() ? 1 : 0;
            }
            else
            {
                // objects: the same object
                nResult = (pA == pB);
            }
        }
    }
    else
    {
        if (pA->isUndefined() && pB->isUndefined())
        {
            nResult = 1;
        }
    }
    pInterpreter->stackPop(2);
    pInterpreter->stackPush(AptBoolean::Create(nResult != 0));
}

/// Number(a): numbers stay; NaN strings and (AS2) undefined give undefined; a string with a
/// decimal point inside becomes a float, others an integer.
// 0x83A234D0
void AptActionInterpreter::_FunctionAptActionToNumber(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    if (!pValue->isFloat() && !pValue->isInteger())
    {
        AptValue *pNew = gpUndefinedValue;
        if (!_isNaN(pValue) && !(AptGetSwfVersion() == APT_AS2_SWF_VERSION && pValue->isUndefined()))
        {
            TO_STRING(pValue, psBuf);
            int place = psBuf->UTF8_Find(".");
            if (place == -1 || place == psBuf->Size())
            {
                pNew = AptInteger::Create(pValue->toInteger());
            }
            else
            {
                pNew = AptFloat::Create(pValue->toFloat());
            }
        }
        pInterpreter->stackPop();
        pInterpreter->stackPush(pNew);
    }
}

/// String(a): strings stay, other values are converted.
// 0x83A235D8
void AptActionInterpreter::_FunctionAptActionToString(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    if (!pValue->isString())
    {
        AptString *pStr = AptString::Create();
        pValue->Append_ToString(*pStr->GetInternalString());
        pInterpreter->stackPop();
        pInterpreter->stackPush(pStr);
    }
}

/// Pushes the top value again.
// 0x839F75A0
void AptActionInterpreter::_FunctionAptActionPushDuplicate(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    pInterpreter->stackPush(pValue);
}

/// Swaps the two top values (their references move along).
// 0x839F75E0
void AptActionInterpreter::_FunctionAptActionStackSwap(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue1 = pInterpreter->stackAt(0);
    AptValue *pValue2 = pInterpreter->stackAt(1);
    pInterpreter->stackPopNoDec();
    pInterpreter->stackPopNoDec();
    pInterpreter->stackPushNoInc(pValue1);
    pInterpreter->stackPushNoInc(pValue2);
}

/// object[name] / object.name: an array element by index, an extern variable (asked from the
/// game), else the member (undefined for an undefined object or name).
// 0x83A35588
void AptActionInterpreter::_FunctionAptActionGetMember(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pName = pInterpreter->stackAt(0);
    AptValue *pObject = pInterpreter->stackAt(1);
    if (pObject->isUndefined() || pName->isUndefined())
    {
        pInterpreter->stackPop(2);
        pInterpreter->stackPush(gpUndefinedValue);
    }
    else if (pObject->isArray() && (pName->isInteger() || pName->isFloat()))
    {
        AptArray *pArray = pObject->c_array();
        AptValue *pValue = pArray->get(pName->toInteger());
        pInterpreter->stackPopAndPush(2, pValue);
    }
    else if (pObject->isExtern())
    {
        AptValue *pValue = gAptFuncs.pfnGetExternVariable(pName->c_string()->GetInternalString()->c_str());
        pInterpreter->stackPopAndPush(2, pValue);
    }
    else
    {
        TO_STRING(pName, psBuf);
        AptValue *pValue = pInterpreter->getVariable(pObject, NULL, psBuf, true, false, true);
        pInterpreter->stackPopAndPush(2, pValue);
    }
}

/// object[name] = value / object.name = value: an array element by index, a member (setting
/// __proto__ marks the object as having a class), or an extern variable (handed to the game).
// 0x83A35780
void AptActionInterpreter::_FunctionAptActionSetMember(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->stackAt(0);
    AptValue *pName = pInterpreter->stackAt(1);
    AptValue *pObject = pInterpreter->stackAt(2);
    if (pObject->isArray() && (pName->isInteger() || pName->isFloat()))
    {
        AptArray *pArray = pObject->c_array();
        pArray->set(pName->toInteger(), pValue);
    }
    else if (pObject->ContainsNativeHashVirtual() || pObject->isCIH())
    {
        if (pName->isString())
        {
            EAStringC *sBuf = pName->c_string()->GetInternalString();
            pInterpreter->setVariable(pObject, pLocalContext->pCurWith, sBuf, pValue, true, false, true);
            if ((*sBuf == *StringPool::GetString(SC___proto__)) && (pObject->isObject() || pObject->isCIH()))
            {
                pObject->SetHasClass(1);
            }
        }
        else
        {
            EAStringC sBuf;
            pName->toString(sBuf);
            pInterpreter->setVariable(pObject, pLocalContext->pCurWith, &sBuf, pValue, true, false, true);
            if ((sBuf == *StringPool::GetString(SC___proto__)) && (pObject->isObject() || pObject->isCIH()))
            {
                pObject->SetHasClass(1);
            }
        }
    }
    else if (pObject->isExtern())
    {
        TO_STRING(pValue, psBuf);
        gAptFuncs.pfnSetExternVariable(pName->c_string()->GetInternalString()->c_str(), psBuf->c_str());
    }
    pInterpreter->stackPop(3);
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// a + 1; AS2 (SWF 7): undefined stays undefined.
// 0x83A05E80
void AptActionInterpreter::_FunctionAptActionIncrement(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pNumber = pInterpreter->stackAt(0);
    AptValue *pNew = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pNumber->isUndefined())
        {
            pNew = gpUndefinedValue;
        }
    }
    if (pNew == NULL)
    {
        if (pNumber->isInteger())
        {
            pNew = AptInteger::Create(pNumber->toInteger() + 1);
        }
        else
        {
            pNew = AptFloat::Create(pNumber->toFloat() + 1.f);
        }
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pNew);
}

/// a - 1; AS2 (SWF 7): undefined stays undefined.
// 0x83A05F28
void AptActionInterpreter::_FunctionAptActionDecrement(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pNumber = pInterpreter->stackAt(0);
    AptValue *pNew = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pNumber->isUndefined())
        {
            pNew = gpUndefinedValue;
        }
    }
    if (pNew == NULL)
    {
        if (pNumber->isInteger())
        {
            pNew = AptInteger::Create(pNumber->toInteger() - 1);
        }
        else
        {
            pNew = AptFloat::Create(pNumber->toFloat() - 1.f);
        }
    }
    pInterpreter->stackPop();
    pInterpreter->stackPush(pNew);
}

/**
  \brief The prototype an object inherits from (its __proto__).
  \param pObject  The object.
  \return         The prototype, or NULL.
*/
// 0x839EBF50
static AptValue *GetNextProto(AptValue *pObject)
{
    AptNativeHash *pNativeHash = pObject->GetNativeHashVirtual();
    if (pNativeHash)
    {
        AptValue *pProto = pNativeHash->Get__Proto__();
        return pProto;
    }
    return NULL;
}

/**
  \brief Whether an object's own class (a prototype itself, or the __proto__ of a clip or
         object) implements a method; superclasses are not looked at.
  \param pObject     The object.
  \param psFunction  The method's name.
  \return            true when the class has the method.
*/
// 0x839FE160
static bool HasMethodImplementation(AptValue *pObject, const EAStringC *psFunction)
{
    AptValue *pProto = NULL;
    AptValue *pMember = NULL;
    if (pObject->isPrototype())
    {
        pProto = pObject;
    }
    else if (pObject->isCIH() || pObject->isObject())
    {
        pProto = GetNextProto(pObject);
    }
    if (pProto)
    {
        AptNativeHash *pNativeHash = pProto->GetNativeHashVirtual();
        if (pNativeHash)
        {
            pMember = pNativeHash->Lookup(psFunction);
        }
    }
    return (pMember != NULL);
}

/**
  \brief The superclass (prototype) of an object that implements a method, searching up from
         the object's superclass.
  \param pObject     The object.
  \param psFunction  The method's name.
  \return            The prototype that implements it, or NULL.
*/
// 0x839FE218
static AptValue *FindSuperImplementor(AptValue *pObject, const EAStringC *psFunction)
{
    AptValue *pProto = GetNextProto(pObject);
    while (pProto)
    {
        if (HasMethodImplementation(pProto, psFunction))
        {
            return pProto;
        }
        pProto = GetNextProto(pProto);
    }
    return NULL;
}

/**
  \brief object.method(params...): calls a method of an object. An undefined method name is a
         super constructor call (super(...)); apply and call on a function value call it with
         the "this" (and, for apply, the array of arguments) on the stack; an object with a
         class is pushed on the with stack while its method runs, and a method its own class
         lacks runs with the super of the superclass that implements it.
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x83A35A80
void AptActionInterpreter::_FunctionAptActionCallMethod(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pFunction = pInterpreter->stackAt(0);
    AptValue *pObject = pInterpreter->stackAt(1);
    AptValue *pParams = pInterpreter->stackAt(2);
    int nParams = pParams->toInteger();
    EAStringC *sFunction = NULL;
    bool bPushed = false;
    AptValue *pFunctionValue = NULL;
    AptValue *pOverrideThis = NULL;
    AptValue *pOverrideSuper = NULL;
    EAStringC sBuf;

    if (pFunction == gpUndefinedValue)
    {
        // super(...): the super constructor runs on the object being created
        sFunction = (EAStringC *)StringPool::GetString(SC_super);
        if (pObject->isPrototype())
        {
            pFunctionValue = pObject->c_prototype()->GetSuperConstructor();
            bool bStackEmpty;
            bStackEmpty = (pInterpreter->createdObjectsStack.size() == 0);
#line 6858
            APT_ASSERT(!bStackEmpty);
            if (!bStackEmpty)
            {
                pOverrideThis = pInterpreter->createdObjectsStack.top();
                if (!pOverrideThis->isObject())
                {
                    pOverrideThis = NULL;
                }
            }
        }
        else
        {
            pFunctionValue = pObject;
        }
    }

    if (!pObject->isUndefined())
    {
        AptValue *pObjectSave = pObject;
        AptValue *pParamSave = pParams;
        pInterpreter->thisStack.push(pLocalContext->pCurrentContext);
        if (pFunctionValue == NULL || pFunctionValue == gpUndefinedValue)
        {
            if (pFunction->isString())
            {
                sFunction = pFunction->c_string()->GetInternalString();
                if (pObject->getVtblIndex() == AptVFT_Extension)
                {
                    AptNativeHash *pNativeHash = pObject->GetNativeHashVirtual();
#line 6896
                    APT_ASSERT(pNativeHash != NULL);
                    pFunctionValue = pNativeHash->Lookup(sFunction);
                }
                else
                {
                    pFunctionValue = pInterpreter->getVariable(pObject, NULL, sFunction, 1, 1, 0);
                }
            }
            else
            {
                pFunction->toString(sBuf);
                pFunctionValue = pInterpreter->getVariable(pObject, NULL, &sBuf);
                sFunction = &sBuf;
            }
        }
        pFunction = NULL;               // the pop may delete it
        pInterpreter->stackPop();
        pInterpreter->stackPopNoDec();  // pObject (pObjectSave) is released at the end
        pInterpreter->stackPopNoDec();  // pParams (pParamSave) is released at the end

        if (!pFunctionValue || pFunctionValue->isUndefined())
        {
            if ((sFunction->EqualNoCase("apply")) || (sFunction->EqualNoCase("call")))
            {
                // function.apply(this, array) / function.call(this, params...)
                pFunctionValue = pObject;
                if (pParams->isInteger() || pParams->isFloat())
                {
                    if (nParams > 0)
                    {
                        AptValue *pThisObj = pInterpreter->stackAt(0);
                        if (!pThisObj || pThisObj->isUndefined())
                        {
                            pObject = gpUndefinedValue;     // a null "this"
                        }
                        else
                        {
                            pObject = pThisObj;
                        }
                        pInterpreter->stackPop();
                        nParams--;
                    }
                    else
                    {
                        pObject = gpUndefinedValue;
                    }
                }
                else
                {
                    pObject = pParams;
                    AptValue *pActualParams = pInterpreter->stackAt(0);
                    nParams = pActualParams->toInteger();
                    if (nParams > 1)
                    {
                        AptValue *pThisObj = pInterpreter->stackAt(1);
                        if (pThisObj && !pThisObj->isUndefined())
                        {
                            pObject = pThisObj;
                        }
                        pInterpreter->stackPop();
                        nParams--;
                    }
                    pInterpreter->stackPop();
                }

                if (sFunction->EqualNoCase("apply"))
                {
                    // the arguments come in an array: push its elements
                    AptValue *pValue1 = pInterpreter->stackAt(0);
                    if (pValue1->isArray())
                    {
                        pInterpreter->stackPop();
                        AptArray *pArrayObj = pValue1->c_array();
                        int nLength = pArrayObj->length();
                        nParams = (nParams - 1) + nLength;
                        for (int i = nLength - 1; i >= 0; i--)
                        {
                            pInterpreter->stackPush(pArrayObj->GetAt(i));
                        }
                    }
                }
            }
        }

        if (pObject->GetHasClass())
        {
            // run the method with the object on the with stack (unless it is already in scope)
            bool bIsGood = true;
            AptValue *pTmpPushValue = pObject;
            if (pInterpreter->withStack.size() == 0)
            {
                if (pTmpPushValue == pLocalContext->pSuper)
                {
                    pTmpPushValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, NULL, StringPool::GetString(SC_this));
                }
            }
            else if (pInterpreter->withStack.size() != 0)
            {
                AptValue *pWithStkTop = pInterpreter->withStack.top();
                if (pTmpPushValue->isCIH() && pTmpPushValue->c_cih(false)->GetDisplayListParent() == pWithStkTop)
                {
                }
                else if (pTmpPushValue != pWithStkTop)
                {
                    // a class of the with object's chain is not pushed again
                    AptNativeHash *pNativeHash = pWithStkTop->GetNativeHashVirtual();
                    while (pNativeHash)
                    {
                        AptValue *pValue = pNativeHash->Get__Proto__();
                        if (pValue && pValue == pTmpPushValue)
                        {
                            bIsGood = false;
                            break;
                        }
                        pNativeHash = pValue ? pValue->GetNativeHashVirtual() : 0;
                    }
                }
            }
            if (bIsGood == true)
            {
                bPushed = true;
                if (pTmpPushValue->isObject())
                {
                    pTmpPushValue->c_object()->setInMainInst(1);
                }
                pInterpreter->withStack.push(pTmpPushValue);
            }
        }

        if (!(*sFunction == *StringPool::GetString(SC_super)))
        {
            // a method the object's class inherits: super is the superclass of its implementor
            bool bHasMethod = HasMethodImplementation(pObject, sFunction);
            if (!bHasMethod)
            {
                AptValue *pProto = FindSuperImplementor(pObject, sFunction);
                if (pProto)
                {
                    pOverrideSuper = GetNextProto(pProto);
                }
            }
        }

        bool bStayAlive = false;
        if (pObject->getRefCount() == 1)
        {
            // keep the object alive while its method runs
            pObject->AddRef();
            bStayAlive = true;
        }

        pInterpreter->debugCallStack.Push(new DebugCallStackInfoT(sFunction->c_str(), pObject, AptActionType_CallMethod));
        if (pObject->isMCInParentChain())
        {
            if (pObject == gpGlobalMovieclipPrototype)
            {
                pObject = pInterpreter->thisStack.at(1);
            }
            if (pObject == pLocalContext->pSuper && pFunctionValue->isScriptFunction())
            {
                // super.method(): the method runs in the current clip
                AptScriptFunctionBase *pFuncBase = pFunctionValue->c_scriptfunction();
                AptCIH *pOldCIH = pFuncBase->mpCIH;
                pFuncBase->mpCIH = pLocalContext->pCurrentContext;
                pInterpreter->callFunction(pObject, pFunctionValue, nParams, NULL, pOverrideSuper);
                pFuncBase->mpCIH = pOldCIH;
            }
            else
            {
                pInterpreter->callFunction(pObject, pFunctionValue, nParams, NULL, pOverrideSuper);
            }
        }
        else
        {
            pInterpreter->callFunction(pObject, pFunctionValue, nParams, pOverrideThis, pOverrideSuper);
        }

        if (bPushed == true)
        {
            AptValue *pTmpTopVal = pInterpreter->withStack.top();
            if (pTmpTopVal->isObject())
            {
                pTmpTopVal->c_object()->setInMainInst(0);
            }
            pInterpreter->withStack.pop();
        }
        if (bStayAlive)
        {
            pObject->Release();
        }
        pInterpreter->debugCallStack.Pop();

        // pop and shift return a value the array no longer holds
        if (pInterpreter->stack.Top() != gpUndefinedValue && pObject->isArray() && (sFunction->EqualNoCase("pop") || sFunction->EqualNoCase("shift")))
        {
            pInterpreter->stack.Top()->Release();
        }
        pInterpreter->thisStack.pop();
        pObjectSave->Release();
        pParamSave->Release();
    }
    else
    {
        pInterpreter->stackPop(nParams + 3);
        pInterpreter->stackPushNoInc(gpUndefinedValue);
    }
}

/// new object.method(params...): creates an object with a method of an object as constructor.
// 0x83A36408
void AptActionInterpreter::_FunctionAptActionNewMethod(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pMethodName = pInterpreter->stackAt(0);
    AptValue *pScriptObjectName = pInterpreter->stackAt(1);
    AptValue *pParams = pInterpreter->stackAt(2);
    int nParams;
    TO_STRING(pMethodName, psObject);
    nParams = pParams->toInteger();
    pInterpreter->stackPop();           // the method name
    pInterpreter->stackPopNoDec();      // the object: _createObject still uses it
    pInterpreter->stackPop();           // the parameter count

    AptValue *pObject = pInterpreter->_createObject(pScriptObjectName, pLocalContext->pCurWith, psObject, nParams, true);
    pScriptObjectName->Release();
    if (pObject)
    {
        pInterpreter->stackPush(pObject);
        pObject->Release();     // the extra reference of _createObject
    }
    else
    {
        pInterpreter->stackPush(gpUndefinedValue);
    }
}

/// for..in over the current scope (Flash 6 form): see _doEnumerate.
// 0x83A36548
void AptActionInterpreter::_FunctionAptActionEnumerate2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->_doEnumerate(pLocalContext->pCurrentContext, pLocalContext->pCurWith);
}

/// b & a on integers; AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A05FD0
void AptActionInterpreter::_FunctionAptActionBitAnd(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        int nA = pA->toInteger();
        int nB = pB->toInteger();
        pResult = AptInteger::Create(nA & nB);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

/// b | a on integers; AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A06078
void AptActionInterpreter::_FunctionAptActionBitOr(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        int nA = pA->toInteger();
        int nB = pB->toInteger();
        pResult = AptInteger::Create(nA | nB);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

/// b ^ a on integers; AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A06120
void AptActionInterpreter::_FunctionAptActionBitXor(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        int nA = pA->toInteger();
        int nB = pB->toInteger();
        pResult = AptInteger::Create(nA ^ nB);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

/// value << count; AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A061C8
void AptActionInterpreter::_FunctionAptActionBitLShift(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pShiftCount = pInterpreter->stackAt(0);
    AptValue *pValue = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pValue->isUndefined() || pShiftCount->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        int nShiftCount = pShiftCount->toInteger();
        int nValue = pValue->toInteger();
        pResult = AptInteger::Create(nValue << nShiftCount);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

/// value >> count (arithmetic); AS2 (SWF 7): undefined if an operand is undefined.
// 0x83A06270
void AptActionInterpreter::_FunctionAptActionBitRShift(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pShiftCount = pInterpreter->stackAt(0);
    AptValue *pValue = pInterpreter->stackAt(1);
    AptValue *pResult = NULL;

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pValue->isUndefined() || pShiftCount->isUndefined())
        {
            pResult = gpUndefinedValue;
        }
    }
    if (pResult == NULL)
    {
        int nShiftCount = pShiftCount->toInteger();
        int nValue = pValue->toInteger();
        pResult = AptInteger::Create(nValue >> nShiftCount);
    }
    pInterpreter->stackPopAndPush(2, pResult);
}

/// value >>> count: not implemented.
// 0x839EBEF0
void AptActionInterpreter::_FunctionAptActionBitURShift(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 7591
    APT_ASSERT(false);
}

/**
  \brief a === b: levels count as undefined; (AS2) undefined equals only undefined; values of
         the same type (or two numbers) compare by value: strings without case (as the binary
         does), numbers within 0.001; other values by identity.
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x839F76A8
void AptActionInterpreter::_FunctionAptActionStrictEquals(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    int nResult = 0;

    if (pA->isCIH() && pA->c_cih(false)->IsLevelInst())
    {
        pA = gpUndefinedValue;
    }
    if (pB->isCIH() && pB->c_cih(false)->IsLevelInst())
    {
        pB = gpUndefinedValue;
    }

    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined())
        {
            nResult++;
        }
        if (pB->isUndefined())
        {
            nResult++;
        }
        if (nResult > 0)
        {
            pInterpreter->stackPopAndPush(2, AptBoolean::Create(nResult == 2));
            return;
        }
    }

    if (((pA->isInteger() || pA->isFloat()) && (pB->isInteger() || pB->isFloat())) || pA->getVtblIndex() == pB->getVtblIndex())
    {
        switch (pA->getVtblIndex())
        {
            case AptVFT_StringValue:
            case AptVFT_StringObject:
            {
                // binary: case-insensitive, not Equal as in Apt 3.02.02
                if (pB->c_string()->GetInternalString()->EqualNoCase(*pA->c_string()->GetInternalString()))
                {
                    nResult = 1;
                }
                break;
            }
            case AptVFT_Float:
            {
                float fA = pA->toFloat();
                if (pB->isInteger())
                {
                    int nB = pB->toInteger();
                    nResult = fabsf(fA - nB) < 0.001f;
                }
                else
                {
                    float fB = pB->toFloat();
                    nResult = fabsf(fA - fB) < 0.001f;
                }
                break;
            }
            case AptVFT_Boolean:
            case AptVFT_Integer:
            {
                int nA = pA->toInteger();
                if (pB->isInteger())
                {
                    int nB = pB->toInteger();
                    nResult = (nA == nB);
                }
                else
                {
                    float fB = pB->toFloat();
                    nResult = fabsf(nA - fB) < 0.001f;
                }
                break;
            }
            default:
            {
                nResult = (pA == pB);
                break;
            }
        }
    }
    pInterpreter->stackPopAndPush(2, AptBoolean::Create(nResult != 0));
}

/// b > a: strings by strcmp, numbers by value; (AS2) undefined with undefined operands.
// 0x839F7A58
void AptActionInterpreter::_FunctionAptActionGreater(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    if (AptGetSwfVersion() == APT_AS2_SWF_VERSION)
    {
        if (pA->isUndefined() || pB->isUndefined())
        {
            pInterpreter->stackPop(2);
            pInterpreter->stackPush(gpUndefinedValue);
            return;
        }
    }
    int nResult = 0;
    if (pA->isString() && pB->isString())
    {
        nResult = strcmp(pA->c_string()->GetInternalString()->c_str(), pB->c_string()->GetInternalString()->c_str()) < 0;
    }
    else if (pA->isFloat() || pB->isFloat())
    {
        nResult = (pB->toFloat() > pA->toFloat());
    }
    else
    {
        nResult = (pB->toInteger() > pA->toInteger());
    }
    pInterpreter->stackPopAndPush(2, AptBoolean::Create(nResult != 0));
}

/// gotoAndStop(frame): jumps the target (tellTarget) or current clip to the operand's frame.
// 0x83A3F5C8
void AptActionInterpreter::_FunctionAptActionGotoFrame(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptCIH *pCIH = NULL;
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_GotoFrame *pData = (AptAction_GotoFrame *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_GotoFrame);
    if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH())
    {
        pCIH = pLocalContext->pCurWith->c_cih(false);
    }
    else if (pLocalContext->pCurrentContext->isCIH())
    {
        pCIH = pLocalContext->pCurrentContext->c_cih(false);
    }
    if (pCIH && !pCIH->isNone())
    {
        pCIH->jumpToFrame(pData->nFrame);
        pCIH->SetIsPlaying(false);
    }
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// getURL(url, window) with constant operands: an fscommand goes to the game; a .swf (or an
/// empty URL, unloading) is loaded into the window's target; other URLs are not loaded.
// 0x83A3AD58
void AptActionInterpreter::_FunctionAptActionGetUrl(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_GetUrl *pData = (AptAction_GetUrl *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_GetUrl);
    if (pInterpreter->isFSCommand(pData->szUrl))
    {
        pInterpreter->doFSCommand(pData->szUrl, pData->szWin);
    }
    else
    {
        EAStringC sBaseName(pData->szUrl);
        if (sBaseName.EndWithRemoveIgnoreCase(".swf") || sBaseName.IsEmpty())
        {
            GetTargetSim()->GetLinker()->Load(sBaseName, EAStringC(pData->szWin));
        }
        else
        {
            AptDebuggerPrint(kAptDebugMsgDebugLvl, "not loading non-swf file: '%s'\n", pData->szUrl);
        }
    }
}

/// Stores the top value (not popped) in a register of the running function.
// 0x839F7C00
void AptActionInterpreter::_FunctionAptActionStoreRegister(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_StoreRegister *pData = (AptAction_StoreRegister *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_StoreRegister);
    AptScriptFunctionBase::SetRegisterValue(pData->nRegister, pInterpreter->stackAt(0));
}

/// constants: sets the constant pool the dictionary pushes index.
// 0x839EBF18
void AptActionInterpreter::_FunctionAptActionDefineDictionary(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_Push *pData = (AptAction_Push *)pLocalContext->pInstruction;    // the same layout as Push
    pLocalContext->pInstruction += sizeof(AptAction_Push);
    pInterpreter->constantPool = pData->items;
}

/// ifFrameLoaded: every frame is loaded, nothing to do.
// 0x839EBF48
void AptActionInterpreter::_FunctionAptActionWaitForFrame(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
}

/// tellTarget(path) with a constant path: an empty path ends it; a path starting with '/' or
/// '.' walks up one parent per "..", others name a clip.
// 0x83A3AE78
void AptActionInterpreter::_FunctionAptActionSetTarget(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_SetTarget *pData = (AptAction_SetTarget *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_SetTarget);
    if (pData->szTarget[0] == 0)
    {
        if (pLocalContext->pCurWith)
        {
            pLocalContext->pCurWith->Release();
        }
        pLocalContext->pCurWith = NULL;
    }
    else
    {
#line 8011
        APT_ASSERT(!pLocalContext->pCurWith);
        EAStringC strTarget(pData->szTarget);
        AptValue *pTarget;
        if ((pData->szTarget[0] == '/') || (pData->szTarget[0] == '.'))
        {
            const char *p = pData->szTarget;
            AptCIH *t = pLocalContext->pCurrentContext;
            while (p[0] == '.' && p[1] == '.' &&
                   t->GetDisplayListParent() != NULL)
            {
                t = t->GetDisplayListParent();      // up one level for each ".."
                p += 2;
            }
            pTarget = t;
        }
        else
        {
            strTarget.TrimRight("/");           // names can have a trailing '/'
            pTarget = getObject(pLocalContext->pCurrentContext, NULL, &strTarget);
        }
#line 8034
        APT_ASSERT(pTarget);
        pLocalContext->pRemoveWithAt = NULL;
        pLocalContext->pCurWith = pTarget;
        pLocalContext->pCurWith->AddRef();
    }
}

/// gotoAndStop(label): jumps the target (tellTarget) or current clip to the labelled frame.
// 0x83A3F6D8
void AptActionInterpreter::_FunctionAptActionGotoLabel(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_GotoLabel *pData = (AptAction_GotoLabel *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_GotoLabel);
    EAStringC pLabelName = pData->szLabel;
    AptCIH *pTarget;
    if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH())
    {
        pTarget = pLocalContext->pCurWith->c_cih(false);
    }
    else
    {
        pTarget = pLocalContext->pCurrentContext;
    }
    int nFrame = pTarget->GetSpriteInstBase()->GetCharacterConst()->sprite.movie.labelToFrame(&pLabelName);
    if (nFrame >= 0)
    {
        pTarget->jumpToFrame(nFrame);
        pTarget->SetIsPlaying(false);
    }
}

/// with (object): the popped object becomes the scope until the operand's end of the block
/// (an undefined object skips the block).
// 0x83A3AFF0
void AptActionInterpreter::_FunctionAptActionWith(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_With *pData = (AptAction_With *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_With);
    AptValue *pWithValue = pInterpreter->stackAt(0);
    if (pWithValue->isUndefined())
    {
        pLocalContext->pCurWith = NULL;
        pLocalContext->pInstruction = pData->pEnd;
    }
    else
    {
        AptValue *pWith;
        valueToObject(pLocalContext->pCurrentContext, NULL, pWithValue, &pWith);
#line 8121
        APT_ASSERT(pWith);
        APT_ASSERT(!pLocalContext->pCurWith);
        pLocalContext->pRemoveWithAt = pData->pEnd;
        pLocalContext->pCurWith = pWith;
        pLocalContext->pCurWith->AddRef();
    }
    pInterpreter->stackPop();
}

/// Pushes the operand's values (lookups and registers are pushed indirectly).
// 0x839F7C50
void AptActionInterpreter::_FunctionAptActionPush(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_Push *pData = (AptAction_Push *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_Push);
    for (int i = 0; i < pData->items.nItems; i++)
    {
        pInterpreter->stackPushIndirect(pData->items.apItems[i]);
    }
}

/**
  \brief getURL(url, target) / loadMovie / loadVariables with values on the stack: an fscommand
         goes to the game; a .swf (or an empty URL, unloading) is loaded into the target clip;
         any other URL loads variables into the target.
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x83A3B118
void AptActionInterpreter::_FunctionAptActionGetUrl2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pA = pInterpreter->stackAt(0);
    AptValue *pB = pInterpreter->stackAt(1);
    EAStringC sAString;
    EAStringC sBString;
    pB->toString(sBString);
    if (pInterpreter->isFSCommand(sBString.c_str()))
    {
        pA->toString(sAString);
        pInterpreter->doFSCommand(sBString.c_str(), sAString.c_str());
    }
    else
    {
        int nLength = sBString.Size();
        EAStringC sBuf = sBString;
        AptValue *pContext = NULL;
        if (nLength == 0 || sBuf.EndWithRemoveIgnoreCase(".swf"))
        {
            // load a movie into the target (a clip's name or path)
            pA->toString(sAString);
            AptValue *pVal = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &sAString);
            if (pVal->isCIH())
            {
                getName(pVal->c_cih(false), sAString);
            }
            pInterpreter->stackPop(2);
            GetTargetSim()->GetLinker()->Load(sBuf, sAString);
            return;
        }
        else
        {
            if (pA->isString())
            {
                pContext = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pA->c_string()->GetInternalString(), true);
            }
            else
            {
                pContext = pA;
            }
            pInterpreter->loadVariables(pContext, pLocalContext->pCurWith, &sBString);
        }
    }
    pInterpreter->stackPop(2);
}

/// function name(params) {...}: makes the script function (its byte code follows the operand,
/// and it keeps the current constant pool), sets it as a variable or pushes it (anonymous).
// 0x83A36558
void AptActionInterpreter::_FunctionAptActionDefineFunction(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_DefineFunction *pData = (AptAction_DefineFunction *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_DefineFunction);
    pLocalContext->pInstruction += pData->nCodeSize;
    pData->constantPool = pInterpreter->constantPool;
    EAStringC strName(pData->szName);

    AptScriptFunction1 *pFuncDef;
    AptCIH *pCIH = pLocalContext->pCurrentContext;
    pFuncDef = new AptScriptFunction1(pInterpreter->mpCurrentFunction, pData, pCIH);
    if (pData->szName[0] == '\0')
    {
        pInterpreter->stackPush(pFuncDef);
    }
    else
    {
        // binary: the name is assigned a second time
        strName = pData->szName;
        pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &strName, pFuncDef, true);
    }
}

/// function name(params) {...} in the DefineFunction2 form (registers for the parameters).
// 0x83A36690
void AptActionInterpreter::_FunctionAptActionDefineFunction2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_DefineFunction2 *pData = (AptAction_DefineFunction2 *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_DefineFunction2);
    pLocalContext->pInstruction += pData->nCodeSize;
    pData->constantPool = pInterpreter->constantPool;

    AptCIH *pCIH = pLocalContext->pCurrentContext;
    AptScriptFunction2 *pFuncDef = new AptScriptFunction2(pInterpreter->mpCurrentFunction, pData, pCIH);
    if (pData->szName[0] == '\0')
    {
        pInterpreter->stackPush(pFuncDef);
    }
    else
    {
        EAStringC strName(pData->szName);
        pInterpreter->setVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &strName, pFuncDef, true);
    }
}

/// Jumps if the popped condition is true; an emptied stack releases the queued values.
// 0x839F7CB8
void AptActionInterpreter::_FunctionAptActionBranchIfTrue(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_BranchAddress *pData = (AptAction_BranchAddress *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_BranchAddress);
    AptValue *pCondition = pInterpreter->stackAt(0);
    if (pCondition->toBool() == true)
    {
        pLocalContext->pInstruction += pData->nTargetDelta;
    }
    pInterpreter->stackPop();
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// call(frame): runs the actions of a frame (a label, or a frame number) of the current clip.
// 0x83A36798
void AptActionInterpreter::_FunctionAptActionCallFrame(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pFrame = pInterpreter->stackAt(0);
    int nFrame = -1;
    if (pFrame->isString())
    {
        AptValue *pLabelContext;
        EAStringC sName;
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pFrame->c_string()->GetInternalString(), &pLabelContext, sName);
        nFrame = pLabelContext->c_cih(false)->GetCharacterInst()->GetCharacterConst()->sprite.movie.labelToFrame(&sName);
    }
    else if (pFrame->isInteger())
    {
        nFrame = pFrame->toInteger();       // binary: no 1-based to 0-based adjustment
    }
    else
    {
#line 8441
        APT_ASSERT(NOT_REACHED);
    }
    pInterpreter->stackPop();
    if (nFrame != -1)
    {
        pLocalContext->pCurrentContext->GetCharacterInst()->GetCharacterConst()->sprite.movie.runFrameActions(pLocalContext->pCurrentContext, nFrame);
    }
}

/// gotoAndPlay / gotoAndStop(frame) with the frame (a label or number) on the stack, on the
/// target (tellTarget) or current clip; the operand says whether to play.
// 0x83A3F808
void AptActionInterpreter::_FunctionAptActionGotoFrame2(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_GotoFrame2 *pData = (AptAction_GotoFrame2 *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_GotoFrame2);
    AptValue *pFrame = pInterpreter->stackAt(0);
    AptCIH *pCIH = NULL;
    if (pLocalContext->pCurWith && pLocalContext->pCurWith->isCIH())
    {
        pCIH = pLocalContext->pCurWith->c_cih(false);
    }
    else if (pLocalContext->pCurrentContext->isCIH())
    {
        pCIH = pLocalContext->pCurrentContext->c_cih(false);
    }

    int nFrame = -1;
    if (pFrame->isString())
    {
        AptValue *pLabelContext;
        EAStringC sName;
        getContext(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pFrame->c_string()->GetInternalString(), &pLabelContext, sName);
        if (pLabelContext->isCIH() && pLabelContext->c_cih(false)->IsSpriteInstBase())
        {
            nFrame = pLabelContext->c_cih(false)->GetSpriteInstBase()->GetCharacterConst()->sprite.movie.labelToFrame(&sName);
        }
    }
    else if (pFrame->isInteger())
    {
        nFrame = pFrame->toInteger();       // binary: no 1-based to 0-based adjustment
    }
    if (nFrame != -1)
    {
        // binary: no check that there is a clip
        pCIH->jumpToFrame(nFrame);
        pCIH->SetIsPlaying(pData->bPlay != 0);
    }
    pInterpreter->stackPop();
}

/// Jumps; an empty stack releases the queued values.
// 0x839F7D78
void AptActionInterpreter::_FunctionAptActionBranchAlways(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_BranchAddress *pData = (AptAction_BranchAddress *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_BranchAddress);
    pLocalContext->pInstruction += pData->nTargetDelta;
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// Pushes the string "this".
// 0x83A1B1C8
void AptActionInterpreter::_FunctionAptActionPushThis(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptString *pString = AptString::Create();
    *pString->GetInternalString() = *StringPool::GetString(SC_this);
    pInterpreter->stackPush(pString);
}

/// Pushes the string "_global".
// 0x83A1B220
void AptActionInterpreter::_FunctionAptActionPushGlobal(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptString *pString = AptString::Create();
    *pString->GetInternalString() = *StringPool::GetString(SC__global);
    pInterpreter->stackPush(pString);
}

/// Pushes 0.
// 0x83A06318
void AptActionInterpreter::_FunctionAptActionPush0(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(AptInteger::Create(0));
}

/// Pushes 1.
// 0x83A06358
void AptActionInterpreter::_FunctionAptActionPush1(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(AptInteger::Create(1));
}

/// Pushes true.
// 0x839F7E18
void AptActionInterpreter::_FunctionAptActionPushTrue(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(AptBoolean::Create(true));
}

/// Pushes false.
// 0x839F7E58
void AptActionInterpreter::_FunctionAptActionPushFalse(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(AptBoolean::Create(false));
}

/// Pushes null (the undefined value).
// 0x839F7E98
void AptActionInterpreter::_FunctionAptActionPushNULL(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(gpUndefinedValue);
}

/// Pushes undefined.
// 0x839F7EA8
void AptActionInterpreter::_FunctionAptActionPushUndefined(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(gpUndefinedValue);
}

/**
  \brief The start of a trace() call: pops the trace's arguments (an argument count, after the
         global object of a function call) and, when traces are skipped, jumps over the trace's
         byte code (the 32-bit distance that follows the opcode).
*/
// 0x839F7EB8
void AptActionInterpreter::_FunctionAptActionTraceStart(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    const unsigned int *pI = (const unsigned int *)pLocalContext->pInstruction;
    unsigned int jumpOffset = *pI;
    AptValue *pParams = pInterpreter->stackAt(0);
    pInterpreter->stackPop(1);
    if (pParams == gpGlobalGlobalObject)
    {
        pParams = pInterpreter->stackAt(0);
        pInterpreter->stackPop(1);
    }
    if (pParams->isInteger())
    {
        int nParams = pParams->c_integer()->GetInt();
        pInterpreter->stackPop(nParams);
    }
    if (pInterpreter->mbSkipTraceBytecodes)
    {
        pLocalContext->pInstruction += jumpOffset;  // one byte code beyond the trace
    }
    else
    {
        pLocalContext->pInstruction += 4;           // just the jump offset: on to the next byte code
    }
}

/// CallFunction whose result is not used: calls and pops the result.
// 0x83A368F8
void AptActionInterpreter::_FunctionAptActionCallFuncAndPop(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// CallFunction then SetVariable: the result goes into the variable named below the call.
// 0x83A36980
void AptActionInterpreter::_FunctionAptActionCallFuncSetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// CallMethod whose result is not used: calls and pops the result.
// 0x83A36A10
void AptActionInterpreter::_FunctionAptActionCallMethodPop(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// CallMethod then SetVariable: the result goes into the variable named below the call.
// 0x83A36A98
void AptActionInterpreter::_FunctionAptActionCallMethodSetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// Pushes the value of "this".
// 0x83A36B28
void AptActionInterpreter::_FunctionAptActionPushThisVariable(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, StringPool::GetString(SC_this), true);
    pInterpreter->stackPush(pValue);
}

/// Pushes the _global object.
// 0x839F8020
void AptActionInterpreter::_FunctionAptActionPushGlobalVariable(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    pInterpreter->stackPush(gpGlobalGlobalObject);
}

/// name = 0 (the variable's name is on the stack).
// 0x83A36B90
void AptActionInterpreter::_FunctionAptActionPushZeroSetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptInteger *pInteger = AptInteger::Create(0);
    pInterpreter->stackPush(pInteger);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
}

/// Pushes a new string with the operand's text.
// 0x83A1B278
void AptActionInterpreter::_FunctionAptActionPushString(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_PushString *pData = (AptAction_PushString *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_PushString);
    AptString *pString = AptString::Create();
    *pString->GetInternalString() = pData->szStringToBePushed;
    pInterpreter->stackPush(pString);
}

/// Pushes the constant pool entry of the 8-bit index that follows.
// 0x839F8030
void AptActionInterpreter::_FunctionAptActionPushStringDictByte(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue *pValue = pInterpreter->constantPool.apItems[uDictionary];
    pInterpreter->stackPush(pValue);
}

/// Pushes the constant pool entry of the (unaligned) 16-bit index that follows.
// 0x839F8050
void AptActionInterpreter::_FunctionAptActionPushStringDictWord(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    const unsigned char *pI = pLocalContext->pInstruction;
    union
    {
        unsigned short uDictionary;
        struct
        {
            char c0;
            char c1;
        } S;
    } Var;

    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    pLocalContext->pInstruction = pI;
    AptValue *pValue = pInterpreter->constantPool.apItems[Var.uDictionary];
    pInterpreter->stackPush(pValue);
}

/// Pushes the value of the variable the operand names (PushString + GetVariable; the name goes
/// through gstrTempString).
// 0x83A36BE8
void AptActionInterpreter::_FunctionAptActionPushStringGetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_PushString *pData = (AptAction_PushString *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_PushString);
    gstrTempString = pData->szStringToBePushed;
    AptValue *pValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, &gstrTempString, true);
    pInterpreter->stackPush(pValue);
}

/// PushString + GetMember: the member of the object on the stack the operand names.
// 0x83A36C80
void AptActionInterpreter::_FunctionAptActionPushStringGetMember(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_PushString *pData = (AptAction_PushString *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_PushString);
    AptString *pString = AptString::Create();
    *pString->GetInternalString() = pData->szStringToBePushed;
    pInterpreter->stackPush(pString);
    _FunctionAptActionGetMember(pInterpreter, pLocalContext);
}

/// PushString + SetVariable: the variable the operand names gets the value on the stack.
// 0x83A36D08
void AptActionInterpreter::_FunctionAptActionPushStringSetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_PushString *pData = (AptAction_PushString *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_PushString);
    AptString *pString = AptString::Create();
    *pString->GetInternalString() = pData->szStringToBePushed;
    pInterpreter->stackPush(pString);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
}

/// PushString + SetMember: the member the operand names gets the value on the stack.
// 0x83A36D90
void AptActionInterpreter::_FunctionAptActionPushStringSetMember(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_PushString *pData = (AptAction_PushString *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_PushString);
    AptString *pString = AptString::Create();
    *pString->GetInternalString() = pData->szStringToBePushed;
    pInterpreter->stackPush(pString);
    _FunctionAptActionSetMember(pInterpreter, pLocalContext);
}

/// Pushes the value of the variable named by the constant pool string of the byte that follows.
// 0x83A36E18
void AptActionInterpreter::_FunctionAptActionStringDictByteGetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue *pString = pInterpreter->constantPool.apItems[uDictionary];
    AptValue *pValue = pInterpreter->getVariable(pLocalContext->pCurrentContext, pLocalContext->pCurWith, pString->c_string()->GetInternalString(), true);
    pInterpreter->stackPush(pValue);
}

/// GetMember with the constant pool entry of the byte that follows as the name.
// 0x83A36EA0
void AptActionInterpreter::_FunctionAptActionStringDictByteGetMember(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue *pValue = pInterpreter->constantPool.apItems[uDictionary];
    pInterpreter->stackPush(pValue);
    _FunctionAptActionGetMember(pInterpreter, pLocalContext);
}

/// CallFuncAndPop with the constant pool entry of the byte that follows as the function name.
// 0x83A36F00
void AptActionInterpreter::_FunctionAptActionDictCallFuncPop(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue *pValue = pInterpreter->constantPool.apItems[uDictionary];
    pInterpreter->stackPush(pValue);
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// CallFuncSetVar with the constant pool entry of the byte that follows as the function name.
// 0x83A36FB0
void AptActionInterpreter::_FunctionAptActionDictCallFuncSetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue *pValue = pInterpreter->constantPool.apItems[uDictionary];
    pInterpreter->stackPush(pValue);
    _FunctionAptActionCallFunction(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// CallMethodPop with the constant pool entry of the byte that follows as the method name.
// 0x83A37068
void AptActionInterpreter::_FunctionAptActionDictCallMethodPop(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue *pValue = pInterpreter->constantPool.apItems[uDictionary];
    pInterpreter->stackPush(pValue);
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    pInterpreter->stackPop();
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// CallMethodSetVar with the constant pool entry of the byte that follows as the method name.
// 0x83A37118
void AptActionInterpreter::_FunctionAptActionDictCallMethodSetVar(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    unsigned char uDictionary = *pLocalContext->pInstruction++;
    AptValue *pValue = pInterpreter->constantPool.apItems[uDictionary];
    pInterpreter->stackPush(pValue);
    _FunctionAptActionCallMethod(pInterpreter, pLocalContext);
    _FunctionAptActionSetVariable(pInterpreter, pLocalContext);
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/// Pushes the (unaligned) float that follows.
// 0x83A06398
void AptActionInterpreter::_FunctionAptActionPushFloat(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    const unsigned char *pI = pLocalContext->pInstruction;
    union
    {
        float fValue;
        struct
        {
            char c0;
            char c1;
            char c2;
            char c3;
        } S;
    } Var;

    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    Var.S.c2 = *pI++;
    Var.S.c3 = *pI++;
    pLocalContext->pInstruction = pI;
    pInterpreter->stackPush(AptFloat::Create(Var.fValue));
}

/// Pushes the signed byte that follows.
// 0x83A06410
void AptActionInterpreter::_FunctionAptActionPushByte(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    signed char c = *pLocalContext->pInstruction++;
    pInterpreter->stackPush(AptInteger::Create(c));
}

/// Pushes the (unaligned) signed 16-bit value that follows.
// 0x83A06460
void AptActionInterpreter::_FunctionAptActionPushWord(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    const unsigned char *pI = pLocalContext->pInstruction;
    union
    {
        short nValue;
        struct
        {
            unsigned char c0;
            unsigned char c1;
        } S;
    } Var;

    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    pLocalContext->pInstruction = pI;
    pInterpreter->stackPush(AptInteger::Create(Var.nValue));
}

/// Pushes the (unaligned) 32-bit value that follows.
// 0x83A064C0
void AptActionInterpreter::_FunctionAptActionPushDWord(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    const unsigned char *pI = pLocalContext->pInstruction;
    volatile union
    {
        int nValue;
        struct
        {
            unsigned char c0;
            unsigned char c1;
            unsigned char c2;
            unsigned char c3;
        } S;
    } Var;

    Var.S.c0 = *pI++;
    Var.S.c1 = *pI++;
    Var.S.c2 = *pI++;
    Var.S.c3 = *pI++;
    pLocalContext->pInstruction = pI;
    pInterpreter->stackPush(AptInteger::Create(Var.nValue));
}

/// Jumps if the popped condition is false; an emptied stack releases the queued values.
// 0x839F80A0
void AptActionInterpreter::_FunctionAptActionBranchIfFalse(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    _TONEXTALIGNED(pLocalContext->pInstruction);
    AptAction_BranchAddress *pData = (AptAction_BranchAddress *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_BranchAddress);
    AptValue *pCondition = pInterpreter->stackAt(0);
    if (pCondition->toBool() == false)
    {
        pLocalContext->pInstruction += pData->nTargetDelta;
    }
    pInterpreter->stackPop();
    if ((gpValuesToRelease->GetNumValues() != 0) && (pInterpreter->stack.GetSize() == 0))
    {
        gpValuesToRelease->ReleaseValues();
    }
}

/**
  \brief class Sub extends Super: links the subclass's prototype (created if missing, as the
         superclass's) to the superclass prototype and marks both as classes.
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x83A1B2F0
void AptActionInterpreter::_FunctionAptActionExtends(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 9784
    APT_ASSERT(pInterpreter->stack.GetSize() >= 2);
    AptValue *pSuperClass = pInterpreter->stackAt(0);
    AptValue *pSubClass = pInterpreter->stackAt(1);     // the class that extends the super class

    if (pSuperClass->ContainsNativeHashVirtual() && pSubClass->isScriptFunction())
    {
        AptNativeHash *pSuperHash = pSuperClass->GetNativeHashVirtual();
        AptNativeHash *pSubHash = pSubClass->GetNativeHashVirtual();
        AptValue *pSuperPrototype = pSuperHash->GetPrototype();
        AptValue *pSubPrototype = pSubHash->GetPrototype();
        if (!pSuperPrototype)
        {
            pSuperPrototype = new AptPrototype();
            pSuperHash->SetPrototype(pSuperPrototype);
        }
        if (!pSubPrototype)
        {
            pSubPrototype = new AptPrototype();
            pSubHash->SetPrototype(pSubPrototype);
        }
#line 9807
        APT_ASSERT(pSubPrototype->isPrototype() && "Object Extending has invalid prototype object!");
        pSubPrototype->c_prototype()->SetSuperConstructor(pSuperClass);
        pSuperClass->SetHasClass(1);
        pSubClass->SetHasClass(1);
        // Sub.prototype.__proto__ = Super.prototype
        pSubPrototype->GetNativeHashVirtual()->Set__Proto__(pSuperPrototype);
    }
    else
    {
        AptDebuggerPrint(kAptDebugMsgWarningLvl, "--AptWarning-- Actionscript is attempting to use invalid objects in Extends Opcode.");
    }
    pInterpreter->stackPop(2);
}

/**
  \brief instanceof: whether an object's prototype chain (or, for an object, its class or the
         interfaces it implements) has the interface's prototype; values without members are
         of a type when the types match (but functions and objects).
  \param pObject     The object.
  \param pInterface  The class or interface (a function).
  \return            true when the object is of that type.
*/
// 0x83A0CBE0
bool AptActionInterpreter::isObjectOfType(AptValue *pObject, AptValue *pInterface)
{
    bool bIsOfType = false;
    if (pObject->ContainsNativeHashVirtual() && pInterface->ContainsNativeHashVirtual())
    {
        AptValue *pFuncPrototype = pInterface->GetNativeHashVirtual()->GetPrototype();
#line 9855
        APT_ASSERT(pFuncPrototype->isPrototype());
        if (pObject->isCIH())
        {
            AptValue *pProto = pObject->GetNativeHashVirtual()->Get__Proto__();
            while (pProto)
            {
                if (pProto == pFuncPrototype)
                {
                    bIsOfType = true;
                }
                pProto = pProto->GetNativeHashVirtual()->Get__Proto__();
            }
        }
        else
        {
            if (pObject->isObject())
            {
                if (((AptObject *)pObject)->DoesImplementObject(pFuncPrototype))
                {
                    bIsOfType = true;
                }
            }
            else
            {
                AptValue *pProto = pObject->GetNativeHashVirtual()->Get__Proto__();
                while (pProto)
                {
                    if (pProto == pFuncPrototype)
                    {
                        bIsOfType = true;
                        return bIsOfType;
                    }
                    if (pProto->ContainsNativeHashVirtual())
                    {
                        pProto = pProto->GetNativeHashVirtual()->Get__Proto__();
                    }
                    else
                    {
                        break;
                    }
                }
                bIsOfType = false;
            }
        }
    }
    else if (!pObject->isScriptFunction() && !pObject->isObject() &&
             pObject->getVtblIndex() == pInterface->getVtblIndex())
    {
        bIsOfType = true;
    }
    return bIsOfType;
}

/// object instanceof class (isObjectOfType).
// 0x83A0CDF8
void AptActionInterpreter::_FunctionAptActionInstanceOf(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pObject;
    AptValue *pInterface;
    bool retVal;
#line 9954
    APT_ASSERT(pInterpreter->stack.GetSize() >= 2);
    if (pInterpreter->stack.GetSize() < 2)
    {
#line 9958
        APT_ASSERT(false && "[APT] Actionscript InstanceOf Op did not find enough parameters. Check Script code.");
        pInterpreter->stackPopAndPush(pInterpreter->stack.GetSize(), gpUndefinedValue);
        return;
    }
    pObject = pInterpreter->stackAt(1);
    pInterface = pInterpreter->stackAt(0);
    retVal = isObjectOfType(pObject, pInterface);
    pInterpreter->stackPopAndPush(2, AptBoolean::Create(retVal));
}

/// (Class)object: the object when it is of the class (isObjectOfType), else undefined.
// 0x83A0CEC0
void AptActionInterpreter::_FunctionAptActionCastOp(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pObject;
    AptValue *pInterface;
    if (pInterpreter->stack.GetSize() < 2)
    {
#line 10013
        APT_ASSERT(false && "[APT] Actionscript Cast Op did not find enough parameters. Check Script code.");
        pInterpreter->stackPopAndPush(pInterpreter->stack.GetSize(), gpUndefinedValue);
        return;
    }
    pObject = pInterpreter->stackAt(0);
    pInterface = pInterpreter->stackAt(1);
    if (isObjectOfType(pObject, pInterface))
    {
        pInterpreter->stackPopAndPush(2, pObject);
    }
    else
    {
        pInterpreter->stackPop(2);
        pInterpreter->stackPushNoInc(gpUndefinedValue);
    }
}

/**
  \brief class C implements I1, I2...: records the interfaces' prototypes (created if missing)
         as the objects the class implements (instanceof).
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x83A1F6E8
void AptActionInterpreter::_FunctionAptActionImplementsOp(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    AptValue *pObject = NULL;
    int nInterfaces;
    AptValue *pTemp;
    EAStringC sTemp;
#line 10072
    APT_ASSERT(pInterpreter->stack.GetSize() > 2);
    pObject = pInterpreter->stackAt(0);
    pTemp = pInterpreter->stackAt(1);
    nInterfaces = pTemp->toInteger();
    if (!(pObject->isScriptFunction() || pObject->isNativeFunction()))
    {
#line 10082
        APT_ASSERT(pObject->isScriptFunction() || pObject->isNativeFunction());
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "Implements Opcode attempting to mess with invalid object.");
        pInterpreter->stackPop(2 + nInterfaces);
        return;
    }
#line 10088
    APT_ASSERT(nInterfaces > 0);

    AptArray *pA = new AptArray();
    for (int i = 0; i < nInterfaces; i++)
    {
        pTemp = pInterpreter->stackAt(i + 2);
#line 10096
        APT_ASSERT(pTemp->ContainsNativeHashVirtual());
        AptNativeHash *pNativeHash = pTemp->GetNativeHashVirtual();
        AptValue *pFuncPrototype = pNativeHash->GetPrototype();
        if (!pFuncPrototype)
        {
            pFuncPrototype = new AptPrototype();
            pNativeHash->SetPrototype(pFuncPrototype);
        }
        pA->set(i, pFuncPrototype);
    }
    if (pObject->GetNativeHashVirtual() != NULL)
    {
        AptObject *pObjectTemp = (AptObject *)pObject;
        pObjectTemp->SetImplementedObjects(pA, nInterfaces);
    }
    pInterpreter->stackPop(2 + nInterfaces);
}

/**
  \brief try {...} catch (e) {...} finally {...}: runs the try block; a thrown value is caught
         into a register or variable and the catch block runs; the finally block runs with any
         pending exception put aside (thrown again afterwards unless the block threw).
  \param pInterpreter   The interpreter.
  \param pLocalContext  The running stream.
*/
// 0x83A371D0
void AptActionInterpreter::_FunctionAptActionTry(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
    uint32_t nPreStackSize = pInterpreter->stack.GetSize();
    _TONEXTALIGNED(pLocalContext->pInstruction);
    const AptAction_TryCatchFinallyBlock *pTry = (AptAction_TryCatchFinallyBlock *)pLocalContext->pInstruction;
    pLocalContext->pInstruction += sizeof(AptAction_TryCatchFinallyBlock);
    // the stream goes on after the three blocks
    pLocalContext->pInstruction += pTry->uTryCodeSize;
    pLocalContext->pInstruction += pTry->uCatchCodeSize;
    pLocalContext->pInstruction += pTry->uFinallyCodeSize;

    pInterpreter->runStream(pTry->getTryBlockBase(), pLocalContext->pCurrentContext, pTry->uTryCodeSize, pLocalContext->pParentCharacter);

    if (pInterpreter->hasThrownValue() && pTry->hasCatchBlock())
    {
        AptValue *pThrown = pInterpreter->getThrownValue();
        if (pTry->putCaughtObjectInRegister())
        {
            AptScriptFunctionBase::SetRegisterValue(pTry->uCaughtRegister, pThrown);
        }
        else
        {
            EAStringC strParam(pTry->szCaughtVarName);
            if (pInterpreter->mpCurrentFunction)
            {
                pInterpreter->mpCurrentFunction->SetInLocalScope(&strParam, pThrown);
            }
            else
            {
                pInterpreter->setVariable(pLocalContext->pCurrentContext, 0, &strParam, pThrown);
            }
        }
        pInterpreter->clearThrownValue();
        pInterpreter->runStream(pTry->getCatchBlockBase(), pLocalContext->pCurrentContext, pTry->uCatchCodeSize, pLocalContext->pParentCharacter);
    }

    if (pTry->hasFinallyBlock())
    {
        AptValue *pThrown = pInterpreter->getThrownValue();
        if (pThrown)
        {
            pThrown->AddRef();
            pInterpreter->clearThrownValue();
        }
        pInterpreter->runStream(pTry->getFinallyBlockBase(), pLocalContext->pCurrentContext, pTry->uFinallyCodeSize, pLocalContext->pParentCharacter);
        if (pThrown != NULL && pInterpreter->hasThrownValue() == false)
        {
            pInterpreter->throwValue(pThrown);
            pThrown->Release();
        }
    }

    uint32_t nPostStackSize = pInterpreter->stack.GetSize();
    if (nPostStackSize > nPreStackSize)
    {
        pInterpreter->stack.Pop(nPostStackSize - nPreStackSize);
    }
#line 10220
    APT_ASSERT((uint32_t)pInterpreter->stack.GetSize() == nPreStackSize);
}

/// throw: the top value becomes the thrown value (the stack unwinds to the nearest try).
// 0x839F8160
void AptActionInterpreter::_FunctionAptActionThrow(AptActionInterpreter *const pInterpreter, LocalContextT *const pLocalContext)
{
#line 10254
    APT_ASSERT(pInterpreter->stack.GetSize() >= 1);
    pInterpreter->throwValue(pInterpreter->stackAt(0));
    pInterpreter->stackPop();
}
