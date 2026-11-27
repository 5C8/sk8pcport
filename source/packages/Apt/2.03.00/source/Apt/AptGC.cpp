// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptGC: the mark and sweep collector of the garbage-collected Apt values, reference
/// replacement (ReplaceReferences) and the XML memory dumps (PrintObjectMapXML, the zombie
/// reference dump).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (layout, names of
/// statics and locals are reconstructions); Apt 3.02.02 AptGC.cpp is the model and gives the
/// definition order. Asserts sit on the binary's lines (#line). Version 2.03 has no
/// RemoveReferences; ReplaceReferences and PrintZombieExternalReferenceMapXML are free functions
/// and the reference callbacks have external linkage.

#include <string.h>

#include "aptdefine.h"
#include "aptstring/eastring.h"
#include "eathread/eathread.h"
#include "_Apt.h"
#include "_AptValue.h"
#include "_AptLoad.h"
#include "AptValue/AptValueVector.h"
#include "AptValue/aptinteger.h"
#include "AptValue/aptfloat.h"
#include "AptValue/AptCIH.h"
#include "AptTarget.h"
#include "AptAnimationTarget.h"
#include "AptCharacterInst.h"
#include "AptObject/AptScriptFunction.h"
#include "string/StringPool.h"
#include "AptValueGCAllocator.h"
#include "AptGC.h"

/// Initializes the collector (nothing to do).
// 0x839EDB40
void AptGC::Initialize()
{
}

/**
  \brief Mark callback of CleanUnreachable: marks a value reached from a root and the values it
         references.
  \param pFromRef        The value that holds the reference.
  \param pToRef          The referenced value.
  \param pReferenceName  The reference's name (debugging).
  \param bFlag           What holds the reference (APT_REFREG_IS_*).
*/
// 0x839EDB48
void AptGC::sReferenceRegistrationCb(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag)
{
    if (!pToRef->getGCMark())
    {
#line 86
        APT_ASSERT(!pToRef->IsGarbageCollected() || pToRef->mValueBitfield.mbIsAllocated && "Reached deallocated item in Garbage Collection list!");
        pToRef->setGCMark(true);
        pToRef->RegisterReferences();
    }
}

/**
  \brief Deletes every garbage-collected value no root reaches: marks from the roots and the
         global references, destroys the GC pointers of the unmarked values (with reference
         count deletions suspended, since they point at each other), then deletes them.
*/
// 0x83A12EE0
void AptGC::CleanUnreachable()
{
    int nNumDeleted = 0;
    gpValuesToRelease->ReleaseValues();
    {
        // mark
        AptValue *pObject = gpGCPoolManager->GetFirstAptValue();
        void (*pOldValue)(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag) = AptValue::sReferenceRegistrationCb;
        AptValue::sReferenceRegistrationCb = sReferenceRegistrationCb;
        while (pObject != NULL)
        {
#line 149
            APT_ASSERT(pObject->getRefCount() > 0);
            if (pObject->getGCRoot() != 0)
            {
                if (pObject->getGCMark() == false)
                {
                    pObject->setGCMark(true);
                    pObject->RegisterReferences();
                }
            }
            pObject = gpGCPoolManager->GetNextAptValue(pObject);
        }
        AptRegisterGlobalReferences();
        AptValue::sReferenceRegistrationCb = pOldValue;
    }
    {
        // release what the unreached values point at
        AptValue *pObject = gpGCPoolManager->GetFirstAptValue();
        bool bOldVal = AptValue::sbSuspendRefcountDeletions;
        AptValue::sbSuspendRefcountDeletions = true;
        while (pObject != NULL)
        {
            if (pObject->getGCMark() == false)
            {
                pObject->PreDestroy();
                pObject->DestroyGCPointers();
            }
            pObject = gpGCPoolManager->GetNextAptValue(pObject);
        }
        AptValue::sbSuspendRefcountDeletions = bOldVal;
    }
    {
        // sweep
        AptValue *pObject = gpGCPoolManager->GetFirstAptValue();
        while (pObject != NULL)
        {
            if (pObject->getGCMark() == false)
            {
                ++nNumDeleted;
                AptValue *pNext = gpGCPoolManager->GetNextAptValue(pObject);
                pObject->DeleteThis();
                pObject = pNext;
            }
            else
            {
                pObject->setGCMark(false);
                pObject = gpGCPoolManager->GetNextAptValue(pObject);
            }
        }
    }
    gpValuesToRelease->ReleaseValues();
    if (nNumDeleted)
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "Apt-GC---------------------- Sweeping of %d objects\n", nNumDeleted);
    }
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
}

