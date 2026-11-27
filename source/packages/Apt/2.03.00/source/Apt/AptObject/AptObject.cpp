// (c) Electronic Arts. All Rights Reserved.

/// \file
/// AptPrototype and AptObject: prototypes (with their super class constructor, __constructor__)
/// and plain script objects (registerClass, the interfaces they implement).
/// Apt.lib shipped without debug info: this file was rebuilt from the binary (names of locals are
/// reconstructions); Apt 3.02.02 AptObject/AptObject.cpp is the model and gives the definition
/// order. The binary's assert names this file "AptObject\AptObject.cpp" (a relative path; #line
/// gives it with the binary's line). Not in 2.03: metrics, GetNumAptValues / GetKeyValuePair,
/// Clone, class names, the APT_REFERENCES_REGISTERED check.

#include "_Apt.h"
#include "_AptValue.h"
#include "AptObject/AptObject.h"
#include "AptValue/aptarray.h"

#include "AptObject/AptObject.inl"

/**
  \brief Releases the super constructor, then the members.
*/
// 0x83A16FB0
void AptPrototype::DestroyGCPointers()
{
    if (mp__constructor__)
    {
        _APT_DEC(mp__constructor__);
    }
    mp__constructor__ = NULL;
    AptValueWithHash::DestroyGCPointers();
}

/**
  \brief Reports the members and the super constructor to the reference registration callback.
*/
// 0x839FCF18
void AptPrototype::RegisterReferences()
{
    AptValueWithHash::RegisterReferences();

    APT_REGISTER_REFERENCE_SAFE(mp__constructor__, "SuperConstructor", APT_REFREG_IS_APTVALUE);
    return;
}

/**
  \brief Looks up a property of the prototype itself: __constructor__.
  \param pContext  The context.
  \param pName     The property name.
  \return          The super constructor, or what the base class finds.
*/
// 0x839F3208
AptValue *AptPrototype::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    if (pName->Equal("__constructor__"))
    {
        return GetSuperConstructor();
    }
    else
    {
        return AptValueWithHash::objectMemberLookup(pContext, pName);
    }
}

/**
  \brief Sets a property of the prototype itself: __constructor__.
  \param pContext  The context.
  \param pName     The property name.
  \param pValue    The value.
  \return          Whether the property was handled here.
*/
// 0x839F3268
bool AptPrototype::objectMemberSet(AptValue *const pContext, const EAStringC *const pName, AptValue *const pValue)
{
    if (pName->Equal("__constructor__"))
    {
        SetSuperConstructor(pValue);
        return (true);
    }
    else
    {
        return AptValueWithHash::objectMemberSet(pContext, pName, pValue);
    }
}

/**
  \brief Sets the super class's constructor (reference counted).
  \param pNewSuperConstructor  The constructor (may be NULL).
*/
// 0x839E5B48
void AptPrototype::SetSuperConstructor(AptValue *pNewSuperConstructor)
{
    AptValue *pOldSuperConstructor = mp__constructor__;
    mp__constructor__ = pNewSuperConstructor;

    if (pNewSuperConstructor)
    {
        _APT_INC(pNewSuperConstructor);
    }
    if (pOldSuperConstructor)
    {
        _APT_DEC(pOldSuperConstructor);
    }
}

/**
  \brief Looks up a native property of objects: registerClass.
  \param pContext  The context.
  \param pName     The property name.
  \return          Object.registerClass, or NULL.
*/
// 0x839F32D0
AptValue *AptObject::objectMemberLookup(AptValue *const pContext, const EAStringC *const pName) const
{
    if (*pName == "registerClass")
    {
        return gpObjRegistrationFunc;
    }
    return 0;
}

/**
  \brief Reports the members to the reference registration callback.
*/
// 0x839FCF80
void AptObject::RegisterReferences()
{
    AptValueWithHash::RegisterReferences();

    return;
}

/**
  \brief Releases the members.
*/
// 0x83A17010
void AptObject::DestroyGCPointers()
{
    AptValueWithHash::DestroyGCPointers();
    return;
}

/**
  \brief Sets the interfaces the object implements (an array kept in the hash).
  \param paImplementedObjects  The interfaces.
  \param nNumObjects           Their count.
*/
// 0x83A1D778
void AptObject::SetImplementedObjects(AptArray *paImplementedObjects, int nNumObjects)
{
    // Binary bug, kept: the member is set as "__INTERFACEs__" but looked up as "__INTERFACES__"
    // (the hash compares without case, so it is found).
    EAStringC sTmp("__INTERFACEs__");
    mNativeHash.Set(&sTmp, paImplementedObjects);
    mnImplementedObjects = nNumObjects;
}

/**
  \brief The interfaces the object implements.
  \param nOutNumObjects  Gets their count.
  \return                The array, or NULL for none.
*/
// 0x83A094C0
AptArray *AptObject::GetImplementedObjects(int *nOutNumObjects) const
{
    *nOutNumObjects = mnImplementedObjects;
    if (mnImplementedObjects > 0)
    {
        EAStringC sTmp("__INTERFACES__");
        return mNativeHash.Lookup(&sTmp)->c_array();
    }
    else
    {
        return NULL;
    }
}

/**
  \brief Whether a prototype is on the object's __proto__ chain or among its interfaces.
  \param pPrototype  The prototype.
  \return            True if the object is an instance of it.
*/
// 0x83A09550
bool AptObject::DoesImplementObject(AptValue *pPrototype) const
{
    // the __proto__ chain
    AptValue *pProto = mNativeHash.Get__Proto__();

    while (pProto)
    {
        if (pProto == pPrototype)
        {
            return true;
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

    // the interfaces
    if (mnImplementedObjects > 0)
    {
        EAStringC sTmp("__INTERFACES__");
        AptArray *pTmp = mNativeHash.Lookup(&sTmp)->c_array();
#line 397 "AptObject\\AptObject.cpp"
        APT_ASSERT(pTmp != NULL);
        for (unsigned int i = 0; i < mnImplementedObjects; i++)
        {
            if (pTmp->GetAt(i) == pPrototype)
            {
                return true;
            }
        }
    }

    return false;
}