/**
  \brief Deletes every garbage-collected value (shutdown): destroys their GC pointers first so
         that the values that are only reference counted are released too.
*/
// 0x839FFE48
void AptGC::CleanAll()
{
    AptValue *pObject;
    int nNumDeleted = 0;
    gpValuesToRelease->ReleaseValues();
    {
        pObject = gpGCPoolManager->GetFirstAptValue();
        bool bOldVal = AptValue::sbSuspendRefcountDeletions;
        AptValue::sbSuspendRefcountDeletions = true;
        while (pObject != NULL)
        {
            pObject->PreDestroy();
            pObject->DestroyGCPointers();
            pObject = gpGCPoolManager->GetNextAptValue(pObject);
            nNumDeleted++;
        }
        AptValue::sbSuspendRefcountDeletions = bOldVal;
    }
    gpValuesToRelease->ReleaseValues();
    pObject = gpGCPoolManager->GetFirstAptValue();
    while (pObject != NULL)
    {
        pObject->SetDestroyedGC();
        AptValue *pNext = gpGCPoolManager->GetNextAptValue(pObject);
        pObject->DeleteThis();
        pObject = pNext;
    }
    gpValuesToRelease->ReleaseValues();
    if (nNumDeleted)
    {
        AptDebuggerPrint(kAptDebugMsgDebugLvl, "Apt-GC-CleanAll------------- Cleaned %d objects\n", nNumDeleted);
    }
    AptInteger::ClearPool();
    AptFloat::ClearPool();
    StringPool::ClearTemporaryPool();
}

/// Dump the object map (PrintObjectMapXML) when an animation is loaded (AptLoad.cpp).
bool gbDumpOnLoadAnimation = false;

/**
  \brief Reference callback of PrintObjectMapXML: prints one reference.
  \param pFromRef        The value that holds the reference (NULL: a global reference).
  \param pToRef          The referenced value.
  \param pReferenceName  The reference's name.
  \param bFlag           What holds the reference (APT_REFREG_IS_*).
*/
// 0x839EDC00
void XMLReferenceRegistrationCb(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag)
{
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<REFV2 FROM=\"%u\" TO=\"%u\" NAME=\"%s\"/>\n",
                     pFromRef ? pFromRef->GetUniqueID() : 0xffffffff, pToRef->GetUniqueID(), pReferenceName);
}

// ReplaceReferences: the value whose references are replaced, its replacement and the number of
// references still to replace.
static AptValue *gpRefernceValue = NULL;
static AptValue *gpRefernceValueReplace = NULL;
static int pnRefCount = 0;

/**
  \brief Reference callback of ReplaceReferences: a reference to gpRefernceValue becomes one
         to gpRefernceValueReplace (counted), or undefined. Clip references stay clips: a clip
         reference is cleared (gpUndefinedCIH) when the replacement is not a clip, and the
         movie clip of a script function only moves to a clip that is not a zombie.
  \param pFromRef        The value that holds the reference.
  \param pToRef          The reference, replaced in place.
  \param pReferenceName  The reference's name.
  \param bFlag           What holds the reference (APT_REFREG_IS_*).
*/
// 0x83A2AB20
void ReferenceReplaceCb(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag)
{
    if (pToRef != gpRefernceValue)
    {
        return;
    }
#line 399
    APT_ASSERT(bFlag != APT_REFREG_IS_DISPLAYLIST);

    AptValue *pHoldCIH = pToRef;
    if (pToRef->isCIH(true))
    {
        if (gpRefernceValueReplace == NULL)
        {
            if (pFromRef == NULL || !pFromRef->isScriptFunction())
            {
                pToRef = (bFlag == APT_REFREG_IS_APTCIH) ? gpUndefinedCIH : (AptValue *)gpUndefinedValue;
            }
            else if (pFromRef != NULL && pFromRef->isScriptFunction())
            {
                if (pFromRef->c_scriptfunction()->mpParentAnim == pToRef)
                {
                    pToRef->c_cih(true)->DecZombieCount();
                }
                pToRef = gpUndefinedCIH;
            }
        }
        else
        {
            if (pFromRef == NULL || !pFromRef->isScriptFunction())
            {
                if (bFlag == APT_REFREG_IS_APTCIH && !gpRefernceValueReplace->isCIH())
                {
                    pToRef = gpUndefinedCIH;    // a clip reference cannot hold another value
                }
                else
                {
                    pToRef = (AptValue *)gpRefernceValueReplace;
                    gpRefernceValueReplace->AddRef();
                    pnRefCount--;
                }
            }
            else if (pFromRef != NULL && pFromRef->isScriptFunction())
            {
                if ((pFromRef->c_scriptfunction()->mpParentAnim == pToRef) && pToRef->c_cih(true)->GetCIHState() != AptCIH::AptCIHState_Zombie)
                {
                    pToRef->c_cih(true)->DecZombieCount();
                    pToRef = (!gpRefernceValueReplace->isCIH()) ? gpUndefinedCIH : (AptValue *)gpRefernceValueReplace;
                    if (pToRef == gpRefernceValueReplace)
                    {
                        gpRefernceValueReplace->AddRef();
                    }
                }
            }
        }
    }
    else
    {
        if (gpRefernceValueReplace == NULL)
        {
            pToRef = (AptValue *)gpUndefinedValue;
        }
        else
        {
            pToRef = (AptValue *)gpRefernceValueReplace;
            gpRefernceValueReplace->AddRef();
        }
    }

#line 471
    APT_ASSERT(pnRefCount >= 0);
    if (pToRef != pHoldCIH)
    {
        pHoldCIH->Release();        // the reference to the replaced value is gone
    }
    else
    {
#line 479
        APT_ASSERT(pToRef->c_cih(true)->GetCIHState() == AptCIH::AptCIHState_Zombie);
    }

    for (int i = 0; i < GetTargetSim()->GetAnimationTarget()->GetDelayedReleaseListSize(); i++)
    {
        if (GetTargetSim()->GetAnimationTarget()->GetDelayedReleaseList()[i] != NULL)
        {
            if (GetTargetSim()->GetAnimationTarget()->GetDelayedReleaseList()[i]->isCIH())
            {
#line 488
                APT_ASSERT(GetTargetSim()->GetAnimationTarget()->GetDelayedReleaseList()[i]->GetDisplayListNext() == NULL && GetTargetSim()->GetAnimationTarget()->GetDelayedReleaseList()[i]->GetDisplayListPrevious() == NULL);
            }
        }
    }
}

// ReplaceReferences: walk the caller's array of the GC values (1) rather than the GC pool;
// the numbers of values each way visited (debugging).
static int snUseNewWay = 1;
static int nTemp1 = 0;
static int nTemp2 = 0;

/**
  \brief Makes every reference to a value refer to another one (or to undefined): the clip
         references of the animation target and the global references first, then the GC
         values (from pAllocatedValues when given) until the value has only one reference left.
         The new value takes over the references moved to it.
  \param pValue            The value to replace.
  \param pNewObj           Its replacement, or NULL for undefined.
  \param pAllocatedValues  The GC values to look in (an entry equal to pValue is cleared), or NULL.
  \param nItemsInArray     The number of entries of pAllocatedValues.
*/
// 0x83A2AEC0
void ReplaceReferences(AptValue *pValue, AptValue *pNewObj, AptValue **pAllocatedValues, int nItemsInArray)
{
    gpRefernceValue = pValue;
    gpRefernceValueReplace = pNewObj;
    pnRefCount = pValue->getRefCount();
    unsigned int nTempRefCount = pnRefCount;
    AptValue *pObject = gpGCPoolManager->GetFirstAptValue();
    void (*pOldValue)(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag) = AptValue::sReferenceRegistrationCb;
    AptValue::sReferenceRegistrationCb = ReferenceReplaceCb;
    GetTargetSim()->GetAnimationTarget()->RemoveCIHReferences();
    AptRegisterGlobalReferences();
    nTemp1 = 0;
    nTemp2 = 0;
    if (pValue->getRefCount() > 1)
    {
        if (snUseNewWay == 0 || pAllocatedValues == NULL)
        {
            while (pObject != NULL)
            {
                pObject->RegisterReferences();
                pObject = gpGCPoolManager->GetNextAptValue(pObject);
                nTemp1++;
                if (pValue->getRefCount() == 1)
                {
                    break;
                }
            }
        }
        else
        {
            for (int nArrayIndex = 0; nArrayIndex < (int)nItemsInArray; nArrayIndex++)
            {
                pObject = pAllocatedValues[nArrayIndex];
                if (pObject != NULL && pObject->mValueBitfield.mbIsAllocated)
                {
                    pObject->RegisterReferences();
                    nTemp2++;
                    if (pValue->getRefCount() == 1 || pnRefCount == 0)
                    {
                        break;
                    }
                }
                if (pObject == pValue)
                {
                    pAllocatedValues[nArrayIndex] = NULL;
                }
            }
        }
    }
    if (pNewObj != NULL)
    {
        // the replacement now holds the references that were moved to it
        pNewObj->setRefCount(pNewObj->getRefCount() + (nTempRefCount - pnRefCount));
    }
    gpRefernceValue = NULL;
    gpRefernceValueReplace = NULL;
    pnRefCount = 0;
    AptValue::sReferenceRegistrationCb = pOldValue;
}

/**
  \brief Prints every garbage-collected value and every reference between them as XML
         (AptDebuggerPrint); clips and script functions with their movie and name.
  \param psDumpName  The dump's name.
*/
// 0x83A130D8
void PrintObjectMapXML(const char *psDumpName)
{
    AptValue *pObject;
    static int gnXMLDumpIndex = 0;
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<DUMP NAME=\"%s\" INDEX=\"%d\" FORMAT=\"2\">\n", psDumpName, gnXMLDumpIndex++);
    void (*pOldValue)(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag) = AptValue::sReferenceRegistrationCb;
    AptValue::sReferenceRegistrationCb = XMLReferenceRegistrationCb;

    pObject = gpGCPoolManager->GetFirstAptValue();
    while (pObject != NULL)
    {
        if (pObject->isScriptFunction() || pObject->isCIH())
        {
            // the swf file they come from
            AptCharacterAnimationInst *pAnim = NULL;
            EAStringC sDesc;
            if (pObject->isCIH())
            {
                AptCIH *pCIHObject = pObject->c_cih(false);
                AptCIH *pCIHRoot = pCIHObject->GetRootAnimation();
                if (pCIHRoot->IsAnimationInst())
                {
                    pAnim = pCIHRoot->GetAnimationInst();
                }
                sDesc = pCIHObject->GetInstanceName();
            }
            else
            {
                AptScriptFunctionBase *pSF = pObject->c_scriptfunction();
                const char *pName = pSF->GetName();
                pAnim = pSF->mpParentAnim->GetAnimationInst();
                sDesc = pName ? pName : "";
            }
            AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<NODE ID=\"%u\" PTR=\"0x%X\" TYPE=\"%s\" REFCOUNT=\"%d\" GCROOT=\"%s\" FILENAME=\"%s.swf\" DISCRIPTION=\"%s\"/>\n",
                             pObject->GetUniqueID(),
                             pObject,
                             AptGetTypeOfAptValue(pObject),
                             pObject->getRefCount(),
                             pObject->getGCRoot() ? "TRUE" : "FALSE",
                             pAnim ? pAnim->mpFile.Get()->GetName().c_str() : "",
                             sDesc.c_str());
        }
        else
        {
            AptDebuggerPrint(kAptDebugMsgDefaultLvl, "<NODE ID=\"%u\" PTR=\"0x%X\" TYPE=\"%s\" REFCOUNT=\"%d\" GCROOT=\"%s\"/>\n",
                             pObject->GetUniqueID(),
                             pObject,
                             AptGetTypeOfAptValue(pObject),
                             pObject->getRefCount(),
                             pObject->getGCRoot() ? "TRUE" : "FALSE");
        }
        pObject = gpGCPoolManager->GetNextAptValue(pObject);
    }

    // the references
    pObject = gpGCPoolManager->GetFirstAptValue();
    while (pObject != NULL)
    {
        pObject->RegisterReferences();
        pObject = gpGCPoolManager->GetNextAptValue(pObject);
    }
    AptRegisterGlobalReferences();
    AptValue::sReferenceRegistrationCb = pOldValue;
    AptDebuggerPrint(kAptDebugMsgDefaultLvl, "</DUMP>\n");
}

// The zombie reference dump: the value whose referrers are looked for, the indent of each tree
// level, the level and whether the last RegisterReferences found a reference.
const int MAX_ZOMBIE_TREE_LEVELS = 10;
static AptValue *ZombieTestRefernce = NULL;
static char s_aTabs[MAX_ZOMBIE_TREE_LEVELS];
static int s_iLevel = 0;
static bool s_bIsRef = false;

/**
  \brief Reference callback of the zombie dump: prints the value that references ZombieTestRefernce.
  \param pFromRef        The value that holds the reference (NULL: a global reference).
  \param pToRef          The referenced value.
  \param pReferenceName  The reference's name.
  \param bFlag           What holds the reference (APT_REFREG_IS_*).
*/
// 0x839FA450
void ZombieReferenceRegistrationCb(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag)
{
    if (pToRef == ZombieTestRefernce)
    {
        if (pFromRef == NULL)
        {
            AptDebuggerPrint(kAptDebugMsgDebugLvl, "\t\t%s<REFLEVEL%d FROM=\"%u\" TO=\"%u\" NAME=\"%s\"/>\n",
                             s_aTabs, s_iLevel + 1, pFromRef ? pFromRef->GetUniqueID() : 0xffffffff, pToRef->GetUniqueID(), pReferenceName);
        }
        else
        {
            const AptValue *pObject = pFromRef;
            AptDebuggerPrint(kAptDebugMsgDebugLvl, "\t\t%s<REFLEVEL%d ID=\"%u\" PTR=\"0x%X\" TYPE=\"%s\" REFCOUNT=\"%d\" DESCRIPTION=\"%s\"%c>\n",
                             s_aTabs, s_iLevel + 1,
                             pObject->GetUniqueID(),
                             pObject,
                             AptGetTypeOfAptValue(pObject),
                             pObject->getRefCount(),
                             pReferenceName,
                             pObject->getGCRoot() ? '/' : ' ');
        }
        s_bIsRef = true;
    }
}

/**
  \brief Prints the values that reference a value, and recursively theirs (up to
         MAX_ZOMBIE_TREE_LEVELS; a printed value is marked so it is not printed again).
  \param pParent  The referenced value.
*/
// 0x839FFF68
static void PrintLevelReferences(AptValue *pParent)
{
    for (AptValue *pObj = gpGCPoolManager->GetFirstAptValue(); pObj; pObj = gpGCPoolManager->GetNextAptValue(pObj))
    {
        if (!pObj->getGCMark())
        {
            s_bIsRef = false;
            ZombieTestRefernce = pParent;
            s_aTabs[s_iLevel] = 0;
            pObj->RegisterReferences();
            if (s_bIsRef && !pObj->getGCRoot() && s_iLevel + 1 < MAX_ZOMBIE_TREE_LEVELS)
            {
                pObj->setGCMark(true);      // not a root again
                s_aTabs[s_iLevel++] = '\t';
                PrintLevelReferences(pObj);
                s_iLevel--;
            }
        }
    }
    AptDebuggerPrint(kAptDebugMsgDebugLvl, "\t%s</REFLEVEL%d>\n", s_aTabs, s_iLevel);
}

/**
  \brief Prints, as XML, what still references the script functions of a zombie clip (why its
         movie cannot be unloaded).
  \param pParent  The zombie clip.
*/
// 0x83A13540
void PrintZombieExternalReferenceMapXML(AptCIH *pParent)
{
    void (*pOldValue)(const AptValue *pFromRef, AptValue *&pToRef, const char *pReferenceName, int bFlag) = AptValue::sReferenceRegistrationCb;
    AptValue::sReferenceRegistrationCb = ZombieReferenceRegistrationCb;
    AptDebuggerPrint(kAptDebugMsgDebugLvl, "<EXTERNAL_REF_DUMP NAME=\"%s.swf\" ID=\"%u\" DESCRIPTION=\"%s\">\n",
                     pParent->GetAnimationInst()->mpFile.Get()->GetName().c_str(), pParent->GetUniqueID(), pParent->GetInstanceName().c_str());
    for (AptValue *pObject = gpGCPoolManager->GetFirstAptValue(); pObject; pObject = gpGCPoolManager->GetNextAptValue(pObject))
    {
        if (pObject->isScriptFunction() && pObject->getRefCount() > 0 && pObject->c_scriptfunction()->mpParentAnim == pParent)
        {
            s_iLevel = 0;
            if (!pObject->getGCMark())      // not shown already at an upper level
            {
                AptDebuggerPrint(kAptDebugMsgDebugLvl, "\t<REFLEVEL%d ID=\"%u\" PTR=\"0x%X\" TYPE=\"%s\" REFCOUNT=\"%d\" DESCRIPTION=\"%s\"%c>\n",
                                 s_iLevel,
                                 pObject->GetUniqueID(),
                                 pObject,
                                 AptGetTypeOfAptValue(pObject),
                                 pObject->getRefCount(),
                                 pObject->c_scriptfunction()->GetName() == NULL ? "" : pObject->c_scriptfunction()->GetName(),
                                 pObject->getGCRoot() ? '/' : ' ');
                PrintLevelReferences(pObject);
            }
            AptRegisterGlobalReferences();
        }
    }
    AptDebuggerPrint(kAptDebugMsgDebugLvl, "</EXTERNAL_REF_DUMP>\n");
    for (AptValue *pObject = gpGCPoolManager->GetFirstAptValue(); pObject; pObject = gpGCPoolManager->GetNextAptValue(pObject))
    {
        pObject->setGCMark(false);
    }
    AptValue::sReferenceRegistrationCb = pOldValue;
}
